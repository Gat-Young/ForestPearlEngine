#include "ASkyLight.h"
#include "ForestPearlEngine/FPSkyLightComponent.h"

ASkyLight::ASkyLight()
{
	SkyLightComponent = new FPSkyLightComponent(this);

	// 엔진 기본 SphereMap(DefaultSphereMap)을 그대로 환경광(IBL)으로 사용
	SkyLightComponent->SetLightIntnesity(1.0f);
}

ASkyLight::~ASkyLight()
{
}

void ASkyLight::Initialize()
{
}

void ASkyLight::BeginPlay()
{
}

void ASkyLight::Tick()
{
	__super::Tick();
}
