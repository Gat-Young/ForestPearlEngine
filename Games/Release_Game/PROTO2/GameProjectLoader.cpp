#include "ForestPearlEngine/GameProjectLoader.h"
#include "GameMode.h"
#include "GameController.h"
#include "ADirectionalLight.h"
#include "ASkyLight.h"
#include "ASkyBox.h"
#include "AWater.h"
#include "Axis.h"
#include "Grid.h"
#include "Ship.h"
#include "UI.h"
#include "Terrain.h"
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

	//KM_Cannon
	ClassRegistry->Register<UI>("UI");
	ClassRegistry->Register<Grid>("Grid");
	ClassRegistry->Register<Axis>("Axis");
	ClassRegistry->Register<Terrain>("Terrain");

	Loader_KMCannon::RegisterClasses();	//대포 모듈 : Cannon · CannonFireFX · CannonBall · Frigate · EnemyShip · KMGameMode · CannonFireEffectSystem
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

	Loader_KMCannon::LoadAssets();	//대포 모듈 : 대포 메쉬 + 발사 FX + 배 (Frigate01, PBR)

	//Terrain
	{
		AssetLoader->LoadVertexShader("TerrainVertexShader.json", AssetOwner::User);
		AssetLoader->LoadPixelShader("TerrainPixelShader.json", AssetOwner::User);

		AssetLoader->LoadTexture("Terrain/lnd_micro16_dds.json", AssetOwner::User);
		AssetLoader->LoadTexture("Terrain/Field_micro02_dds.json", AssetOwner::User);
		AssetLoader->LoadTexture("Terrain/mask2_png.json", AssetOwner::User);

		AssetLoader->LoadMaterial("Terrain/Terrain_Material.json", AssetOwner::User);

		AssetLoader->LoadStaticMesh("Terrain/Terrain_StaticMesh.json", AssetOwner::User);
	}
}

std::string ReturnStartLevel()
{
	return "Proto2";
}