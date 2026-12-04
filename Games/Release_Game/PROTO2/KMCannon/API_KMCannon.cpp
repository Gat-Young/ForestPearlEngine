#include "API_KMCannon.h"
#include "Cannon.h"
#include "ShipModel.h"
#include "../Ship.h"
#include "ForestPearlEngine/Utility/FPGameplayStatics.h"

#include <vector>

int API_KMCannon::FireAll(FPWorld* World)
{
	std::vector<FPActor*> Cannons;
	FPGameplayStatics::GetAllActorsOfClass(World, "Cannon", Cannons);
	for (FPActor* Actor : Cannons)
	{
		static_cast<Cannon*>(Actor)->Fire();
	}
	return static_cast<int>(Cannons.size());
}

int API_KMCannon::FireBroadside(FPWorld* World, ESide Side, bool bLight)
{
	//플레이어 배 = Ship 에 붙은 모델 (Frigate 든 다른 배든)
	Ship* Player = static_cast<Ship*>(FPGameplayStatics::GetActorOfClass(World, "Ship"));
	if (Player == nullptr || Player->GetModel() == nullptr) return 0;
	return Player->GetModel()->Fire(Side, bLight);
}

int API_KMCannon::FireToward(FPWorld* World, const FPVector3& Target, bool bLight)
{
	Ship* Player = static_cast<Ship*>(FPGameplayStatics::GetActorOfClass(World, "Ship"));
	if (Player == nullptr || Player->GetModel() == nullptr) return 0;
	return Player->GetModel()->FireAt(Target, bLight);
}
