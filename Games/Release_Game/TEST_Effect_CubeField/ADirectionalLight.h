#pragma once
#include "ForestPearlEngine/Object/Actor.h"

class FPDirectionalLightComponent;

// Cube들이 입체감 있게 보이도록 Direct Lighting과 Shadow를 제공하는 방향광 Actor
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
