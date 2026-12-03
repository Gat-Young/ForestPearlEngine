#pragma once
#include "ForestPearlEngine/Object/Actor.h"
#include "ForestPearlEngine/FTransform.h"
#include "EnemyAI.h"
#include <memory>

class FPSceneComponent;
class ShipModel;

//////////////////////////////////////////////////////////////////////////////
//
// 적 배 몸통 (플레이어 Ship 의 짝) : 레벨 JSON 에 놓음 (EnemyShip01 …)
//
//  모델은 이름 "EnemyShip01_..." 으로 레벨에 놓으면 BeginPlay 에서 와서 붙음 (ShipModel::BeginPlay)
//  → 모델이 Frigate 든 다른 배든, 찾을 때는 GetAllActorsOfClass(World, "EnemyShip")
//
//  EnemyShip : 어디 있나 · 보이나 · AI 켜졌나 · 등장 이동   ← 여기 (나중에 GameMode 가 지시)
//  EnemyAI   : 언제 · 누구를 쏠까
//  ShipModel : 실제로 쏘기 (모델마다 다름)
//
class EnemyShip : public FPActor
{
	FPSceneComponent* Root = nullptr;		//모델이 여기에 붙음
	ShipModel* Model = nullptr;
	std::unique_ptr<EnemyAI> AI;
	bool bAIActive = true;					// ponytail: 게임 상태(GameMode) 가 생기기 전까지 처음부터 켬 → 생기면 false 로 두고 전투 때만 켜기

	FTransform Home;						//레벨 자리 = 등장 도착점
	float EntryTime = 0, EntryDuration = 0;	//EntryDuration > 0 = 등장 중

public:
	virtual void Initialize() override;
	virtual void BeginPlay() override;
	virtual void Tick() override;

	void SetModel(ShipModel* M) { Model = M; }
	ShipModel* GetModel() const { return Model; }

	void SetShown(bool bShown);
	void SetAIActive(bool bActive);
	void BeginEntry(float Duration);		//Home 에서 떨어진 곳 → Home 으로 Duration 초 동안
	void EndEntry();						//바로 Home
};
