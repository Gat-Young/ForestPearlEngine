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

int ChargeFire::Lock(ShipModel& Self, const FPVector3& Target, std::vector<Shot>& Out)
{
	Cancel(Out);
	auto* Marks = static_cast<HitIndicator*>(FPGameplayStatics::GetActorOfClass(Self.GetWorld(), "HitIndicator"));
	const auto& All = Self.GetMuzzles();
	for (int i = 0; i < (int)All.size(); ++i)
	{
		FPVector3 Pos, Dir, Spot;
		if (!Self.Ready(i) || !Self.CanAim(Self.GetActorTransform(), All[i], Target, Pos, Dir)) continue;
		const auto& C = Self.CannonConfig(Self.GetMuzzleAttackDirection(All[i]));
		float Time;
		if (!CannonBall::Landing(Pos, Dir * C.ProjectileSpeed, Spot, Time)) continue;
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
