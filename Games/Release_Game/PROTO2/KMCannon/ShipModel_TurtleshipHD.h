#pragma once
#include "ShipModel.h"

//////////////////////////////////////////////////////////////////////////////
//
// 거북선 HD (TEST_TurtleShip) (id = turtleshipHD) : ShipModel 의 이 배 종류 Actor
//
//  - 레벨에는 안 놓음 : 플레이어 Ship (ShipModelSlot) 또는 EnemyShip_TurtleshipHD 가 SpawnActor 로 만듦 · 이름 "<주인>_turtleshipHD" (예 : EnemyShip01_turtleshipHD)
//  - 데이터 (이름 목록 · 포구 · 카메라 · 뱃머리 값) 는 ShipModel_TurtleshipHD.cpp
//  - 이 배만의 동작이 생기면 여기서 Fire · FireAt 등을 덮어씀
//
class ShipModel_TurtleshipHD : public ShipModel
{
public:
	static const FShipType& Type();							//이 종류의 데이터 (처음 한 번 만듦)
	virtual const FShipType& GetType() const override { return Type(); }
};
