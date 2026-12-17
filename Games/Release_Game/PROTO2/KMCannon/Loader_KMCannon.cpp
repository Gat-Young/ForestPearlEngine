#include "Loader_KMCannon.h"
#include "ForestPearlEngine/GameProjectLoader.h"
#include "Cannon.h"
#include "CannonFireFX.h"
#include "CannonFireEffectSystem.h"
#include "CannonBall.h"
#include "ShipWakeFX.h"
#include "HitIndicator.h"
#include "ForestPearlEngine/Utility/FPPathManager.h"
#include <filesystem>
#include <iostream>
#include "EnemyShip_Turtleship.h"
#include "EnemyShip_Frigate.h"
#include "EnemyShip_ShipPinnacePBR.h"
#include "EnemyShip_TurtleshipHD.h"
#include "EnemyShip_Panokseon.h"
#include "KMGameMode.h"
#include "../Ship.h"
#include "KMSound.h"
#include <string>

void Loader_KMCannon::RegisterClasses()
{
	FPGameProjectClassRegistry* ClassRegistry = static_cast<FPGameProjectClassRegistry*>(FPGameInstance::Get().GetClassRegister());

	ClassRegistry->Register<Cannon>("Cannon");
	ClassRegistry->Register<CannonSocket>("CannonSocket");
	ClassRegistry->Register<CannonFireFX>("CannonFireFX");
	ClassRegistry->Register<CannonBall>("CannonBall");
	ClassRegistry->Register<ShipWakeFX>("ShipWakeFX");	//배 물거품 : 뱃머리 V자 판 + 고물 거품 조각
	ClassRegistry->Register<Ship>("Ship");
	//적 배 몸통 : 배 종류마다 Actor 하나 (EnemyShip 은 공통 부모라 직접 등록하지 않음). 각자 자기 ShipModel 하나만 만들어 붙임
	ClassRegistry->Register<EnemyShip_Turtleship>("EnemyShip_Turtleship");
	ClassRegistry->Register<EnemyShip_Frigate>("EnemyShip_Frigate");
	ClassRegistry->Register<EnemyShip_ShipPinnacePBR>("EnemyShip_ShipPinnacePBR");
	ClassRegistry->Register<EnemyShip_TurtleshipHD>("EnemyShip_TurtleshipHD");
	ClassRegistry->Register<EnemyShip_Panokseon>("EnemyShip_Panokseon");

	ClassRegistry->Register<KMSound>("KMSound");		//소리 : 배경음 (페이즈별)
	ClassRegistry->Register<KMGameMode>("KMGameMode");	//레벨 JSON "gamemode"

	//Custom EffectSystem : 연기 · 총구 섬광 (FPEffectSystemManager::GetOrCreate<CannonFireEffectSystem>()으로 사용)
	ClassRegistry->RegisterEffectSystem<CannonFireEffectSystem>("CannonFireEffectSystem");
	ClassRegistry->RegisterEffectSystem<HitIndicator>("HitIndicator");	//적 포탄 착탄 예고 (ShipModel 이 씀)
}
