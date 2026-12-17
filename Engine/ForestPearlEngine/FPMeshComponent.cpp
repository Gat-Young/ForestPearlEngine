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

	//이미 등록된 RenderItem이 있다면(SetStaticMesh로 재등록되는 경우) 중복 등록을 막기 위해 먼저 해제
	if (RenderItem != nullptr)
	{
		MeshRenderList->UnregistRenderList(RenderItem);
	}

	RenderItem = MeshRenderList->RegistRenderList();

	//Bounds를 깊이 정렬용으로 연결
	LocalBounds = CalculateBounds();
	RenderItem->Bounds = &LocalBounds;
	RenderItem->bFrustumCulling = &bFrustumCulling;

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