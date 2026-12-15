#pragma once
#include "ForestPearlEngine/Define/FPMath.h"
#include <vector>

class ShipModel;

//순차 발사 (혼합 모드에서 Space) : 보는 쪽을 볼 수 있는 포를 뱃머리 쪽부터 하나씩, SEQUENCE_INTERVAL 초 간격
//  간격은 SequenceFire.cpp 맨 위 SEQUENCE_INTERVAL
//  쏘는 동안 Space 를 다시 눌러도 무시 (다 쏘고 나서 새로)
//  매 발 쏠 때 지금 보는 쪽 (Target) 으로 다시 확인 → 카메라를 돌려 못 보게 된 포는 건너뜀
class SequenceFire
{
private:
	std::vector<int> Order;	//쏠 포 번호 (뱃머리 → 선미)
	size_t Next = 0;		//다음에 쏠 Order 칸
	float Wait = 0.0f;		//다음 발까지 남은 시간 (초)

public:
	int Start(ShipModel& Self, const FPVector3& Target);				//쏠 포 정하고 첫 발 : 쏜 수 (0 = 그쪽에 포 없음 · 이미 쏘는 중)
	int Update(ShipModel& Self, const FPVector3& Target, float dTime);	//매 프레임 : 이번 프레임에 쏜 수
	bool IsFiring() const { return Next < Order.size(); }
};
