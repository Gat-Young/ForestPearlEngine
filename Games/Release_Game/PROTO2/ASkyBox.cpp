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

void ASkyBox::UpdateSkySwap()
{
	bool bDown = (GetAsyncKeyState(VK_F8) & 0x8000) != 0;
	bool bPrev = bSwapHeld; bSwapHeld = bDown;
	if (!bDown || bPrev) return;		// 누른 순간만
	KMGameMode* Mode = dynamic_cast<KMGameMode*>(GetWorld()->GetAuthGameMode());
	if (Mode != nullptr && Mode->IsPaused()) return;	//설정창 (일시정지) 중엔 F8 안 받음

	int Next = 1 - SkyIndex;
	if (SkyMaterials[Next] == nullptr) { std::cout << "[SkyBox] material not found : " << SKY_MATERIAL[Next] << std::endl; return; }
	SkyIndex = Next;
	SkyBoxMesh->SetMaterial(SkyMaterials[SkyIndex]);

	ASkyLight* Light = static_cast<ASkyLight*>(FPGameplayStatics::GetActorOfClass(GetWorld(), "ASkyLight"));
	if (Light != nullptr) Light->SetSphereMap(SKY_SPHEREMAP[SkyIndex]);
	std::cout << "[SkyBox] sky : " << SKY_SPHEREMAP[SkyIndex] << std::endl;
}

void ASkyBox::BeginPlay()
{
}

void ASkyBox::Tick()
{
	__super::Tick();
	UpdateSkySwap();
}