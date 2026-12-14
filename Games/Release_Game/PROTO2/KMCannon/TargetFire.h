#pragma once
#include "ForestPearlEngine/Define/FPMath.h"

class ShipModel;

//타겟 모드 : 타겟 구슬 자리까지 포물선으로 쏨
//  쏘는 포 = 좌우 타겟 → 그쪽 뱃전 전부, 앞 타겟 → 그쪽 뱃전 중 뱃머리 쪽 절반, 뒤 타겟 → -1 (베럴 몫, 아직 없음)
//  Self = 쏘는 배
namespace TargetFire
{
	int Fire(ShipModel& Self, const FPVector3& Target, bool bLight = false);	//쏜 포 수. -1 = 뒤
	int Count(ShipModel& Self, const FPVector3& Target);						//Fire 하면 몇 문 쏘나 (안 쏘고 확인만, UI). -1 = 뒤
	bool GetArc(ShipModel& Self, const FPVector3& From, const FPVector3& Target, FPVector3& OutVel);	//From 에서 Target 까지 포물선 발사 속도 (산포 없이). 쏠 포 없으면 false (UI 포물선)
}
