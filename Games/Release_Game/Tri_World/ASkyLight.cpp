#include "ASkyLight.h"
#include "ForestPearlEngine/FPSkyLightComponent.h"

ASkyLight::ASkyLight()
{
	SkyLightComponent = new FPSkyLightComponent(this);
	SkyLightComponent->SetSphereMap("DefaultSphereMap");
	SkyLightComponent->SetLightIntnesity(0.5f);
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

//조명용 환경맵 교체. "CubeMap": false로 로드한 SphereMap(2:1) 텍스처 이름을 넘겨야 함
void ASkyLight::SetEnvironmentMap(std::string TextureName)
{
	SkyLightComponent->SetSphereMap(TextureName);
}
