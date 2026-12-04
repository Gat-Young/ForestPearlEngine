#include "ASkyLight.h"
#include "ForestPearlEngine/FPSkyLightComponent.h"

ASkyLight::ASkyLight()
{
	SkyLightComponent = new FPSkyLightComponent(this);

	// CFA 복도 파노라마를 환경광(IBL)으로 사용
	SkyLightComponent->SetSphereMap("DemoWaterSphereMap");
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
