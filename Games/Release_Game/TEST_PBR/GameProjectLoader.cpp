#include "ForestPearlEngine/GameProjectLoader.h"
#include "GameMode.h"
#include "GameController.h"
#include "ASkyLight.h"
#include "ASkySphere.h"
#include "ASphere.h"
#include "AFreeCam.h"
#include "ADirectionalLight.h"
#include "ALightColorSphere.h"
#include "Axis.h"

void RegistProjectName()
{
	//Asset 을 읽으려면 Asset Root 가 먼저 정해져야 하므로, Project 이름만 여기에 하드코딩함
	FPPathManager::Get().Initialize("TEST_PBR");

	//ProjectName · StartLevel · GameSetting · Levels 는 Assets/GameProject.json 하나로 읽음
	FPAssetLoader* AssetLoader = static_cast<FPAssetLoader*>(FPGameInstance::Get().GetAssetLoader());
	AssetLoader->LoadGameProject("GameProject.json");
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
	ClassRegistry->Register<ALightColorSphere>("ALightColorSphere");
	ClassRegistry->Register<Axis>("Axis");
}

void LoadAssets()
{
	//Asset 은 Assets/GameAssets.json (Manifest) 에 Type 별 상대 경로로 적음 (Asset 추가 · 삭제 = Manifest 수정)
	FPAssetLoader* AssetLoader = static_cast<FPAssetLoader*>(FPGameInstance::Get().GetAssetLoader());
	AssetLoader->LoadAssetManifest("GameAssets.json", AssetOwner::User);
}
