#include "ForestPearlEngine/GameProjectLoader.h"
#include "GameMode.h"
#include "GameController.h"
#include "ASkyLight.h"
#include "ADirectionalLight.h"
#include "AAudioListener.h"
#include "ACannon.h"
#include "ABGMPlayer.h"

void RegistProjectName()
{
	//Asset 을 읽으려면 Asset Root 가 먼저 정해져야 하므로, Project 이름만 여기에 하드코딩함
	FPPathManager::Get().Initialize("DEMO_Audio");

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
	ClassRegistry->Register<ADirectionalLight>("ADirectionalLight");
	ClassRegistry->Register<AAudioListener>("AAudioListener");
	ClassRegistry->Register<ACannon>("ACannon");
	ClassRegistry->Register<ABGMPlayer>("ABGMPlayer");
}

void LoadAssets()
{
	//Asset 은 Assets/GameAssets.json (Manifest) 에 Type 별 상대 경로로 적음 (Asset 추가 · 삭제 = Manifest 수정)
	FPAssetLoader* AssetLoader = static_cast<FPAssetLoader*>(FPGameInstance::Get().GetAssetLoader());
	AssetLoader->LoadAssetManifest("GameAssets.json", AssetOwner::User);
}
