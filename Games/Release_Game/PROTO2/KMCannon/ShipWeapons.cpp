#include "ShipWeapons.h"

int ShipWeapons::Fire(API_KMCannon::ESide Side, bool bLight)
{
	return API_KMCannon::FireBroadside(World, Side, bLight);
}

int ShipWeapons::FireToward(const FPVector3& Target, bool bLight)
{
	return API_KMCannon::FireToward(World, Target, bLight);
}
