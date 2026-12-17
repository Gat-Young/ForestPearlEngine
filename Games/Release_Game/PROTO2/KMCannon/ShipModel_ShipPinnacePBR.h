#pragma once
#include "ShipModel.h"

//////////////////////////////////////////////////////////////////////////////
//
// 핀네이스 (PBR) (id = shipPinnacePBR) : ShipModel 의 이 배 종류 Actor
//
//  - 레벨에는 안 놓음 : 플레이어 Ship (ShipModelSlot) 또는 EnemyShip_ShipPinnacePBR 가 SpawnActor 로 만듦 · 이름 "<주인>_shipPinnacePBR" (예 : EnemyShip01_shipPinnacePBR)
//  - 데이터 (이름 목록 · 포구 · 카메라 · 뱃머리 값) 는 ShipModel_ShipPinnacePBR.cpp
//  - 이 배만의 동작이 생기면 여기서 Fire · FireAt 등을 덮어씀
//
class ShipModel_ShipPinnacePBR : public ShipModel
{
public:
	static const FShipType& Type();							//이 종류의 데이터 (처음 한 번 만듦)
	virtual const FShipType& GetType() const override { return Type(); }
};
