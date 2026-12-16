#include "Loader_KMCannon.h"
#include "ForestPearlEngine/GameProjectLoader.h"
#include "Cannon.h"
#include "CannonFireFX.h"
#include "CannonFireEffectSystem.h"
#include "CannonBall.h"
#include "ShipWakeFX.h"
#include "ShipWakeEffectSystem.h"
#include "HitIndicator.h"
#include "ForestPearlEngine/Utility/FPPathManager.h"
#include <filesystem>
#include <iostream>
#include "EnemyShip.h"
#include "KMGameMode.h"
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
	ClassRegistry->Register<EnemyShip>("EnemyShip");	//적 배 몸통 : 모델은 이름 "EnemyShip01_..." 으로 와서 붙음

	ClassRegistry->Register<KMSound>("KMSound");		//소리 : 배경음 (페이즈별)
	ClassRegistry->Register<KMGameMode>("KMGameMode");	//레벨 JSON "gamemode"

	//Custom EffectSystem : 연기 · 총구 섬광 (FPEffectSystemManager::GetOrCreate<CannonFireEffectSystem>()으로 사용)
	ClassRegistry->RegisterEffectSystem<CannonFireEffectSystem>("CannonFireEffectSystem");
	ClassRegistry->RegisterEffectSystem<ShipWakeEffectSystem>("ShipWakeEffectSystem");	//배 물거품 (ShipWakeFX 가 씀)
	ClassRegistry->RegisterEffectSystem<HitIndicator>("HitIndicator");	//적 포탄 착탄 예고 (ShipModel 이 씀)
}
