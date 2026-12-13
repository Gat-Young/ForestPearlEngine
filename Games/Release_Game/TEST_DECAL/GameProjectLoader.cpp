#include "ForestPearlEngine/GameProjectLoader.h"
#include "GameMode.h"
#include "GameController.h"
#include "ASkyLight.h"
#include "ASkySphere.h"
#include "ADirectionalLight.h"
#include "AFreeCam.h"
#include "APlane.h"
#include "ACube.h"
#include "ADecal.h"

void RegistProjectName()
{
	FPPathManager::Get().Initialize("TEST_DECAL");
	FPAssetLoader* AssetLoader = static_cast<FPAssetLoader*>(FPGameInstance::Get().GetAssetLoader());
	AssetLoader->LoadGameSetting("GameSetting.json");
}

void LoadLevel()
{
	FPAssetLoader* AssetLoader = static_cast<FPAssetLoader*>(FPGameInstance::Get().GetAssetLoader());
	AssetLoader->LoadLevelData("TestDecal", "TestDecal.json", AssetOwner::User);
}

void LoadClassRegist()
{
	FPGameProjectClassRegistry* ClassRegistry = static_cast<FPGameProjectClassRegistry*>(FPGameInstance::Get().GetClassRegister());
	ClassRegistry->Register<GameMode>("GameMode");
	ClassRegistry->Register<GameController>("GameController");
	ClassRegistry->Register<ASkyLight>("ASkyLight");
	ClassRegistry->Register<ASkySphere>("ASkySphere");
	ClassRegistry->Register<ADirectionalLight>("ADirectionalLight");
	ClassRegistry->Register<AFreeCam>("AFreeCam");
	ClassRegistry->Register<APlane>("APlane");
	ClassRegistry->Register<ACube>("ACube");
	ClassRegistry->Register<ADecal>("ADecal");
}

void LoadAssets()
{
	// 엔진이 기본으로 제공하는 StaticMesh(Cube_StaticMesh, Plane_StaticMesh, SkyBoxQuad_StaticMesh) ·
	// Material(DefaultMaterial, DefaultSkyBoxMaterial) · Texture(DefaultSphereMap)는 그대로 사용하고,
	// Decal에 사용할 Texture/Material만 프로젝트에서 직접 로드함
	FPAssetLoader* AssetLoader = static_cast<FPAssetLoader*>(FPGameInstance::Get().GetAssetLoader());

	AssetLoader->LoadTexture("Decal/TestDecalTexture.json", AssetOwner::User);
	AssetLoader->LoadMaterial("TestDecalMaterial.json", AssetOwner::User);
}

std::string ReturnStartLevel()
{
	return "TestDecal";
}
