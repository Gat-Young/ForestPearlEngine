#include "ADirectionalLight.h"
#include "ForestPearlEngine/FPDirectionalLightComponent.h"

ADirectionalLight::ADirectionalLight()
{
	// CastShadow는 FPDirectionalLightComponent 기본값이 true라 Cascade Shadow Map이 바로 적용됨
	LightComponent = new FPDirectionalLightComponent(this);
	FPVector3 Dir{ -1.0f, -1.0f, -1.0f };
	LightComponent->SetDirection(Dir);
	LightComponent->SetShadowBias(0.45f);
	LightComponent->SetStrength(1.0f);
}

ADirectionalLight::~ADirectionalLight()
{
}

void ADirectionalLight::Initialize()
{
}

void ADirectionalLight::BeginPlay()
{
}

void ADirectionalLight::Tick()
{
	__super::Tick();
}
