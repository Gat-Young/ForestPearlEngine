#pragma once
#include "ForestPearlEngine/Define/FPMath.h"
#include "PlayerAttackDirection.h"
#include "TargetFire.h"
#include <vector>

class ShipModel;

//순차 발사 (혼합 모드에서 Space · 조준 발사) : 쏠 수 있는 포를 무작위 순서로 하나씩, SEQUENCE_INTERVAL 초 간격
//  간격은 TargetFire.h 의 SequenceInterval (SequenceFire.cpp 맨 위 SEQUENCE_INTERVAL)
//  쏘는 동안 Space 를 다시 눌러도 무시 (다 쏘고 나서 새로)
//  발사 입력 순간 고른 방향의 포구를 순서대로 쏜다
class SequenceFire
{
private:
	std::vector<TargetFire::PlannedShot> Order;	//쏠 포 번호 (무작위 순서)
	size_t Next = 0;		//다음에 쏠 Order 칸
	float Wait = 0.0f;		//다음 발까지 남은 시간 (초)
	ShipModel* ActiveModel = nullptr;
	bool bTargeted = false;
	int Begin(ShipModel& Self);

public:
	int Start(ShipModel& Self, EPlayerAttackDirection Direction);
	int StartTargeted(ShipModel& Self, const FPVector3& Target);
	int Update(ShipModel& Self, float DeltaTime);
	bool IsFiring() const { return Next < Order.size(); }
	void Cancel();
};
