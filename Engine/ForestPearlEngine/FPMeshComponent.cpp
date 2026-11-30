#include "FPMeshComponent.h"
#include "FPAssetManager.h"
#include "FPGameInstance.h"
#include "Renderers/FPRenderingCommon.h"
#include <iostream>

FPMeshComponent::FPMeshComponent(FPActor* Owner, std::string MeshName) : FPPrimitiveComponent(Owner), MeshName(MeshName)
{

}

void FPMeshComponent::RegistMeshRenderList()
{
	FPMeshRenderProxyList* MeshRenderList = static_cast<FPMeshRenderProxyList*>(FPGameInstance::Get().GetMeshRenderList());
	RenderItem = MeshRenderList->RegistRenderList();

	SetRenderItemData();
}

void FPMeshComponent::SetMaterial(FPMaterialInterface* Material)
{
	this->Material = Material;
	SetRenderItemData();
}

FPMaterialInterface& FPMeshComponent::GetMaterial()
{
	return *(this->Material);
}

FPMeshComponent::~FPMeshComponent()
{
	FPMeshRenderProxyList* MeshRenderList = static_cast<FPMeshRenderProxyList*>(FPGameInstance::Get().GetMeshRenderList());
	MeshRenderList->UnregistRenderList(RenderItem);
}