#include "ForestPearlEngine/GameProjectLoader.h"
#include "GameMode.h"
#include "GameController.h"
#include "ADirectionalLight.h"
#include "ASkyLight.h"
#include "ASkyBox.h"
#include "AWater.h"
#include "AOcean.h"
#include "Axis.h"
#include "Grid.h"
#include "Ship.h"
#include "UI.h"
#include "KMCannon/Loader_KMCannon.h"

void RegistProjectName()
{
	FPPathManager::Get().Initialize("PROTO2");
	FPAssetLoader* AssetLoader = static_cast<FPAssetLoader*>(FPGameInstance::Get().GetAssetLoader());
	AssetLoader->LoadGameSetting("GameSetting.json");
}

void LoadLevel()
{
	FPAssetLoader* AssetLoader = static_cast<FPAssetLoader*>(FPGameInstance::Get().GetAssetLoader());
	AssetLoader->LoadLevelData("Proto2", "Proto2.json", AssetOwner::User);
}

void LoadClassRegist()
{
	FPGameProjectClassRegistry* ClassRegistry = static_cast<FPGameProjectClassRegistry*>(FPGameInstance::Get().GetClassRegister());

	ClassRegistry->Register<GameController>("GameController");
	ClassRegistry->Register<ADirectionalLight>("ADirectionalLight");
	ClassRegistry->Register<ASkyLight>("ASkyLight");
	ClassRegistry->Register<ASkyBox>("ASkyBox");
	ClassRegistry->Register<AWater>("AWater");
	ClassRegistry->Register<AOcean>("AOcean");

	//KM_Cannon
	ClassRegistry->Register<UI>("UI");
	ClassRegistry->Register<Grid>("Grid");
	ClassRegistry->Register<Axis>("Axis");

	Loader_KMCannon::RegisterClasses();	//대포 모듈 : Cannon · CannonFireFX · CannonBall · ShipModel · EnemyShip · KMGameMode · CannonFireEffectSystem
}

void LoadAssets()
{
	FPAssetLoader* AssetLoader = static_cast<FPAssetLoader*>(FPGameInstance::Get().GetAssetLoader());

	//Water Shader Load
	AssetLoader->LoadVertexShader("WaterVertexShader.json", AssetOwner::User);
	AssetLoader->LoadPixelShader("WaterPixelShader.json", AssetOwner::User);

	//Water RenderTarget / DepthStencil Load
	AssetLoader->LoadRenderTargetTexture2D("Water_RenderTarget.json", AssetOwner::User);
	AssetLoader->LoadDepthStencil("Water_DepthStencil.json", AssetOwner::User);

	//Water Texture Load
	AssetLoader->LoadTexture("Water/WaterBump.json", AssetOwner::User);

	//Water Material Load
	AssetLoader->LoadMaterial("Water/Water_Material.json", AssetOwner::User);

	// Ocean Planar Reflection : Ocean이 반사면으로서 주변 장면을 캡처하는 RenderTarget / DepthStencil
	// (BumpWaterMaterial이 PlanarReflectionTex로 참조하므로 Material보다 먼저 로드)
	AssetLoader->LoadRenderTargetTexture2D("Ocean_RenderTarget.json", AssetOwner::User);
	AssetLoader->LoadDepthStencil("Ocean_DepthStencil.json", AssetOwner::User);

	// Bump Water : Ocean에 Bump 텍스처를 적용하기 위한 전용 Pixel Shader/Texture/Material
	// (Vertex Shader는 Engine의 DefaultOceanVertexShader를 그대로 재사용)
	AssetLoader->LoadPixelShader("BumpWaterPixelShader.json", AssetOwner::User);
	AssetLoader->LoadTexture("OceanBump.json", AssetOwner::User);
	AssetLoader->LoadMaterial("BumpWaterMaterial.json", AssetOwner::User);
	AssetLoader->LoadMaterial("PostProcessMaterial.json", AssetOwner::User);

	Loader_KMCannon::LoadAssets();	//대포 모듈 : 대포 메쉬 + 발사 FX + 배 (Ships.json 의 종류들, PBR)

}

std::string ReturnStartLevel()
{
	return "Proto2";
}