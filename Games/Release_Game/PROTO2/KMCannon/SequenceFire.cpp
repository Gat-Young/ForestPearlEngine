#include "SequenceFire.h"
#include "ShipModel.h"
#include <algorithm>

namespace
{
	const float SEQUENCE_INTERVAL = 0.05f;	//★ 순차 발사 간격 (초)
}

int SequenceFire::Start(ShipModel& Self, const FPVector3& Target)
{
	if (IsFiring()) return 0;

	const std::vector<ShipModel::Muzzle>& Muzzles = Self.GetMuzzles();
	FTransform Ship = Self.GetActorTransform();
	Order.clear();
	for (int i = 0; i < (int)Muzzles.size(); i++)
	{
		FPVector3 Pos, Dir;
		if (Self.CanAim(Ship, Muzzles[i], Target, Pos, Dir)) Order.push_back(i);
	}
	//뱃머리 쪽부터 : 모델 앞 = +z
	std::sort(Order.begin(), Order.end(), [&](int a, int b) { return Muzzles[a].Pos.z > Muzzles[b].Pos.z; });
	Next = 0;
	Wait = 0.0f;
	return Update(Self, Target, 0.0f);
}

int SequenceFire::Update(ShipModel& Self, const FPVector3& Target, float dTime)
{
	if (!IsFiring()) return 0;

	const std::vector<ShipModel::Muzzle>& Muzzles = Self.GetMuzzles();
	FTransform Ship = Self.GetActorTransform();
	int Count = 0;
	Wait -= dTime;
	while (IsFiring() && Wait <= 0.0f)
	{
		int i = Order[Next++];
		FPVector3 Pos, Dir;
		if (i >= (int)Muzzles.size() || !Self.CanAim(Ship, Muzzles[i], Target, Pos, Dir)) continue;	//배가 바뀌었거나 이제 그쪽을 못 봄 → 건너뜀 (기다리지 않음)
		Self.Shoot(Pos, Dir);
		Wait += SEQUENCE_INTERVAL;
		++Count;
	}
	return Count;
}