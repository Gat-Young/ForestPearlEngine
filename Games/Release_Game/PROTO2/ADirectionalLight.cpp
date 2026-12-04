#include "ADirectionalLight.h"
#include "ForestPearlEngine/FPDirectionalLightComponent.h"

ADirectionalLight::ADirectionalLight()
{
	LightComponent = new FPDirectionalLightComponent(this);
	FPVector3 Dir{ -0.43f, -0.64f, -0.64f };
	LightComponent->SetDirection(Dir);
	LightComponent->SetShadowBias(0.45f);
	LightComponent->SetStrength(3.0f);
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

void ADirectionalLight::SetDirectionalLightColor()
{
	NowLight++;
	NowLight %= MaxLight;

	//낮 · 노을 · 밤 · 새벽
	static const FPVector4 Colors[] =
	{
		{ 1.0f, 1.0f, 1.0f, 1.0f },
		{ 0.901961f, 0.501961f, 0.101961f, 1.0f },
		{ 0.0f, 0.0f, 0.301961f, 1.0f },
		{ 0.301961f, 0.301961f, 0.701961f, 1.0f },
	};
	FPVector4 LightColor = Colors[NowLight];
	LightComponent->SetLightColor(LightColor);
}