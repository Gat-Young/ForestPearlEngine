#include "ASphere.h"
#include "ForestPearlEngine/FPStaticMeshComponent.h"
#include "ForestPearlEngine/FPAssetManager.h"
#include "ForestPearlEngine/FPGameInstance.h"

void ASphere::Initialize()
{
	SphereMesh = new FPStaticMeshComponent(this, "Sphere_StaticMesh");
	SphereMesh->SetupAttachment(RootComponent);

	// 프로젝트에서 직접 수정 가능한 PBRTestMaterial(Assets/Material/PBRTestMaterial.json)을 적용
	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
	SphereMesh->SetMaterial(AssetManager->MakeMaterial("PBRTestMaterial"));
}

void ASphere::BeginPlay()
{
}

void ASphere::Tick()
{
	__super::Tick();
}
