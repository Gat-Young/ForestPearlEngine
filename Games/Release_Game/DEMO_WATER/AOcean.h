#pragma once
#include "ForestPearlEngine/Object/Actor.h"

class FPOceanComponent;

class AOcean : public FPActor
{
private:
	FPOceanComponent* OceanComponent;

public:
	AOcean() = default;
	virtual void Initialize() override;
	virtual void BeginPlay() override;
	virtual void Tick() override;
};
