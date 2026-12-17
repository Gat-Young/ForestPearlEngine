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
}

bool ScreenFire::Aim(ShipModel& Self, const FPVector3& CamPos, const FPVector3& CamDir, FPVector3& OutPoint, float* OutDist, ShipModel** OutShip)
{
	//다른 팀 배 상자 중 가장 가까운 것 (내 배는 카메라 앞에 있어도 무시)
	float Best = SCREEN_RAY_MAX;
	bool bHit = false;
	ShipModel* HitShip = nullptr;	//물이면 nullptr
	std::vector<ShipModel*> Found;
	ShipModel::GetAll(Self.GetWorld(), Found);
	for (ShipModel* s : Found)
	{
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
	FPVector3 Dir;
	auto Side = Self.GetAttackDirection(OutPoint - Self.GetActorLocation());
	for (int i = 0; i < (int)Self.GetMuzzles().size(); ++i)
	{
		if (Self.GetMuzzleAttackDirection(Self.GetMuzzles()[i]) != Side || !Self.Solve(i, OutPoint, Pos, Dir)) continue;
		if (OutShip) *OutShip = HitShip;
		if (OutDist) *OutDist = (OutPoint - Pos).Length();
		return true;
	}
	return false;
}

int ScreenFire::Fire(ShipModel& Self, const FPVector3& CamPos, const FPVector3& CamDir)
{
	FPVector3 Point;
	return Aim(Self, CamPos, CamDir, Point) ? Self.FireAt(Point) : 0;
}
