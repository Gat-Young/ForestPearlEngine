#pragma once
#include "EnemyShip.h"

//////////////////////////////////////////////////////////////////////////////
//
// 적 판옥선 : EnemyShip 의 이 배 종류 Actor
//
//  - 레벨 JSON "class": "EnemyShip_Panokseon" · location · rotation.y = 처음 자리 · 항해 방향
//  - 만드는 ShipModel = ShipModel_Panokseon (이름 "<이 배>_panokseon")
//  - 아래 값은 초기 테스트 값 : 중간
//    AttackRange 는 BeginPlay 에서 실제 포 사거리보다 길면 그만큼으로 줄어듦 (콘솔에 출력)
//
class EnemyShip_Panokseon : public EnemyShip
{
public:
	EnemyShip_Panokseon()
	{
		MoveAreaRadius = 100.0f;
		SearchAreaRadius = 150.0f;
		LimitAreaRadius = 300.0f;
		PatrolSpeed = 3.0f;
		ChaseSpeed = 6.5f;
		CombatSpeed = 4.5f;
		ReturnSpeed = 5.0f;
		TurnSpeed = 28.0f;
		Acceleration = 2.0f;
		AttackRange = 42.0f;
		PreferredRange = 30.0f;
		MinAttackRange = 15.0f;
		FireInterval = 10.0f;
		ChargeTime = 2.0f;
		MaxHealth = 130.0f;
	}

protected:
	virtual const char* GetShipModelClassName() const override { return "ShipModel_Panokseon"; }
};
