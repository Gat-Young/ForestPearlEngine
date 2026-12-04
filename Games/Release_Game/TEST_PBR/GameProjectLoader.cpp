#include "ForestPearlEngine/GameProjectLoader.h"
#include "GameMode.h"
#include "GameController.h"
#include "ASkyLight.h"
#include "ASkySphere.h"
#include "ASphere.h"
#include "AFreeCam.h"

void RegistProjectName()
{
	FPPathManager::Get().Initialize("TEST_PBR");
	FPAssetLoader* AssetLoader = static_cast<FPAssetLoader*>(FPGameInstance::Get().GetAssetLoader());
	AssetLoader->LoadGameSetting("GameSetting.json");
}

void LoadLevel()
{
	FPAssetLoader* AssetLoader = static_cast<FPAssetLoader*>(FPGameInstance::Get().GetAssetLoader());
	AssetLoader->LoadLevelData("TestPBR", "TestPBR.json", AssetOwner::User);
}

void LoadClassRegist()
{
	FPGameProjectClassRegistry* ClassRegistry = static_cast<FPGameProjectClassRegistry*>(FPGameInstance::Get().GetClassRegister());
	ClassRegistry->Register<GameMode>("GameMode");
	ClassRegistry->Register<GameController>("GameController");
	ClassRegistry->Register<ASkyLight>("ASkyLight");
	ClassRegistry->Register<ASkySphere>("ASkySphere");
	ClassRegistry->Register<ASphere>("ASphere");
	ClassRegistry->Register<AFreeCam>("AFreeCam");
}

void LoadAssets()
{
	// 엔진이 기본으로 제공하는 StaticMesh(Sphere/SkyBoxQuad) · Material(DefaultPBRMaterial/DefaultSkyBoxMaterial) ·
	// Texture(DefaultSphereMap)만 사용하므로 이 프로젝트에서 따로 로드할 에셋이 없음
}

std::string ReturnStartLevel()
{
	return "TestPBR";
}
