#include "ForestPearlEngine/GameProjectLoader.h"
#include "GameMode.h"
#include "GameController.h"
#include "ADirectionalLight.h"
#include "ASkyLight.h"
#include "ASkyBox.h"
#include "AWater.h"
#include "AOcean.h"
#include "Axis.h"
#include "Grid.h"
#include "Ship.h"
#include "UI.h"
#include "KMCannon/Loader_KMCannon.h"
#include "KMCannon/ShipModel_Turtleship.h"
#include "KMCannon/ShipModel_Frigate.h"
#include "KMCannon/ShipModel_ShipPinnacePBR.h"
#include "KMCannon/ShipModel_TurtleshipHD.h"
#include "KMCannon/ShipModel_Panokseon.h"

//////////////////////////////////////////////////////////////////////////////
// 배 모델 (ShipModel 자식 · 배 종류(ID)마다 하나) : 클래스 등록 (에셋은 Assets/GameAssets.json)
//   - 등록 순서 = 선택 순서 (플레이어 LShift + ← → · 처음 보이는 배 = 첫 번째)
//   - 배 추가 = KMCannon/ShipModel_<Id>.h / .cpp 를 만들고 (ShipModel_Frigate 를 본뜸) 여기 등록 한 줄 + Assets/GameAssets.json 에 그 배의 Texture · Material · StaticMesh 경로
//   - 레벨 JSON 에는 안 놓음 : 주인(Ship · EnemyShip)이 모든 종류의 클래스를 SpawnActor 로 미리 만들어 RootComponent 에 붙이고 Active 만 바꿈 (ShipModelSlot)
//////////////////////////////////////////////////////////////////////////////

template <typename T>
static void RegisterShipModel(FPGameProjectClassRegistry* ClassRegistry, const char* ClassName)
{
	ClassRegistry->Register<T>(ClassName);
	ShipModel::RegisterType(T::Type());
}

static void RegisterShipModels(FPGameProjectClassRegistry* ClassRegistry)
{
	RegisterShipModel<ShipModel_Turtleship>(ClassRegistry, "ShipModel_Turtleship");
	RegisterShipModel<ShipModel_Frigate>(ClassRegistry, "ShipModel_Frigate");
	RegisterShipModel<ShipModel_ShipPinnacePBR>(ClassRegistry, "ShipModel_ShipPinnacePBR");
	RegisterShipModel<ShipModel_TurtleshipHD>(ClassRegistry, "ShipModel_TurtleshipHD");
	RegisterShipModel<ShipModel_Panokseon>(ClassRegistry, "ShipModel_Panokseon");
}

void RegistProjectName()
{
	FPPathManager::Get().Initialize("PROTO2");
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

	ClassRegistry->Register<GameController>("GameController");
	ClassRegistry->Register<ADirectionalLight>("ADirectionalLight");
	ClassRegistry->Register<ASkyLight>("ASkyLight");
	ClassRegistry->Register<ASkyBox>("ASkyBox");
	ClassRegistry->Register<AWater>("AWater");
	ClassRegistry->Register<AOcean>("AOcean");

	//KM_Cannon
	ClassRegistry->Register<UI>("UI");
	ClassRegistry->Register<Grid>("Grid");
	ClassRegistry->Register<Axis>("Axis");

	Loader_KMCannon::RegisterClasses();	//대포 모듈 : Cannon · CannonFireFX · CannonBall · EnemyShip · KMGameMode · CannonFireEffectSystem
	RegisterShipModels(ClassRegistry);	//배 모델 : ShipModel_<Id> (배 종류마다 Actor 하나)
}

void LoadAssets()
{
	//Asset 은 Assets/GameAssets.json (Manifest) 에 Type 별 상대 경로로 적음
	//  Water · Ocean · 대포 모듈(KMCannon) · 배 모델(ShipModel_<Id>) 의 Shader · Texture · Material · StaticMesh · Sound 전부 포함
	FPAssetLoader* AssetLoader = static_cast<FPAssetLoader*>(FPGameInstance::Get().GetAssetLoader());
	AssetLoader->LoadAssetManifest("GameAssets.json", AssetOwner::User);
}

std::string ReturnStartLevel()
{
	return "Proto2";
}