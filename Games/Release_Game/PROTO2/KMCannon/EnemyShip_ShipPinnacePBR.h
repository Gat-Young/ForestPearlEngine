#pragma once
#include "EnemyShip.h"

//////////////////////////////////////////////////////////////////////////////
//
// 적 피나스 : EnemyShip 의 이 배 종류 Actor
//
//  - 레벨 JSON "class": "EnemyShip_ShipPinnacePBR" · location · rotation.y = 처음 자리 · 항해 방향
//  - 만드는 ShipModel = ShipModel_ShipPinnacePBR (이름 "<이 배>_shipPinnacePBR")
//  - 아래 값은 초기 테스트 값 : 가볍고 빠름
//    AttackRange 는 BeginPlay 에서 실제 포 사거리보다 길면 그만큼으로 줄어듦 (콘솔에 출력)
//
class EnemyShip_ShipPinnacePBR : public EnemyShip
{
public:
	EnemyShip_ShipPinnacePBR()
	{
		MoveAreaRadius = 100.0f;
		SearchAreaRadius = 170.0f;
		LimitAreaRadius = 300.0f;
		PatrolSpeed = 3.5f;
		ChaseSpeed = 8.0f;
		CombatSpeed = 6.0f;
		ReturnSpeed = 6.0f;
		TurnSpeed = 35.0f;
		Acceleration = 3.0f;
		AttackRange = 45.0f;
		PreferredRange = 32.0f;
		MinAttackRange = 16.0f;
		FireInterval = 9.0f;
		ChargeTime = 2.0f;
		MaxHealth = 120.0f;
	}

protected:
	virtual const char* GetShipModelClassName() const override { return "ShipModel_ShipPinnacePBR"; }
};
