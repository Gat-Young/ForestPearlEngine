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

	// 다른 Actor가 현재 방향/색을 읽어갈 수 있도록 LightComponent를 공개
	FPDirectionalLightComponent* GetLightComponent() const { return LightComponent; }
};
