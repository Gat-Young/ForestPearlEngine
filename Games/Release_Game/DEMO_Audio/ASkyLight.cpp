#include "ASkyLight.h"
#include "ForestPearlEngine/FPSkyLightComponent.h"

ASkyLight::ASkyLight()
{
	SkyLightComponent = new FPSkyLightComponent(this);

	// Audio 데모는 환경광 자체가 목적이 아니므로 Engine 기본 SphereMap만 사용
	SkyLightComponent->SetSphereMap("DefaultSphereMap");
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
