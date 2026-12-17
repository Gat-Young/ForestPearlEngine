#pragma once
#include "ForestPearlEngine/Define/FPMath.h"
#include <string>
#include <vector>

class FPActor;
class ShipModel;
class Ship;

//////////////////////////////////////////////////////////////////////////////
//
// 플레이어 Ship 의 배 모델 자리 : 등록한 모든 배 종류의 ShipModel 자식(ShipModel_<Id>)을
//  BeginPlay 에서 한 번에 SpawnActor 로 만들어 주인의 RootComponent 에 붙여 두고, 종류를 바꿀 때는
//  메쉬 컴포넌트를 새로 만들지 않고 Active(보임) 만 켜고 끔
//
//  - 처음 종류 = ShipModel::RegisterType 으로 등록한 첫 번째 (GameProjectLoader.cpp)
//  - 숨김 상태(SetShown)는 종류를 바꿔도 유지. 고르지 않은 모델은 항상 숨김 (맞지도 쏘지도 않음)
//  - 종류를 고를 때 그 종류의 카메라 위치표를 Ship 에 넘김
//  - 적 배(EnemyShip_<Id>)는 이걸 쓰지 않음 : 자기 종류의 ShipModel 하나만 만들고 바꾸지 않음
//
class ShipModelSlot
{
	Ship* Player = nullptr;				//플레이어 배 주인
	std::vector<ShipModel*> Models;		//ShipModel::GetShipTypes() 와 같은 순서
	int Current = -1;
	bool bShown = true;

	void Apply();						//Current 만 켜고 나머지는 끔

public:
	//Ship 이 BeginPlay 에서 한 번 부름 : 모든 종류를 만들어 붙임
	//  Location · Yaw = 주인 기준 모델 자리 · 앞 방향(도)
	void Init(FPActor* Owner, Ship* InPlayer, const FPVector3& Location, float Yaw);

	ShipModel* Get() const { return (Current >= 0) ? Models[Current] : nullptr; }
	const std::string& GetShipType() const;
	bool Select(const std::string& Id);	//없는 id = false (그대로)
	void Next(int Dir);					//+1 다음 · -1 이전, 끝을 넘으면 반대 끝으로
	void SetShown(bool bInShown);
};
