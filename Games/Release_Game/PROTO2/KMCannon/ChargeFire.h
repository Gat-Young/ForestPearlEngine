#pragma once
#include "ForestPearlEngine/Define/FPMath.h"
#include <vector>

class ShipModel;

//발포 예고 사격 (적) : 예고 시작에 착탄 자리를 정해 두고 (Lock), 예고 동안 그 자리에 원 + 포 자리 빨간 빛 (Charge), 끝나면 그 자리로 포물선 (Fire)
//  예고 동안 배가 움직여도 원은 그 자리에 고정, 포탄도 그 자리에 떨어짐 → 피할 수 있는 원
//  Self = 쏘는 배, 흐름은 EnemyAI 가 정함
namespace ChargeFire
{
	struct Shot { int Muzzle; FPVector3 Spot; };	//쏠 포 (지금 종류 포구 번호) · 떨어질 자리 (수면, 월드)

	int Lock(ShipModel& Self, const FPVector3& Target, std::vector<Shot>& Out);		//Target 쪽을 보는 포마다 지금 포신 방향으로 떨어질 자리. 반환 = 포 수
	void Charge(ShipModel& Self, const std::vector<Shot>& Shots, float k);			//예고 중 매 프레임 (k = 0 → 1)
	int Fire(ShipModel& Self, const std::vector<Shot>& Shots, bool bLight = false);	//정해 둔 자리로 포물선 발사. 반환 = 쏜 포 수
}
