#include "ASphere.h"
#include "ForestPearlEngine/FPStaticMeshComponent.h"
#include "ForestPearlEngine/FPAssetManager.h"
#include "ForestPearlEngine/FPGameInstance.h"

void ASphere::Initialize()
{
	SphereMesh = new FPStaticMeshComponent(this, "Sphere_StaticMesh");
	SphereMesh->SetupAttachment(RootComponent);

	// Engine이 제공하는 DefaultPBRMaterial(BaseColor/Metallic/Roughness/AO 등 기본값)을 그대로 적용
	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
	SphereMesh->SetMaterial(AssetManager->MakeMaterial("DefaultPBRMaterial"));
}

void ASphere::BeginPlay()
{
}

void ASphere::Tick()
{
	__super::Tick();
}
