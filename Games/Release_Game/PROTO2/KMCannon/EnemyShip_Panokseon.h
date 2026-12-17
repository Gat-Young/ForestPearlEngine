#pragma once
#include "EnemyShip.h"

//////////////////////////////////////////////////////////////////////////////
//
// 적 판옥선 : EnemyShip 의 이 배 종류 Actor
//
//  - 레벨 JSON "class": "EnemyShip_Panokseon" · location · rotation.y = 처음 자리 · 항해 방향
//  - 만드는 ShipModel = ShipModel_Panokseon (이름 "<이 배>_panokseon")
//  - 아래 값은 초기 테스트 값 : 중간
//    영역 · 사거리 · 공격 궤도 · 발사 시간은 EnemyShip 공통 값 (선박마다 다르게 정하지 않음)
//
class EnemyShip_Panokseon : public EnemyShip
{
public:
	EnemyShip_Panokseon()
	{
		PatrolSpeed = 3.0f;
		ChaseSpeed = 6.5f;
		CombatSpeed = 4.5f;
		ReturnSpeed = 5.0f;
		TurnSpeed = 28.0f;
		Acceleration = 2.0f;
		ChargeTime = 2.0f;
	}

protected:
	virtual const char* GetShipModelClassName() const override { return "ShipModel_Panokseon"; }
};
