#pragma once
#include "ForestPearlEngine/Object/Actor.h"

class FPStaticMeshComponent;

class ASkySphere : public FPActor
{
private:
	FPStaticMeshComponent* SkyMesh;

public:
	ASkySphere() = default;
	virtual void Initialize() override;
	virtual void BeginPlay() override;
	virtual void Tick() override;
};
