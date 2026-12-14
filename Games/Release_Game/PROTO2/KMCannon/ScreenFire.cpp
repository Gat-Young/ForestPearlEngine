#include "ScreenFire.h"
#include "ShipModel.h"
#include "CannonBall.h"
#include "ForestPearlEngine/Utility/FPGameplayStatics.h"
#include <algorithm>
#include <vector>
#include <cmath>

namespace
{
	const float SCREEN_RAY_MAX = 500.0f;	//시선을 이 거리까지만 봄 (m)
	const float SCREEN_PITCH_MIN = -5.0f;	//포트리스 방식 발사 각도 = 카메라 피치를 이 범위로 자름 (도)
	const float SCREEN_PITCH_MAX = 45.0f;
	const int LEAD_ITER = 3;				//예측 되풀이 횟수 (3 번이면 충분히 맞음)
}

bool ScreenFire::Aim(ShipModel& Self, const FPVector3& CamPos, const FPVector3& CamDir, FPVector3& OutPoint, float* OutDist, bool* OutLead)
{
	if (OutLead != nullptr) *OutLead = false;
	//다른 팀 배 상자 중 가장 가까운 것 (내 배는 카메라 앞에 있어도 무시)
	float Best = SCREEN_RAY_MAX;
	bool bHit = false;
	ShipModel* HitShip = nullptr;	//물이면 nullptr
	std::vector<FPActor*> Found;
	FPGameplayStatics::GetAllActorsOfClass(Self.GetWorld(), "ShipModel", Found);
	for (FPActor* a : Found)
	{
		ShipModel* s = static_cast<ShipModel*>(a);
		float t;
		if (s->GetTeam() != Self.GetTeam() && s->RayHit(CamPos, CamDir, t) && t < Best) { Best = t; bHit = true; HitShip = s; }
	}
	//수면
	if (CamDir.y < -0.0001f)
	{
		float t = (CannonBall::GetWaterY() - CamPos.y) / CamDir.y;
		if (t > 0.0f && t < Best) { Best = t; bHit = true; HitShip = nullptr; }
	}
	if (!bHit) return false;

	OutPoint = CamPos + CamDir * Best;
	FPVector3 Pos;
	if (!Self.NearestMuzzle(OutPoint, nullptr, Pos)) return false;

	//움직이는 배 : 맞을 때의 자리 = 닿은 점 + 배 속도 × 비행시간. 비행시간이 겨눌 점에 따라 바뀌니 몇 번 되풀이해 맞춤
	//ponytail: 직진만 가정 (도는 중이면 조금 빗나감). 필요하면 회전 속도도 재서 돌려 놓기
	if (HitShip != nullptr && HitShip->GetVelocity().Length() > 0.01f)
	{
		const FPVector3 Hit = OutPoint;
		for (int i = 0; i < LEAD_ITER; i++)
		{
			float t = (OutPoint - Pos).Length() / CannonBall::GetStraightSpeed();
			OutPoint = Hit + HitShip->GetVelocity() * t;
			Self.NearestMuzzle(OutPoint, nullptr, Pos);
		}
		if (OutLead != nullptr) *OutLead = true;
	}

	float Dist = (OutPoint - Pos).Length();	//포탄은 포구에서 날아가니 포구 기준
	if (OutDist != nullptr) *OutDist = Dist;
	return Dist <= CannonBall::GetStraightRange();
}

int ScreenFire::Fire(ShipModel& Self, const FPVector3& CamPos, const FPVector3& CamDir)
{
	FPVector3 Point, Pos;
	if (Aim(Self, CamPos, CamDir, Point))	//사거리 안 : 맞은 점에 가장 가까운 포가 그 점으로 직선
	{
		if (!Self.NearestMuzzle(Point, nullptr, Pos)) return 0;
		Self.Shoot(Pos, (Point - Pos).Normalize(), false, true);
		return 1;
	}

	//포트리스 방식 : 방향 = 카메라 요, 각도 = 카메라 피치 (자름), 중력 있음. 시선에 가장 가까운 포
	//ponytail: 포가 향한 쪽은 안 봄 → 뒤쪽 포가 뽑히면 선체를 뚫고 나가는 것처럼 보임. 거슬리면 CanAim 으로 거르기
	FPVector3 F(CamDir.x, 0.0f, CamDir.z);
	if (F.Length() < 0.001f || !Self.NearestMuzzle(CamPos, &CamDir, Pos)) return 0;
	float Pitch = asinf((std::max)(-1.0f, (std::min)(1.0f, CamDir.y))) * 57.2958f;
	Pitch = (std::max)(SCREEN_PITCH_MIN, (std::min)(SCREEN_PITCH_MAX, Pitch)) / 57.2958f;
	Self.Shoot(Pos, F.Normalize() * cosf(Pitch) + FPVector3(0.0f, sinf(Pitch), 0.0f), false);
	return 1;
}
