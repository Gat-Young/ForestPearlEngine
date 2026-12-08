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

	Loader_KMCannon::LoadAssets();	//대포 모듈 : 대포 메쉬 + 발사 FX + 배 (Ships.json 의 종류들, PBR)

}

std::string ReturnStartLevel()
{
	return "Proto2";
}