#include "ShipBurn.h"
#include "CannonFireFX.h"
#include <algorithm>

namespace
{
	//보면서 조절할 값
	const float BURN_TIME = 8.0f;		//불이 붙어 있는 시간 (초). 마지막 BURN_FADE 초 동안 점점 줄어듦
	const float BURN_FADE = 3.0f;
	const int   BURN_MAX = 4;			//배 한 척에 붙는 불 수 (넘치면 제일 오래된 불을 새 자리로)
}

void ShipBurn::Add(const FPVector3& Local)
{
	Spot s{ Local, BURN_TIME };
	if ((int)Spots.size() < BURN_MAX) Spots.push_back(s);
	else *std::min_element(Spots.begin(), Spots.end(), [](const Spot& a, const Spot& b) { return a.T < b.T; }) = s;
}

void ShipBurn::Tick(float DeltaTime, const FTransform& Ship, CannonFireFX* FireFX)
{
	for (size_t i = 0; i < Spots.size();)
	{
		Spot& s = Spots[i];
		s.T -= DeltaTime;
		if (s.T <= 0.0f) { Spots.erase(Spots.begin() + i); continue; }
		if (FireFX != nullptr)
			FireFX->Burn(Ship.Location + Rotate(Ship.QuaternionRotation, s.Local), DeltaTime, (std::min)(1.0f, s.T / BURN_FADE));
		i++;
	}
}
