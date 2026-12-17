#include "ShipBuoyancy.h"
#include "ShipModel.h"
#include "../AOcean.h"
#include "ForestPearlEngine/FPGameTimer.h"
#include "ForestPearlEngine/FPSceneComponent.h"
#include "ForestPearlEngine/FPWorld.h"
#include "ForestPearlEngine/Utility/FPGameplayStatics.h"

void ShipBuoyancy::BindOcean()
{
	auto* Ocean = static_cast<AOcean*>(FPGameplayStatics::GetActorOfClass(Owner->GetWorld(), "AOcean"));
	SetOcean(Ocean ? Ocean->GetOceanComponent() : nullptr);
}

void ShipBuoyancy::UpdatePose(ShipModel* Model, FPSceneComponent& Root, float Roll, float Pitch)
{
	if (!Model) return;
	const auto* Timer = Owner->GetWorld()->GetGameTimer();
	float HeightChange = 0;
	FPQuaternion WaveTilt{};
	if (Solve(Model->GetBuoyancyHull(), Model->GetBuoyancyPivot(), Model->GetSteeringRoll(Roll),
		Timer->TotalTime(), Timer->DeltaTime(), WaveTilt, HeightChange))
		Root.AddWorldOffset({0, HeightChange, 0});
	Model->ApplyBuoyancyTilt(Roll, Pitch, WaveTilt);
}
