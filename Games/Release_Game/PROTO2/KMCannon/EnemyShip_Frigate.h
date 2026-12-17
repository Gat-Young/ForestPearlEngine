#pragma once
#include "EnemyShip.h"

//////////////////////////////////////////////////////////////////////////////
//
// 적 프리깃 : EnemyShip 의 이 배 종류 Actor
//
//  - 레벨 JSON "class": "EnemyShip_Frigate" · location · rotation.y = 처음 자리 · 항해 방향
//  - 만드는 ShipModel = ShipModel_Frigate (이름 "<이 배>_frigate")
//  - 아래 값은 초기 테스트 값 : 빠르고 잘 돎
//    AttackRange 는 BeginPlay 에서 실제 포 사거리보다 길면 그만큼으로 줄어듦 (콘솔에 출력)
//
class EnemyShip_Frigate : public EnemyShip
{
public:
	EnemyShip_Frigate()
	{
		MoveAreaRadius = 100.0f;
		SearchAreaRadius = 180.0f;
		LimitAreaRadius = 300.0f;
		PatrolSpeed = 3.5f;
		ChaseSpeed = 8.0f;
		CombatSpeed = 5.5f;
		ReturnSpeed = 5.5f;
		TurnSpeed = 32.0f;
		Acceleration = 2.5f;
		AttackRange = 45.0f;
		PreferredRange = 32.0f;
		MinAttackRange = 16.0f;
		FireInterval = 9.0f;
		ChargeTime = 2.0f;
		MaxHealth = 100.0f;
	}

protected:
	virtual const char* GetShipModelClassName() const override { return "ShipModel_Frigate"; }
};
