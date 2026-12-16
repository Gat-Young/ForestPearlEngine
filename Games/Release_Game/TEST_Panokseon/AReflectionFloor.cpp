#include "AReflectionFloor.h"
#include "ForestPearlEngine/FPStaticMeshComponent.h"
#include "ForestPearlEngine/FPPlanarReflectionComponent.h"
#include "ForestPearlEngine/FPAssetManager.h"
#include "ForestPearlEngine/FPGameInstance.h"
#include "ForestPearlEngine/FPMaterialInterface.h"

void AReflectionFloor::Initialize()
{
	//바닥 Plane (Plane_StaticMesh는 회전 없이도 이미 위를 향함)
	FloorMesh = new FPStaticMeshComponent(this, "Plane_StaticMesh");
	FloorMesh->SetupAttachment(RootComponent);

	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
	FloorMesh->SetMaterial(AssetManager->MakeMaterial("ReflectionFloor_Material"));

	//반사 평면/행렬 계산용 컴포넌트. Forward(로컬 +Z)가 평면의 법선이 되므로,
	//바닥(위 방향, 로컬 +Y)과 일치하도록 90도 회전해서 사용 (시각적인 FloorMesh는 회전시키지 않음)
	ReflectionComponent = new FPPlanarReflectionComponent(this);
	ReflectionComponent->SetupAttachment(RootComponent);
	ReflectionComponent->SetRelativeRotation({ -90.0f, 0.0f, 0.0f });

	std::string FloorRenderTarget = "ReflectionFloor_RenderTarget";
	std::string FloorDepthStencil = "ReflectionFloor_DepthStencil";
	ReflectionComponent->SetRenderTarget(FloorRenderTarget);
	ReflectionComponent->SetDepthStencil(FloorDepthStencil);

	//바닥 자신은 반사 대상(RenderList)에서 제외
	ReflectionComponent->AddHiddenActor(this);
}

void AReflectionFloor::BeginPlay()
{

}

void AReflectionFloor::Tick()
{
	__super::Tick();
}

void AReflectionFloor::SetReflectionActive(bool Active)
{
	FloorMesh->SetActive(Active);
	ReflectionComponent->SetActive(Active);
}
