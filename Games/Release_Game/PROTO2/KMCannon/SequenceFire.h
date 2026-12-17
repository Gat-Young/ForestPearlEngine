#pragma once
#include "ForestPearlEngine/Define/FPMath.h"
#include "PlayerAttackDirection.h"
#include <vector>

class ShipModel;

//순차 발사 (혼합 모드에서 Space) : 보는 쪽을 볼 수 있는 포를 뱃머리 쪽부터 하나씩, SEQUENCE_INTERVAL 초 간격
//  간격은 SequenceFire.cpp 맨 위 SEQUENCE_INTERVAL
//  쏘는 동안 Space 를 다시 눌러도 무시 (다 쏘고 나서 새로)
//  발사 입력 순간 고른 방향의 포구를 순서대로 쏜다
class SequenceFire
{
private:
	std::vector<int> Order;	//쏠 포 번호 (뱃머리 → 선미)
	size_t Next = 0;		//다음에 쏠 Order 칸
	float Wait = 0.0f;		//다음 발까지 남은 시간 (초)
	const ShipModel* ActiveModel = nullptr;

public:
	int Start(ShipModel& Self, EPlayerAttackDirection Direction);
	int Update(ShipModel& Self, float DeltaTime);
	bool IsFiring() const { return Next < Order.size(); }
	void Cancel() { Next = Order.size(); }
};
