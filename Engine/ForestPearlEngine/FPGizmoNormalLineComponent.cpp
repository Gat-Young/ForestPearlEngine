#include "FPGizmoNormalLineComponent.h"
#include "FPGameInstance.h"
#include "FPAssetManager.h"
#include "FPMeshNormalRenderProxyList.h"
#include <iostream>

void FPGizmoNormalLineComponent::RegistNormalRenderList(FTransform& OwnerTransform)
{
	FPMeshNormalRenderProxyList* NormalRenderList = static_cast<FPMeshNormalRenderProxyList*>(FPGameInstance::Get().GetNormalRenderList());
	RenderItem = NormalRenderList->RegistRenderList();

	if (RenderItem == nullptr) { std::cout << "[GizmoNormalLineComponent] : 등록 받은 렌더 아이템이 없습니다." << "\n"; return; }

	RenderItem->Active = &(this->isActive);
	RenderItem->MeshPath = &(MeshPath);
	RenderItem->NormalLength = &(NormalLength);

	RenderItem->Location = &(OwnerTransform.LocationMatrix);
	RenderItem->Rotation = &(OwnerTransform.RotationMatrix);
	RenderItem->Scale = &(OwnerTransform.ScaleMatrix);

	FPMaterialInterface* SelectedMaterial = Material;

	RenderItem->VertexShaderPath = SelectedMaterial->GetVertexShader();
	RenderItem->PixelShaderPath = SelectedMaterial->GetPixelShader();
}

FPGizmoNormalLineComponent::FPGizmoNormalLineComponent(FPActor* Owner, std::string& StaticMeshPath, FTransform& OwnerTransform) : FPPrimitiveComponent(Owner), MeshPath(StaticMeshPath)
{
	if (Material == nullptr) { Material = new FPMaterial(); }
	Material->SetVertexShader("NormalDebugVertexShader");
	Material->SetPixelShader("NormalDebugPixelShader");
	RegistNormalRenderList(OwnerTransform);
}

FPGizmoNormalLineComponent::~FPGizmoNormalLineComponent()
{
	//렌더 항목이 이 컴포넌트의 멤버 (MeshPath · isActive · Transform 행렬 · Material 의 셰이더 경로) 를 포인터로 가리키므로
	//소멸 전에 렌더 목록에서 먼저 해제 (안 하면 Renderer 가 해제된 메모리를 읽어 쓰레기 문자열 복사에서 bad_alloc 이 남)
	if (RenderItem != nullptr)
	{
		FPMeshNormalRenderProxyList* NormalRenderList = static_cast<FPMeshNormalRenderProxyList*>(FPGameInstance::Get().GetNormalRenderList());
		NormalRenderList->UnregistRenderList(RenderItem);
		RenderItem = nullptr;
	}

	//생성자에서 이 컴포넌트가 만든 Material
	delete Material;
	Material = nullptr;
}

void FPGizmoNormalLineComponent::SetMeshPath(const std::string& StaticMeshPath)
{
	this->MeshPath = StaticMeshPath;
}
