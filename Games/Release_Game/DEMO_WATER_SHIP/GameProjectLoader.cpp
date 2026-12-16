#include "ForestPearlEngine/GameProjectLoader.h"
#include "GameMode.h"
#include "GameController.h"
#include "Player.h"
#include "ADirectionalLight.h"
#include "ASkyLight.h"
#include "ASkyBox.h"
#include "AWater.h"
#include "AColorBox.h"
#include "Cannon.h"
#include "CannonFireFX.h"
#include "CannonFireEffectSystem.h"
#include "CannonBall.h"
#include "Frigate.h"
#include <string>

void RegistProjectName()
{
	//Asset 을 읽으려면 Asset Root 가 먼저 정해져야 하므로, Project 이름만 여기에 하드코딩함
	FPPathManager::Get().Initialize("DEMO_WATER_SHIP");

	//ProjectName · StartLevel · GameSetting · Levels 는 Assets/GameProject.json 하나로 읽음
	FPAssetLoader* AssetLoader = static_cast<FPAssetLoader*>(FPGameInstance::Get().GetAssetLoader());
	AssetLoader->LoadGameProject("GameProject.json");
}

void LoadClassRegist()
{
	FPGameProjectClassRegistry* ClassRegistry = static_cast<FPGameProjectClassRegistry*>(FPGameInstance::Get().GetClassRegister());
	ClassRegistry->Register<GameMode>("GameMode");
	ClassRegistry->Register<GameController>("GameController");
	ClassRegistry->Register<Player>("Player");
	ClassRegistry->Register<ADirectionalLight>("ADirectionalLight");
	ClassRegistry->Register<ASkyLight>("ASkyLight");
	ClassRegistry->Register<ASkyBox>("ASkyBox");
	ClassRegistry->Register<AWater>("AWater");
	ClassRegistry->Register<AColorBox>("AColorBox");

	//KMCannon (ported, API/Input/Loader facade dropped)
	ClassRegistry->Register<Cannon>("Cannon");
	ClassRegistry->Register<CannonSocket>("CannonSocket");
	ClassRegistry->Register<CannonFireFX>("CannonFireFX");
	ClassRegistry->Register<CannonBall>("CannonBall");
	ClassRegistry->Register<Frigate>("Frigate");

	//Custom EffectSystem 등록 : 발사 연기 · 총구 섬광 (FPEffectSystemManager::GetOrCreate<CannonFireEffectSystem>()으로 사용)
	ClassRegistry->RegisterEffectSystem<CannonFireEffectSystem>("CannonFireEffectSystem");
}

void LoadAssets()
{
	//Asset 은 Assets/GameAssets.json (Manifest) 에 Type 별 상대 경로로 적음 (Asset 추가 · 삭제 = Manifest 수정)
	FPAssetLoader* AssetLoader = static_cast<FPAssetLoader*>(FPGameInstance::Get().GetAssetLoader());
	AssetLoader->LoadAssetManifest("GameAssets.json", AssetOwner::User);
}
