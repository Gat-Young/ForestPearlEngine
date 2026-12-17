#pragma once
#include "EnemyShip.h"

//////////////////////////////////////////////////////////////////////////////
//
// 적 피나스 : EnemyShip 의 이 배 종류 Actor
//
//  - 레벨 JSON "class": "EnemyShip_ShipPinnacePBR" · location · rotation.y = 처음 자리 · 항해 방향
//  - 만드는 ShipModel = ShipModel_ShipPinnacePBR (이름 "<이 배>_shipPinnacePBR")
//  - 아래 값은 초기 테스트 값 : 가볍고 빠름
//    영역 · 사거리 · 공격 궤도 · 발사 시간은 EnemyShip 공통 값 (선박마다 다르게 정하지 않음)
//
class EnemyShip_ShipPinnacePBR : public EnemyShip
{
public:
	EnemyShip_ShipPinnacePBR()
	{
		PatrolSpeed = 3.5f;
		ChaseSpeed = 8.0f;
		CombatSpeed = 6.0f;
		ReturnSpeed = 6.0f;
		TurnSpeed = 35.0f;
		Acceleration = 3.0f;
		ChargeTime = 2.0f;
	}

protected:
	virtual const char* GetShipModelClassName() const override { return "ShipModel_ShipPinnacePBR"; }
};
