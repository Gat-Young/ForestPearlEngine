#include "API_KMCannon.h"
#include "ShipModel.h"
#include "../Ship.h"
#include "ForestPearlEngine/Utility/FPGameplayStatics.h"


int API_KMCannon::FireAll(FPWorld* World)
{
	return FireBroadside(World, ESide::All);
}

int API_KMCannon::FireBroadside(FPWorld* World, ESide Side)
{
	//플레이어 배 = Ship 에 붙은 모델 (Frigate 든 다른 배든)
	Ship* Player = static_cast<Ship*>(FPGameplayStatics::GetActorOfClass(World, "Ship"));
	if (Player == nullptr || Player->GetModel() == nullptr) return 0;
	return Player->GetModel()->Fire(Side);
}

int API_KMCannon::FireToward(FPWorld* World, const FPVector3& Target)
{
	Ship* Player = static_cast<Ship*>(FPGameplayStatics::GetActorOfClass(World, "Ship"));
	if (Player == nullptr || Player->GetModel() == nullptr) return 0;
	return Player->GetModel()->FireAt(Target);
}
