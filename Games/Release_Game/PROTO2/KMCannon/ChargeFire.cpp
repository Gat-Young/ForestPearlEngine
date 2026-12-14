#include "ChargeFire.h"
#include "ShipModel.h"
#include "CannonBall.h"
#include "HitIndicator.h"
#include "ForestPearlEngine/FPEffectSystemManager.h"
#include "ForestPearlEngine/FPGameInstance.h"
#include "ForestPearlEngine/FTransform.h"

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
		if (S.Muzzle >= (int)All.size()) continue;	//예고 중 배 종류가 바뀜
		FPVector3 Pos, Dir;
		Self.MuzzleWorld(Ship, All[S.Muzzle], Pos, Dir);
		Self.ChargeGlow(Pos, k);								//포 자리 빨간 빛 : 배를 따라감
		if (Self.GetTeam() == ETeam::Enemy) Mark->Preview(S.Spot, k);	//떨어질 자리 원 : 고정 (쏘면 AddShot 이 같은 자리에서 이어받음)
	}
}

int ChargeFire::Fire(ShipModel& Self, const std::vector<Shot>& Shots, bool bLight)
{
	FTransform Ship = Self.GetActorTransform();
	const std::vector<ShipModel::Muzzle>& All = Self.GetMuzzles();
	int Count = 0;
	for (const Shot& S : Shots)
	{
		if (S.Muzzle >= (int)All.size()) continue;
		FPVector3 Pos, Dir;
		Self.MuzzleWorld(Ship, All[S.Muzzle], Pos, Dir);
		//ponytail: 예고 동안 멀어져 닿을 수 없으면 45° 로 쏴서 덜 날아감 (원보다 앞에 떨어짐). 거슬리면 예고 시간 줄이기
		Self.Shoot(Pos, CannonBall::ArcDir(Pos, S.Spot), bLight);
		++Count;
	}
	return Count;
}
