#include "ASkyBox.h"
#include "ForestPearlEngine/FPStaticMeshComponent.h"
#include "ForestPearlEngine/FPAssetManager.h"
#include "ForestPearlEngine/FPGameInstance.h"
#include "ForestPearlEngine/Utility/FPGameplayStatics.h"
#include "ForestPearlEngine/FPWorld.h"
#include "KMCannon/KMGameMode.h"
#include "ASkyLight.h"
#include <Windows.h>
#include <iostream>

namespace
{
	// 재질 이름 · SkyLight SphereMap 이름 (SkyMaterials 와 같은 순서)
	const char* SKY_MATERIAL[2] = { "DefaultSkyBoxMaterial", "Sky_Trapdoor_Material" };
	const char* SKY_SPHEREMAP[2] = { "DefaultSphereMap", "Sky_Trapdoor_jpg" };
}

void ASkyBox::Initialize()
{
	SkyBoxMesh = new FPStaticMeshComponent(this, "SkyBoxQuad_StaticMesh");
	SkyBoxMesh->SetupAttachment(RootComponent);

	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
	for (int i = 0; i < 2; ++i)
	{
		SkyMaterials[i] = AssetManager->MakeMaterial(SKY_MATERIAL[i]);
	}
}

void ASkyBox::BeginPlay()
{
}

void ASkyBox::Tick()
{
	__super::Tick();

}