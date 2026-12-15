#pragma once

#include "ChargeFire.h"
#include <vector>

class EnemyShip;
class FPActor;

//////////////////////////////////////////////////////////////////////////////
//
// 적 배의 머리 : 언제 · 누구를 · 무엇을 할지 정함 (엔진 컨트롤러 아님, EnemyShip 이 하나 가짐)
//
//  EnemyAI  : 무엇을 할까   ← 여기 (지금은 일정 간격 사격, 나중에 이동 · 사거리 · 상태)
//  EnemyShip : 몸통 (이 AI 를 가짐, 켜고 끄기 · 등장 이동)
//  ShipModel : 실제로 하기   (FireAt = 목표 쪽을 볼 수 있는 포만 발사, 모델이 Frigate 든 뭐든)
//
class EnemyAI
{
public:
	explicit EnemyAI(EnemyShip* InOwner);
	void Tick(float dTime);
	void Restart();				//첫 발 타이머 다시 (AI 가 켜질 때 : 배끼리 엇갈리게)

private:
	EnemyShip* Owner = nullptr;		//이 AI 가 움직이는 배
	float FireTimer = 0;			//다음 사격까지 남은 시간 (초)
	float ChargeTime = -1;			//발포 예고 지난 시간 (초) : < 0 = 예고 중 아님
	std::vector<ChargeFire::Shot> Shots;	//예고 시작에 정한 쏠 포 · 떨어질 자리 (예고 동안 그대로)

	FPActor* Target = nullptr;	// 플레이어 = Ship (모델이 뭐든 상관없음)
	FPActor* FindTarget() const;
};
