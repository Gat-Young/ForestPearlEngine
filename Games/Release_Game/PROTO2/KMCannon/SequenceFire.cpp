#include "SequenceFire.h"
#include "ShipModel.h"
#include <algorithm>

namespace
{
	const float SEQUENCE_INTERVAL = 0.05f;	//★ 순차 발사 간격 (초)
}

int SequenceFire::Start(ShipModel& Self, EPlayerAttackDirection Direction)
{
	if (IsFiring() || Direction == EPlayerAttackDirection::None) return 0;

	const std::vector<ShipModel::Muzzle>& Muzzles = Self.GetMuzzles();
	Order.clear();
	for (int i = 0; i < (int)Muzzles.size(); i++)
	{
		if (Self.GetMuzzleAttackDirection(Muzzles[i]) == Direction) Order.push_back(i);
	}
	//모델의 -Z 쪽인 선수부터 쏜다.
	std::sort(Order.begin(), Order.end(), [&](int A, int B) { return Muzzles[A].Pos.z < Muzzles[B].Pos.z; });
	ActiveModel = &Self;
	Next = 0;
	Wait = 0.0f;
	return Update(Self, 0.0f);
}

int SequenceFire::Update(ShipModel& Self, float DeltaTime)
{
	if (!IsFiring()) return 0;
	if (ActiveModel != &Self)
	{
		Next = Order.size();
		return 0;
	}

	const std::vector<ShipModel::Muzzle>& Muzzles = Self.GetMuzzles();
	FTransform Ship = Self.GetActorTransform();
	int Count = 0;
	Wait -= DeltaTime;
	while (IsFiring() && Wait <= 0.0f)
	{
		int i = Order[Next++];
		FPVector3 Pos, Dir;
		if (i >= (int)Muzzles.size()) continue;
		Self.MuzzleWorld(Ship, Muzzles[i], Pos, Dir);
		Self.Shoot(Pos, Dir);
		Wait += SEQUENCE_INTERVAL;
		++Count;
	}
	return Count;
}
