#include "ChargeFire.h"
#include "ShipModel.h"
#include "HitIndicator.h"
#include "ForestPearlEngine/Utility/FPGameplayStatics.h"
#include <algorithm>

void ChargeFire::Cancel(Volley& V)
{
	if (V.Marks) V.Marks->Release(V.AreaId);
	V.Marks = nullptr;
	V.AreaId = 0;
	V.Shots.clear();
	V.Next = 0;
	V.Wait = 0.0f;
	V.bFiring = false;
}

int ChargeFire::LockTowardTarget(ShipModel& Self, const FPVector3& Target, Volley& V)
{
	Cancel(V);
	auto* Marks = static_cast<HitIndicator*>(FPGameplayStatics::GetActorOfClass(Self.GetWorld(), "HitIndicator"));
	if (!Marks) return 0;

	TargetFire::CollectShots(Self, { Target.x, CannonBall::GetWaterY(), Target.z }, V.Shots, true);
	if (V.Shots.empty()) return 0;

	FPVector3 Min = V.Shots.front().LandingPoint;
	FPVector3 Max = Min;
	for (const auto& Shot : V.Shots)
	{
		const auto& P = Shot.LandingPoint;
		Min.x = (std::min)(Min.x, P.x);
		Min.z = (std::min)(Min.z, P.z);
		Max.x = (std::max)(Max.x, P.x);
		Max.z = (std::max)(Max.z, P.z);
	}

	//착탄점의 범위를 타원형 경고 하나로 감싸며 가장자리에도 여유를 둔다.
	constexpr float CornerScale = 1.414214f / 0.92f;
	const FPVector2 Size = { (Max.x - Min.x) * CornerScale + 6.0f, (Max.z - Min.z) * CornerScale + 6.0f };
	V.AreaId = Marks->PreviewArea((Min + Max) * 0.5f, Size);
	if (!V.AreaId)
	{
		Cancel(V);
		return 0;
	}
	V.Marks = Marks;
	return static_cast<int>(V.Shots.size());
}

void ChargeFire::Charge(const Volley& V, float Progress)
{
	if (V.Marks) V.Marks->UpdateMark(V.AreaId, Progress, false);
}

int ChargeFire::Validate(ShipModel& Self, Volley& V)
{
	V.Shots.erase(std::remove_if(V.Shots.begin(), V.Shots.end(), [&](const auto& Shot)
	{
		FPVector3 Pos, Dir;
		return !Self.Solve(Shot.Index, Shot.LandingPoint, Pos, Dir);
	}), V.Shots.end());
	return static_cast<int>(V.Shots.size());
}

int ChargeFire::BeginFire(ShipModel& Self, Volley& V)
{
	//쏘는 순서는 무작위. 포탄이 날아가는 동안에도 예고 원이 남도록 다 쏠 때까지 원을 쥐고 있음
	TargetFire::ShuffleShots(V.Shots);
	V.Next = 0;
	V.Wait = 0.0f;
	V.bFiring = true;
	return UpdateFire(Self, V, 0.0f);
}

int ChargeFire::UpdateFire(ShipModel& Self, Volley& V, float DeltaTime)
{
	if (!V.bFiring) return 0;

	int Count = 0;
	V.Wait -= DeltaTime;
	//쏘는 순간 포구 위치로 다시 확인해서 쏠 수 없게 된 포는 건너뜀 (간격도 안 씀)
	while (V.Next < V.Shots.size() && V.Wait <= 0.0f)
	{
		const auto& Shot = V.Shots[V.Next++];
		if (!Self.TryFireMuzzle(Shot.Index, &Shot.LandingPoint, false, V.AreaId)) continue;
		V.Wait += TargetFire::SequenceInterval;
		++Count;
	}
	if (V.Next >= V.Shots.size()) Cancel(V);
	return Count;
}
