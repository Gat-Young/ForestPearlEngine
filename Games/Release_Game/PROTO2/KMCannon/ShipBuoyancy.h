#pragma once
#include "ForestPearlEngine/FPBuoyancyComponent.h"

class ShipModel;

class ShipBuoyancy : public FPBuoyancyComponent
{
public:
	using FPBuoyancyComponent::FPBuoyancyComponent;
	void BindOcean();
	void UpdatePose(ShipModel* Model, FPSceneComponent& Root, float Roll, float Pitch);
};
