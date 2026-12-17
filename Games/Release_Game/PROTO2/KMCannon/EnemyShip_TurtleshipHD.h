#pragma once
#include "EnemyShip.h"

//////////////////////////////////////////////////////////////////////////////
//
// 적 거북선 HD : EnemyShip 의 이 배 종류 Actor
//
//  - 레벨 JSON "class": "EnemyShip_TurtleshipHD" · location · rotation.y = 처음 자리 · 항해 방향
//  - 만드는 ShipModel = ShipModel_TurtleshipHD (이름 "<이 배>_turtleshipHD")
//  - 아래 값은 초기 테스트 값 : 느리고 둔함
//    영역 · 사거리 · 공격 궤도 · 발사 시간은 EnemyShip 공통 값 (선박마다 다르게 정하지 않음)
//
class EnemyShip_TurtleshipHD : public EnemyShip
{
public:
	EnemyShip_TurtleshipHD()
	{
		PatrolSpeed = 2.0f;
		ChaseSpeed = 5.0f;
		CombatSpeed = 3.5f;
		ReturnSpeed = 4.0f;
		TurnSpeed = 25.0f;
		Acceleration = 1.5f;
		ChargeTime = 1.0f;
	}

protected:
	virtual const char* GetShipModelClassName() const override { return "ShipModel_TurtleshipHD"; }
};
