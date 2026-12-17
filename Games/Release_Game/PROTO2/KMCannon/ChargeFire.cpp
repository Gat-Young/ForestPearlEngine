#include "ChargeFire.h"
#include "ShipModel.h"
#include "ForestPearlEngine/FTransform.h"
#include "HitIndicator.h"
#include "ForestPearlEngine/Utility/FPGameplayStatics.h"
#include <algorithm>

void ChargeFire::Cancel(std::vector<Shot>& Shots)
{
	for (auto& S : Shots) if (S.Marks) S.Marks->Release(S.Id);
	Shots.clear();
}

int ChargeFire::LockTowardTarget(ShipModel& Self, const FPVector3& Target, std::vector<Shot>& Out)
{
	Cancel(Out);
	auto* Marks = static_cast<HitIndicator*>(FPGameplayStatics::GetActorOfClass(Self.GetWorld(), "HitIndicator"));

	//착탄 자리 = 예고를 시작한 순간 목표의 XZ (수면 높이). 예고 동안 이 자리를 고정해서 피할 수 있게 함 (선행 조준 · 확산 없음)
	const FPVector3 Spot(Target.x, CannonBall::GetWaterY(), Target.z);

	const auto& All = Self.GetMuzzles();
	for (int i = 0; i < (int)All.size(); ++i)
	{
		//재장전 · 뱃전이 향한 방향 (FireArc) · 포구별 최대 사거리 · 탄도 (CanReach) 를 ShipModel::Solve 가 모두 검사 : 못 쏘는 포는 뺌
		FPVector3 Pos, Dir;
		if (!Self.Solve(i, Spot, Pos, Dir)) continue;
		Out.push_back({ i, Spot, Marks, Marks ? Marks->Preview(Spot) : 0 });
	}
	return (int)Out.size();
}

void ChargeFire::Charge(ShipModel& Self, const std::vector<Shot>& Shots, float k)
{
	for (const Shot& S : Shots)
	{
		FPVector3 Pos, Dir;
		if (!Self.Solve(S.Muzzle, S.Spot, Pos, Dir)) continue;
		Self.ChargeGlow(Pos, k);
		if (S.Marks) S.Marks->UpdateMark(S.Id, k, false);
	}
}

int ChargeFire::Validate(ShipModel& Self, std::vector<Shot>& Shots)
{
	Shots.erase(std::remove_if(Shots.begin(), Shots.end(), [&](const Shot& S)
	{
		FPVector3 Pos, Dir;
		if (Self.Solve(S.Muzzle, S.Spot, Pos, Dir)) return false;
		if (S.Marks) S.Marks->Release(S.Id);
		return true;
	}), Shots.end());
	return (int)Shots.size();
}

int ChargeFire::Fire(ShipModel& Self, std::vector<Shot>& Shots)
{
	int Count = 0;
	for (auto& S : Shots)
		if (Self.TryFireMuzzle(S.Muzzle, &S.Spot, false, S.Id))
		{
			S.Id = 0;
			++Count;
		}
	Cancel(Shots);
	return Count;
}
