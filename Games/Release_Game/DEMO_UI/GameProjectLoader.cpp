#include "ForestPearlEngine/GameProjectLoader.h"
#include "GameMode.h"
#include "GameController.h"
#include "ASkyLight.h"
#include "ASkySphere.h"
#include "ADirectionalLight.h"
#include "AFreeCam.h"
#include "AUIReferenceCube.h"
#include "AUIHud.h"

void RegistProjectName()
{
	FPPathManager::Get().Initialize("DEMO_UI");
	FPAssetLoader* AssetLoader = static_cast<FPAssetLoader*>(FPGameInstance::Get().GetAssetLoader());
	AssetLoader->LoadGameSetting("GameSetting.json");
}

void LoadLevel()
{
	FPAssetLoader* AssetLoader = static_cast<FPAssetLoader*>(FPGameInstance::Get().GetAssetLoader());
	AssetLoader->LoadLevelData("UIDemo", "UIDemo.json", AssetOwner::User);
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
	ClassRegistry->Register<AUIReferenceCube>("AUIReferenceCube");
	ClassRegistry->Register<AUIHud>("AUIHud");
}

void LoadAssets()
{
	// UI 기능 테스트 : FPImage는 Texture를 지정하지 않으면 Engine의 DefaultUIImageMaterial(Default_Texture512)을
	// 그대로 사용하므로, 이 데모는 별도의 User Texture/Material 자산을 로드하지 않는다
}

std::string ReturnStartLevel()
{
	return "UIDemo";
}
