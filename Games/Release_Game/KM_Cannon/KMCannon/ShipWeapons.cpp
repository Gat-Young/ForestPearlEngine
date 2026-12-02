#include "ShipWeapons.h"

void ShipWeapons::Fire(API_KMCannon::ESide Side, bool bLight)
{
	API_KMCannon::FireBroadside(World, Side, bLight);
}
