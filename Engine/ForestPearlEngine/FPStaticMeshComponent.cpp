#include "FPStaticMeshComponent.h"
#include "FPGameInstance.h"
#include "FPAssetManager.h"
#include "FPStaticMesh.h"
#include "FPMaterial.h"
#include "FPGizmoNormalLineComponent.h"
#include <iostream>

FPStaticMeshComponent::FPStaticMeshComponent(FPActor* Owner, std::string StaticMeshName) : FPMeshComponent(Owner, StaticMeshName)
{
	//AssetManager로 부터 MeshPath의 StaticMesh_Json 파일을 읽고 Static_Mesh 객체를 반환 받아 저장.
	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
	StaticMesh = AssetManager->GetStaticMesh(StaticMeshName);
	StencilRefValue = StaticMesh->GetStencilRefValue();
	bCustomDepthStencil = StaticMesh->GetCustomDepthStencil();

	//has-a 부품이므로 트리에 붙이지 않음 : 삭제는 이 Component 의 소멸자가 함
	GizmoNormalLine = new FPGizmoNormalLineComponent(this->GetOwner(), *(StaticMesh->GetNodeName()), WorldTransform);


	//기본 Material 은 StaticMesh 가 소유하고 이 Component 는 빌려 씀. 만들지 못했으면 빈 Material 을 StaticMesh 에 맡김
	if (*(StaticMesh->GetStaticMeshMaterial()) == nullptr) { StaticMesh->SetMaterial(new FPMaterial()); }
	Material = *(StaticMesh->GetStaticMeshMaterial());

	RegistMeshRenderList();
}

void FPStaticMeshComponent::SetRenderItemData()
{
	if (RenderItem == nullptr) { std::cout << "[StaticMeshComponent] : 등록 받은 렌더 아이템이 없습니다." << "\n"; }

	RenderItem->Active = &(this->isActive);

	RenderItem->OwnActor = (this->Owner);
	RenderItem->MeshPath = StaticMesh->GetMeshPath();
	RenderItem->NodeName = StaticMesh->GetNodeName();

	RenderItem->Location = &(this->WorldTransform.LocationMatrix);
	RenderItem->Rotation = &(this->WorldTransform.RotationMatrix);
	RenderItem->Scale = &(this->WorldTransform.ScaleMatrix);


	FPMaterialInterface* SelectedMaterial = nullptr;

	if (Material != nullptr)
	{
		SelectedMaterial = Material;
	}
	else
	{
		SelectedMaterial = *(StaticMesh->GetStaticMeshMaterial());
	}
	
	RenderItem->VertexShaderPath = SelectedMaterial->GetVertexShader();
	RenderItem->PixelShaderPath = SelectedMaterial->GetPixelShader();


	RenderItem->TwoSided = SelectedMaterial->GetTwoSided();

	RenderItem->BlendState = SelectedMaterial->GetBlendState();
	RenderItem->Detail = SelectedMaterial->GetDetail();
	RenderItem->bIsSky = SelectedMaterial->GetIsSky();
	RenderItem->bUsePlanarForwardReflections = SelectedMaterial->GetUsePlanarForwardReflections();
	RenderItem->StencilRefValue = &(this->StencilRefValue);
	RenderItem->bCustomDepthStencil = &(this->bCustomDepthStencil);
	RenderItem->bCastShadow = &(this->bCastShadow);

	RenderItem->VertexConstBuffer = SelectedMaterial->GetVertexConstantBufferRenderData();
	RenderItem->PixelConstBuffer = SelectedMaterial->GetPixelConstantBufferRenderData();
	RenderItem->InstanceBuffers = SelectedMaterial->GetInstanceBuffers();

	RenderItem->Resources = &(SelectedMaterial->GetReflectionData()->Resources);
	RenderItem->Samplers = &(SelectedMaterial->GetReflectionData()->Samplers);
}

FTransform FPStaticMeshComponent::GetSocketTransform(const std::string& SocketName) const
{
	FTransform SocketTransform;
	if (StaticMesh->GetSocketTransform(SocketName, SocketTransform))
	{
		//Scale 계산
		SocketTransform.Scale = WorldTransform.Scale * SocketTransform.Scale;

		SocketTransform.QuaternionRotation = FromEuler(SocketTransform.Rotation);
		//Rotation 계산 (부모 사원수 회전 * 로컬 사원수 회전)
		SocketTransform.QuaternionRotation = (WorldTransform.QuaternionRotation * SocketTransform.QuaternionRotation).Normalize();
		SocketTransform.Rotation = SocketTransform.QuaternionRotation.ToEuler();

		//Location 계산 (부모 위치 + Rotate(부모 회전 사원수, (자식 위치 * 부모 크기)) 
		SocketTransform.Location = WorldTransform.Location +
			Rotate(WorldTransform.QuaternionRotation, (SocketTransform.Location * WorldTransform.Scale));

		return SocketTransform;
	}
	return WorldTransform;
}

FPStaticMeshComponent::~FPStaticMeshComponent()
{
	delete GizmoNormalLine;
	GizmoNormalLine = nullptr;

	//RenderItem 이 StaticMesh 의 이름 · Material 을 가리키지만, 이어지는 FPMeshComponent 소멸자가 읽지 않고 해제함
	delete StaticMesh;
	StaticMesh = nullptr;
}

void FPStaticMeshComponent::SetActive(bool Active)
{
	this->isActive = Active;
	GizmoNormalLine->SetActive(Active);
}

void FPStaticMeshComponent::SetStaticMesh(std::string StaticMeshName)
{
	//AssetManager로 부터 MeshPath의 StaticMesh_Json 파일을 읽고 Static_Mesh 객체를 반환 받아 저장.
	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
	FPStaticMesh* PreviousMesh = StaticMesh;
	StaticMesh = AssetManager->GetStaticMesh(StaticMeshName);

	//Mesh 를 바꿔도 Component 의 Material 은 유지됨 : 이전 StaticMesh 의 기본 Material 을 쓰는 중이면 새 StaticMesh 로 소유권을 옮김
	if (Material == *(PreviousMesh->GetStaticMeshMaterial()))
	{
		std::swap(*(StaticMesh->GetStaticMeshMaterial()), *(PreviousMesh->GetStaticMeshMaterial()));
	}

	StencilRefValue = StaticMesh->GetStencilRefValue();
	bCustomDepthStencil = StaticMesh->GetCustomDepthStencil();
	GizmoNormalLine->SetMeshPath(*(StaticMesh->GetNodeName()));
	RegistMeshRenderList();

	//RenderItem 을 새 StaticMesh 로 다시 등록한 뒤에 해제
	delete PreviousMesh;
}

void FPStaticMeshComponent::SetStencilRefValue(int InStencilRefValue)
{
	//Stencil 참조 값은 CustomDepthStencil에 기록됨 (0 ~ 255)
	if (InStencilRefValue < 0) InStencilRefValue = 0;
	if (InStencilRefValue > 255) InStencilRefValue = 255;
	this->StencilRefValue = InStencilRefValue;
}

int FPStaticMeshComponent::GetStencilRefValue() const
{
	return this->StencilRefValue;
}

void FPStaticMeshComponent::SetCustomDepthStencil(bool bInCustomDepthStencil)
{
	this->bCustomDepthStencil = bInCustomDepthStencil;
}

bool FPStaticMeshComponent::GetCustomDepthStencil() const
{
	return this->bCustomDepthStencil;
}

//StaticMesh의 Bounds 정보를 가져와 Local Bounds로 사용
FPBoxSphereBounds FPStaticMeshComponent::CalculateBounds()
{
	if (StaticMesh == nullptr) { return __super::CalculateBounds(); }

	return StaticMesh->GetBounds();
}
