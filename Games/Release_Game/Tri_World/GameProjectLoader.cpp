#include "ForestPearlEngine/GameProjectLoader.h"
#include "UI.h"
#include "GameMode.h"
#include "GameController.h"
#include "Player.h"
#include "Grid.h"
#include "Axis.h"
#include "Terrain.h"
#include "Tree.h"
#include "Windmill.h"
#include "WindmillWing.h"
#include "TripleWindmillWing.h"
#include "TripleWingWindmill.h"
#include "ADirectionalLight.h"
#include "ATorchLight.h"
#include "ABox.h"
#include "AWall.h"
#include "ALake.h"
#include "ADwaf.h"
#include "AMirror.h"
#include "AUtaTeapot.h"
#include "ASkyLight.h"
#include "ASkyBox.h"

void RegistProjectName()
{
	//Asset 을 읽으려면 Asset Root 가 먼저 정해져야 하므로, Project 이름만 여기에 하드코딩함
	FPPathManager::Get().Initialize("Tri_World");

	//ProjectName · StartLevel · GameSetting · Levels 는 Assets/GameProject.json 하나로 읽음
	FPAssetLoader* AssetLoader = static_cast<FPAssetLoader*>(FPGameInstance::Get().GetAssetLoader());
	AssetLoader->LoadGameProject("GameProject.json");
}

void LoadClassRegist()
{
	FPGameProjectClassRegistry* ClassRegistry = static_cast<FPGameProjectClassRegistry*>(FPGameInstance::Get().GetClassRegister());
	ClassRegistry->Register<GameMode>("GameMode");
	ClassRegistry->Register<GameController>("GameController");
	ClassRegistry->Register<UI>("UI");
	ClassRegistry->Register<Player>("Player");
	ClassRegistry->Register<Tree>("Tree");
	ClassRegistry->Register<Grid>("Grid");
	ClassRegistry->Register<Axis>("Axis");
	ClassRegistry->Register<Terrain>("Terrain");
	ClassRegistry->Register<Windmill>("Windmill");
	ClassRegistry->Register<WindmillWing>("WindmillWing");
	ClassRegistry->Register<TripleWindmillWing>("TripleWindmillWing");
	ClassRegistry->Register<TripleWingWindmill>("TripleWingWindmill");
	ClassRegistry->Register<ADirectionalLight>("ADirectionalLight");
	ClassRegistry->Register<ATorchLight>("ATorchLight");
	ClassRegistry->Register<ABox>("ABox");
	ClassRegistry->Register<AWall>("AWall");
	ClassRegistry->Register<ALake>("ALake");
	ClassRegistry->Register<ADwaf>("ADwaf");
	ClassRegistry->Register<AMirror>("AMirror");
	ClassRegistry->Register<AUtaTeapot>("AUtaTeapot");
	ClassRegistry->Register<ASkyLight>("ASkyLight");
	ClassRegistry->Register<ASkyBox>("ASkyBox");
}

void LoadAssets()
{
	//Asset 은 Assets/GameAssets.json (Manifest) 에 Type 별 상대 경로로 적음 (Asset 추가 · 삭제 = Manifest 수정)
	FPAssetLoader* AssetLoader = static_cast<FPAssetLoader*>(FPGameInstance::Get().GetAssetLoader());
	AssetLoader->LoadAssetManifest("GameAssets.json", AssetOwner::User);
}
