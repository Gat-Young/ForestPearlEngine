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
	FPPathManager::Get().Initialize("DEMO_Audio");
	FPAssetLoader* AssetLoader = static_cast<FPAssetLoader*>(FPGameInstance::Get().GetAssetLoader());
	AssetLoader->LoadGameSetting("GameSetting.json");
}

void LoadLevel()
{
	FPAssetLoader* AssetLoader = static_cast<FPAssetLoader*>(FPGameInstance::Get().GetAssetLoader());
	AssetLoader->LoadLevelData("AudioDemo", "AudioDemo.json", AssetOwner::User);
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
	FPAssetLoader* AssetLoader = static_cast<FPAssetLoader*>(FPGameInstance::Get().GetAssetLoader());
	AssetLoader->LoadSound("Small_Ocean.json", AssetOwner::User);
	AssetLoader->LoadSound("Cannon1.json", AssetOwner::User);
	AssetLoader->LoadSound("Cannon2.json", AssetOwner::User);
	AssetLoader->LoadSound("Cannon_Whoosh.json", AssetOwner::User);
}

std::string ReturnStartLevel()
{
	return "AudioDemo";
}
