#include "ForestPearlEngine/GameProjectLoader.h"
#include "GameMode.h"
#include "GameController.h"
#include "ASkyLight.h"
#include "ASkySphere.h"
#include "ASphere.h"
#include "AFreeCam.h"
#include "ADirectionalLight.h"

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
	ClassRegistry->Register<ADirectionalLight>("ADirectionalLight");
}

void LoadAssets()
{
	// 엔진이 기본으로 제공하는 StaticMesh(Sphere/SkyBoxQuad) · Material(DefaultSkyBoxMaterial) ·
	// Texture(DefaultSphereMap)는 그대로 사용하고, Sphere에 적용할 PBRTestMaterial만 프로젝트에서 직접 로드함
	FPAssetLoader* AssetLoader = static_cast<FPAssetLoader*>(FPGameInstance::Get().GetAssetLoader());
	AssetLoader->LoadMaterial("PBRTestMaterial.json", AssetOwner::User);
}

std::string ReturnStartLevel()
{
	return "TestPBR";
}
