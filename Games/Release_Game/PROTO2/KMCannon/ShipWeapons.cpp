#include "ShipWeapons.h"

int ShipWeapons::Fire(API_KMCannon::ESide Side)
{
	return API_KMCannon::FireBroadside(World, Side);
}

int ShipWeapons::FireToward(const FPVector3& Target)
{
	return API_KMCannon::FireToward(World, Target);
}
