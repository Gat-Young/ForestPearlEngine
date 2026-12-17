#pragma once
#include "EnemyShip.h"

//////////////////////////////////////////////////////////////////////////////
//
// 적 거북선 HD : EnemyShip 의 이 배 종류 Actor
//
//  - 레벨 JSON "class": "EnemyShip_TurtleshipHD" · location · rotation.y = 처음 자리 · 항해 방향
//  - 만드는 ShipModel = ShipModel_TurtleshipHD (이름 "<이 배>_turtleshipHD")
//  - 아래 값은 초기 테스트 값 : 느리고 둔함
//    AttackRange 는 BeginPlay 에서 실제 포 사거리보다 길면 그만큼으로 줄어듦 (콘솔에 출력)
//
class EnemyShip_TurtleshipHD : public EnemyShip
{
public:
	EnemyShip_TurtleshipHD()
	{
		MoveAreaRadius = 80.0f;
		SearchAreaRadius = 120.0f;
		LimitAreaRadius = 250.0f;
		PatrolSpeed = 2.0f;
		ChaseSpeed = 5.0f;
		CombatSpeed = 3.5f;
		ReturnSpeed = 4.0f;
		TurnSpeed = 25.0f;
		Acceleration = 1.5f;
		AttackRange = 40.0f;
		PreferredRange = 28.0f;
		MinAttackRange = 14.0f;
		FireInterval = 12.0f;
		ChargeTime = 2.0f;
		MaxHealth = 150.0f;
	}

protected:
	virtual const char* GetShipModelClassName() const override { return "ShipModel_TurtleshipHD"; }
};
