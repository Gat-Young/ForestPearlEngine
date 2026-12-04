#pragma once
#include "ForestPearlEngine/Object/Actor.h"

class FPDirectionalLightComponent;

// Sphere의 PBR 머티리얼이 보이도록 Direct Lighting을 제공하는 방향광 Actor
class ADirectionalLight : public FPActor
{
private:
	FPDirectionalLightComponent* LightComponent;

public:
	ADirectionalLight();
	~ADirectionalLight();

	virtual void Initialize() override;
	virtual void BeginPlay() override;
	virtual void Tick() override;
};
