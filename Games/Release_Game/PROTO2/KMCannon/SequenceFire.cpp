#include "SequenceFire.h"
#include "ShipModel.h"
#include <algorithm>

namespace
{
	const float SEQUENCE_INTERVAL = TargetFire::SequenceInterval;	//★ 순차 발사 간격 (초) : 값은 TargetFire.h 의 SequenceInterval
}

int SequenceFire::Start(ShipModel& Self, EPlayerAttackDirection Direction)
{
	if (IsFiring() || Direction == EPlayerAttackDirection::None) return 0;

	const std::vector<ShipModel::Muzzle>& Muzzles = Self.GetMuzzles();
	Order.clear();
	for (int i = 0; i < (int)Muzzles.size(); i++)
	{
		if (Self.GetMuzzleAttackDirection(Muzzles[i]) == Direction && Self.Reserve(i)) Order.push_back({ i, {} });
	}
	bTargeted = false;
	return Begin(Self);
}

int SequenceFire::StartTargeted(ShipModel& Self, const FPVector3& Target)
{
	if (IsFiring()) return 0;

	TargetFire::CollectShots(Self, Target, Order);
	Order.erase(std::remove_if(Order.begin(), Order.end(), [&](const TargetFire::PlannedShot& Shot)
	{
		return !Self.Reserve(Shot.Index);
	}), Order.end());
	bTargeted = true;
	return Begin(Self);
}

int SequenceFire::Begin(ShipModel& Self)
{
	//쏘는 순서는 매번 무작위 (일렬로 훑지 않음)
	TargetFire::ShuffleShots(Order);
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
		Cancel();
		return 0;
	}

	int Count = 0;
	Wait -= DeltaTime;
	while (IsFiring() && Wait <= 0.0f)
	{
		const auto& Shot = Order[Next++];
		const FPVector3* Target = bTargeted ? &Shot.LandingPoint : nullptr;
		if (!Self.TryFireMuzzle(Shot.Index, Target, true)) continue;
		Wait += SEQUENCE_INTERVAL;
		++Count;
	}
	return Count;
}

void SequenceFire::Cancel()
{
	while (ActiveModel && IsFiring()) ActiveModel->Release(Order[Next++].Index);
	ActiveModel = nullptr;
	Order.clear();
	Next = 0;
}
