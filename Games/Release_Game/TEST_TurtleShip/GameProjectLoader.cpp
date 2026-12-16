#include "ForestPearlEngine/GameProjectLoader.h"
#include "GameMode.h"
#include "GameController.h"
#include "ASkyLight.h"
#include "ASkySphere.h"
#include "ADirectionalLight.h"
#include "AFreeCam.h"
#include "ATurtleShip.h"
#include "AReflectionFloor.h"

void RegistProjectName()
{
	FPPathManager::Get().Initialize("TEST_TurtleShip");
	FPAssetLoader* AssetLoader = static_cast<FPAssetLoader*>(FPGameInstance::Get().GetAssetLoader());
	AssetLoader->LoadGameSetting("GameSetting.json");
}

void LoadLevel()
{
	//Level 은 Assets/GameLevels.json (Manifest) 에 이름 · 파일 경로를 적음
	FPAssetLoader* AssetLoader = static_cast<FPAssetLoader*>(FPGameInstance::Get().GetAssetLoader());
	AssetLoader->LoadLevelManifest("GameLevels.json", AssetOwner::User);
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
	ClassRegistry->Register<ATurtleShip>("ATurtleShip");
	ClassRegistry->Register<AReflectionFloor>("AReflectionFloor");
}

void LoadAssets()
{
	//Asset 은 Assets/GameAssets.json (Manifest) 에 Type 별 상대 경로로 적음 (Asset 추가 · 삭제 = Manifest 수정)
	FPAssetLoader* AssetLoader = static_cast<FPAssetLoader*>(FPGameInstance::Get().GetAssetLoader());
	AssetLoader->LoadAssetManifest("GameAssets.json", AssetOwner::User);
}

std::string ReturnStartLevel()
{
	return "TestTurtleShip";
}
