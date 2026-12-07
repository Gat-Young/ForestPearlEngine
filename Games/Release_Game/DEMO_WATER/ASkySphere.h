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

	// F1 토글용 : true면 커스텀(DemoWaterSphereMap), false면 Engine 기본(DefaultSphereMap) 배경 텍스처 사용
	void SetUseCustomEnvironment(bool bUseCustom);
};
