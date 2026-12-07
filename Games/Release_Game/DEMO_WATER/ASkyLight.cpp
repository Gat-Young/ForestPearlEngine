#include "ASkyLight.h"
#include "ForestPearlEngine/FPSkyLightComponent.h"

ASkyLight::ASkyLight()
{
	SkyLightComponent = new FPSkyLightComponent(this);

	// F1(GameController::ToggleSkySphere)로 토글되는 환경광(IBL). 시작 상태는 커스텀 SphereMap 사용(true)
	SetUseCustomEnvironment(true);
	SkyLightComponent->SetLightIntnesity(1.0f);
}

ASkyLight::~ASkyLight()
{
}

void ASkyLight::SetUseCustomEnvironment(bool bUseCustom)
{
	// 기본 DefaultSphereMap <-> CFA 복도 파노라마(DemoWaterSphereMap) Toggle (ASkySphere의 배경 텍스처와 동일한 텍스처)
	SkyLightComponent->SetSphereMap(bUseCustom ? "DemoWaterSphereMap" : "DefaultSphereMap");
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
