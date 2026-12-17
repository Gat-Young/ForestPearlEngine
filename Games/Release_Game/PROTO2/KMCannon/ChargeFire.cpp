#include "ChargeFire.h"
#include "ShipModel.h"
#include "CannonBall.h"
#include "HitIndicator.h"
#include "ForestPearlEngine/FPEffectSystemManager.h"
#include "ForestPearlEngine/FPGameInstance.h"
#include "ForestPearlEngine/FTransform.h"
#include <algorithm>

namespace
{
	//지금 자리에서 이 포가 정해 둔 자리로 쏠 수 있나 : 포구가 남아 있고 · 그 자리 쪽을 보고 · 포탄이 거기까지 닿음
	bool CanShoot(ShipModel& Self, const FTransform& Ship, const ChargeFire::Shot& S)
	{
		const std::vector<ShipModel::Muzzle>& All = Self.GetMuzzles();
		if (S.Muzzle < 0 || S.Muzzle >= (int)All.size()) return false;

		FPVector3 Pos, Dir;
		if (!Self.CanAim(Ship, All[S.Muzzle], S.Spot, Pos, Dir)) return false;
		return CannonBall::CanReach(Pos, S.Spot);
	}
}

int ChargeFire::Lock(ShipModel& Self, const FPVector3& Target, std::vector<Shot>& Out)
{
	Out.clear();
	FTransform Ship = Self.GetActorTransform();
	const std::vector<ShipModel::Muzzle>& All = Self.GetMuzzles();
	for (int i = 0; i < (int)All.size(); i++)
	{
		FPVector3 Pos, Dir, Spot;
		float t;
		if (!Self.CanAim(Ship, All[i], Target, Pos, Dir)) continue;	//FireAt 과 같은 포만
		if (CannonBall::Landing(Pos, Dir * CannonBall::GetSpeed(), Spot, t)) Out.push_back({ i, Spot });
	}
	return (int)Out.size();
}

void ChargeFire::Charge(ShipModel& Self, const std::vector<Shot>& Shots, float k)
{
	FTransform Ship = Self.GetActorTransform();
	const std::vector<ShipModel::Muzzle>& All = Self.GetMuzzles();
	HitIndicator* Mark = static_cast<FPEffectSystemManager*>(FPGameInstance::Get().GetEffectSystemManager())->GetOrCreate<HitIndicator>();
	for (const Shot& S : Shots)
	{
		if (S.Muzzle < 0 || S.Muzzle >= (int)All.size()) continue;
		FPVector3 Pos, Dir;
		Self.MuzzleWorld(Ship, All[S.Muzzle], Pos, Dir);
		Self.ChargeGlow(Pos, k);								//포 자리 빨간 빛 : 배를 따라감
		if (Self.GetTeam() == ETeam::Enemy) Mark->Preview(S.Spot, k);	//떨어질 자리 원 : 고정 (쏘면 AddShot 이 같은 자리에서 이어받음)
	}
}

int ChargeFire::Validate(ShipModel& Self, std::vector<Shot>& Shots)
{
	FTransform Ship = Self.GetActorTransform();
	Shots.erase(std::remove_if(Shots.begin(), Shots.end(), [&](const Shot& S) { return !CanShoot(Self, Ship, S); }), Shots.end());
	return (int)Shots.size();
}

int ChargeFire::Fire(ShipModel& Self, const std::vector<Shot>& Shots)
{
	FTransform Ship = Self.GetActorTransform();
	const std::vector<ShipModel::Muzzle>& All = Self.GetMuzzles();
	int Count = 0;
	for (const Shot& S : Shots)
	{
		if (!CanShoot(Self, Ship, S)) continue;	//예고한 자리에 닿을 수 없으면 쏘지 않음 (예전처럼 45° 로 얼버무려 쏘지 않음)
		FPVector3 Pos, Dir;
		Self.MuzzleWorld(Ship, All[S.Muzzle], Pos, Dir);
		Self.Shoot(Pos, CannonBall::ArcDir(Pos, S.Spot));
		++Count;
	}
	return Count;
}
