#include "FPWidgetComponent.h"
#include "FPGameInstance.h"
#include "FPWidgetComponentRenderProxyList.h"
#include "FPAssetManager.h"
#include "FPMaterialInterface.h"

FPWidgetComponent::FPWidgetComponent(FPActor* Owner) : FPMeshComponent(Owner, "Quad2D")
{
	FPWidgetComponentRenderProxyList* WidgetComponentRenderList = static_cast<FPWidgetComponentRenderProxyList*>(FPGameInstance::Get().GetWidgetComponentRenderList());
	WidgetComponentRenderList->RegistRenderList(this);
}

FPWidgetComponent::~FPWidgetComponent()
{
	FPWidgetComponentRenderProxyList* WidgetComponentRenderList = static_cast<FPWidgetComponentRenderProxyList*>(FPGameInstance::Get().GetWidgetComponentRenderList());
	WidgetComponentRenderList->UnregistRenderList(this);

	if (bOwnsMaterial && Material != nullptr) { delete Material; Material = nullptr; }
}

FPMaterialInterface* FPWidgetComponent::GetOrCreateMaterial()
{
	if (Material == nullptr)
	{
		FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
		Material = AssetManager->MakeMaterial("DefaultWidgetComponentMaterial", true);
		bOwnsMaterial = true;
	}

	return Material;
}
