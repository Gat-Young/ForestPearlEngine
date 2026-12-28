#include "FPSkyLightComponent.h"
#include "FPGameInstance.h"
#include "FPAssetManager.h"

FPSkyLightComponent::FPSkyLightComponent(FPActor* Owner) : FPLightComponentBase(Owner)
{
	RegistSkyLightRenderList();

	SetSphereMap(this->SphereMap);
}

FPSkyLightComponent::~FPSkyLightComponent()
{
	//Proxy 가 이 Component 의 멤버를 가리키므로 소멸 전에 해제
	static_cast<FPSkyLightRenderProxyList*>(FPGameInstance::Get().GetSkyLightRenderList())->UnregistRenderList(RenderItem);
	RenderItem = nullptr;
}

void FPSkyLightComponent::RegistSkyLightRenderList()
{
	//SkyLight Render List에 등록
	FPSkyLightRenderProxyList* SkyLightRenderList = static_cast<FPSkyLightRenderProxyList*>(FPGameInstance::Get().GetSkyLightRenderList());
	RenderItem = SkyLightRenderList->RegistRenderList();

	if (RenderItem == nullptr) { return; }

	RenderItem->Active = &(this->isActive);
	RenderItem->LightIntensity = &(this->LightIntensity);
	RenderItem->LightColor = &(this->LightColor);
	RenderItem->SphereMap = &(this->SphereMap);
	RenderItem->IrradianceMap = &(this->IrradianceMap);
	RenderItem->PrefilteredMap = &(this->PrefilteredMap);
}

void FPSkyLightComponent::SetRealTimeCapture(bool RealTimeCapture)
{
	this->RealTimeCapture = RealTimeCapture;
}

void FPSkyLightComponent::SetLightIntnesity(float Intensity)
{
	this->LightIntensity = Intensity;
}

void FPSkyLightComponent::SetLightColor(FPVector4 Color)
{
	this->LightColor = Color;
}

void FPSkyLightComponent::SetSphereMap(std::string SphereMap)
{
	this->SphereMap = SphereMap;

	this->IrradianceMap = SphereMap + "_IrradianceMap";
	this->PrefilteredMap = SphereMap + "_PrefilteredMap";

	//이미 구워져 있다면(같은 이름) AssetManager가 재사용하고, 없을 때만 굽기 큐에 쌓임
	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
	AssetManager->RequestIBLBake(this->SphereMap, this->IrradianceMap, this->PrefilteredMap);
}
