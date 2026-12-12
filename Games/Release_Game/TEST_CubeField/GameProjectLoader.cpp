#include "ForestPearlEngine/GameProjectLoader.h"
#include "GameMode.h"
#include "GameController.h"
#include "ASkyLight.h"
#include "ASkySphere.h"
#include "ADirectionalLight.h"
#include "AFreeCam.h"
#include "ACube.h"
#include "ACubeFieldMesh.h"

void RegistProjectName()
{
	FPPathManager::Get().Initialize("TEST_CubeField");
	FPAssetLoader* AssetLoader = static_cast<FPAssetLoader*>(FPGameInstance::Get().GetAssetLoader());
	AssetLoader->LoadGameSetting("GameSetting.json");
}

void LoadLevel()
{
	FPAssetLoader* AssetLoader = static_cast<FPAssetLoader*>(FPGameInstance::Get().GetAssetLoader());
	AssetLoader->LoadLevelData("CubeField", "CubeField.json", AssetOwner::User);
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
	ClassRegistry->Register<ACube>("ACube");
	ClassRegistry->Register<ACubeFieldMesh>("ACubeFieldMesh");
}

void LoadAssets()
{
	// SkyBoxQuad / Cube_StaticMesh / DefaultMaterial / DefaultSphereMap 모두 엔진 기본 제공 에셋이라
	// 이 프로젝트에서 별도로 로드할 에셋이 없음.
	// CubeField169_StaticMesh(169개 Cube를 합친 Mesh)와 그 빨간색 Material만 이 프로젝트 전용 에셋이라 직접 로드함
	FPAssetLoader* AssetLoader = static_cast<FPAssetLoader*>(FPGameInstance::Get().GetAssetLoader());
	AssetLoader->LoadMaterial("CubeField_Red_Material.json", AssetOwner::User);
	AssetLoader->LoadStaticMesh("CubeField169_StaticMesh.json", AssetOwner::User);
}

std::string ReturnStartLevel()
{
	return "CubeField";
}
