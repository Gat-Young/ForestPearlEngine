#pragma once
#include "ForestPearlEngine/Define/FPMath.h"
#include <vector>

class ShipModel;
class HitIndicator;

//발포 예고 사격 (적) : 예고 시작에 착탄 자리를 정해 두고 (LockTowardTarget), 예고 동안 그 자리에 원 + 포 자리 빨간 빛 (Charge), 끝나면 그 자리로 포물선 (Fire)
//  예고 동안 배가 움직여도 원은 그 자리에 고정, 포탄도 그 자리에 떨어짐 → 피할 수 있는 원
//  Self = 쏘는 배, 흐름은 EnemyAI 가 정함
//  배가 움직이며 쏘므로 발사 직전에 포마다 다시 확인함 (Validate) : 못 닿는 포는 45° 로 얼버무려 쏘지 않고 뺌
namespace ChargeFire
{
	struct Shot { int Muzzle; FPVector3 Spot; HitIndicator* Marks; unsigned Id; };	//쏠 포 (지금 종류 포구 번호) · 떨어질 자리 (수면, 월드)

	int LockTowardTarget(ShipModel& Self, const FPVector3& Target, std::vector<Shot>& Out);	//지금 Target 위치 (수면) 로 쏠 수 있는 포마다 그 자리를 착탄 자리로 정함. 반환 = 포 수
	void Charge(ShipModel& Self, const std::vector<Shot>& Shots, float k);			//예고 중 매 프레임 (k = 0 → 1)
	int Validate(ShipModel& Self, std::vector<Shot>& Shots);	//지금 자리에서 못 쏘는 포를 뺌 (포구가 없음 · 정해 둔 자리 쪽을 못 봄 · 정해 둔 자리까지 못 닿음). 반환 = 남은 포 수
	void Cancel(std::vector<Shot>& Shots);
	int Fire(ShipModel& Self, std::vector<Shot>& Shots);	//정해 둔 자리로 포물선 발사 (Validate 를 통과하는 포만). 반환 = 쏜 포 수
}
