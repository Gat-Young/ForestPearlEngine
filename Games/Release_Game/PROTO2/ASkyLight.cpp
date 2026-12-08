#include "ASkyLight.h"
#include "ForestPearlEngine/FPSkyLightComponent.h"

ASkyLight::ASkyLight()
{
	SkyLightComponent = new FPSkyLightComponent(this);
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

void ASkyLight::SetSphereMap(const std::string& Name)
{
	SkyLightComponent->SetSphereMap(Name);
}

void ASkyLight::Tick()
{
	__super::Tick();
}
