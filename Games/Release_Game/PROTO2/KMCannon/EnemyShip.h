#pragma once
#include "ForestPearlEngine/Object/Actor.h"
#include "ForestPearlEngine/FTransform.h"
#include "ShipBuoyancy.h"
#include "EnemyAI.h"
#include "ShipModelSlot.h"
#include <memory>

class FPSceneComponent;
class ShipModel;

//////////////////////////////////////////////////////////////////////////////
//
// 적 배 몸통 (플레이어 Ship 의 짝) : 레벨 JSON 에 놓음 (EnemyShip01 …)
//
//  모델(ShipModel_<배 종류 Id>)은 모든 종류를 BeginPlay 에서 미리 만들어 Root 에 붙임. 종류를 바꿀 때는 Active 만 켜고 끔 (ShipModelSlot)
//  레벨 JSON : location = 제자리 (플레이어 기준 상대 위치) · rotation.y = 모델 앞 방향 (읽은 뒤 몸통 회전은 0 으로)
//  → 모델이 Frigate 든 다른 배든, 찾을 때는 GetAllActorsOfClass(World, "EnemyShip")
//
//  EnemyShip : 어디 있나 · 보이나 · AI 켜졌나 · 등장 이동   ← 여기 (KMGameMode 가 지시)
//    자리 = 플레이어 배 위치 + 레벨에서의 상대 위치 (매 프레임 따라감 → 항해 · 전투 중에도 진형 유지)
//  EnemyAI   : 언제 · 누구를 쏠까
//  ShipModel : 실제로 쏘기 (모델마다 다름)
//
class EnemyShip : public FPActor
{
	FPSceneComponent* Root = nullptr;		//모델이 여기에 붙음
	ShipModelSlot ModelSlot;				//모든 배 종류의 ShipModel 을 미리 만들어 Root 에 붙여 두고 하나만 보이게 함
	ShipModel* Model = nullptr;				//지금 종류의 모델 (종류를 바꿀 때마다 갱신)
	ShipBuoyancy Buoyancy{this};
	std::unique_ptr<EnemyAI> AI;
	bool bAIActive = false;					//KMGameMode 가 전투 때만 켬

	FPActor* Leader = nullptr;				//따라가는 플레이어 배 (Ship)
	FPVector3 Relative = { 0, 0, 0 };		//레벨에 놓인 자리 − 레벨의 플레이어 배 자리
	// ponytail: 위치만 따라감 (배가 방향을 틀면 진형은 안 돎). 회전 생기면 Leader 회전으로 Relative 를 돌리기
	float EntryTime = 0, EntryDuration = 0;	//EntryDuration > 0 = 등장 중

public:
	virtual void Initialize() override;
	virtual void BeginPlay() override;
	virtual void Tick() override;

	ShipModel* GetModel() const { return Model; }
	bool SetShipType(const std::string& Id) { bool bFound = ModelSlot.Select(Id); Model = ModelSlot.Get(); return bFound; }
	void NextShipType(int Dir) { ModelSlot.Next(Dir); Model = ModelSlot.Get(); }

	void SetShown(bool bShown);
	void SetAIActive(bool bActive);
	void BeginEntry(float Duration);		//제자리에서 ENTRY_FROM 만큼 떨어진 곳 → 제자리로 Duration 초 동안
	void EndEntry();						//바로 제자리

private:
	void SetSailingLocation(const FPVector3& Position);
	FPVector3 Spot() const;					//제자리 = 플레이어 위치 + Relative
};
