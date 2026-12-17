#pragma once
#include "ForestPearlEngine/Object/Actor.h"
#include "ForestPearlEngine/FTransform.h"
#include "ShipBuoyancy.h"
#include "EnemyAI.h"
#include "EnemyMove.h"
#include <memory>
#include <vector>

class FPSceneComponent;
class ShipModel;

//////////////////////////////////////////////////////////////////////////////
//
// 적 배 몸통 (플레이어 Ship 의 짝) : 레벨 JSON 에 놓음 (EnemyShip01 …)
//
//  모델은 이름 "EnemyShip01_..." 으로 레벨에 놓으면 BeginPlay 에서 와서 붙음 (ShipModel::BeginPlay)
//  → 모델이 Frigate 든 다른 배든, 찾을 때는 GetAllActorsOfClass(World, "EnemyShip")
//
//  EnemyShip : 보이나 · AI 켜졌나 · 레벨 자리 · 지금 이동 방식   ← 여기 (KMGameMode 가 지시)
//  EnemyMove : 어떻게 움직이나 (EnemyFormationMove = 진형 고정 · EnemySteerMove = 조향). 오른Shift + / 로 교체
//  EnemyAI   : 언제 · 누구를 쏠까
//  ShipModel : 실제로 쏘기 (모델마다 다름)
//
class EnemyShip : public FPActor
{
	FPSceneComponent* Root = nullptr;		//모델이 여기에 붙음
	ShipModel* Model = nullptr;
	ShipBuoyancy Buoyancy{ this };
	std::unique_ptr<EnemyAI> AI;
	bool bAIActive = false;					//KMGameMode 가 전투 때만 켬
	bool bShown = false;
	bool bMoveStopped = false;				//KMGameMode 가 결과 화면에서 켬

	FPActor* Leader = nullptr;				//따라가는 플레이어 배 (Ship)
	FPVector3 Slot = { 0, 0, 0 };			//레벨에 놓인 자리 − 레벨의 플레이어 배 자리 (플레이어 배 기준 : +z = 뱃머리 앞)
	std::vector<EnemyShip*> Others;			//다른 적 (충돌 피하기)

	std::unique_ptr<EnemyMove> Moves[(int)EEnemyMove::COUNT];
	EEnemyMove MoveMode = EEnemyMove::Formation;	//처음 이동 방식

	float Clock = 0;						//누적 시간 (맞은 시각 기록용)
	float LastHitClock = -100;				//직전 포탄 맞은 시각 (같은 사격 묶기)
	std::vector<float> HitTimes;			//최근 맞은 시각

	void InitSlot();

public:
	EnemyShip();
	~EnemyShip();
	virtual void Initialize() override;
	virtual void BeginPlay() override;
	virtual void Tick() override;

	void SetModel(ShipModel* M);			//붙기 직전에 부름 : 이 몸통을 모델의 레벨 자리로 옮김 (모델은 몸통 가운데에 붙게)
	ShipModel* GetModel() const { return Model; }

	void SetShown(bool bShown);
	bool IsShown() const { return bShown; }
	void SetAIActive(bool bActive);
	void SetMoveStopped(bool bStop) { bMoveStopped = bStop; }	//true = 이동 멈춤 (결과 화면)
	void BeginEntry(float Duration);		//P+4 : 멀리서 나타나 자리로 (방식마다 다름)
	void OnHit();							//포탄에 맞음 (CannonBall) : 짧은 시간에 여러 발 → 이동 방식에 Scare
	void EndEntry(bool bSnap);				//등장 끝. bSnap = 바로 자리로 (안 보일 때)

	//이동 방식
	void SetMoveMode(EEnemyMove M);
	EEnemyMove GetMoveMode() const { return MoveMode; }
	EnemyMove& GetMove() { return *Moves[(int)MoveMode]; }

	//이동 방식이 쓰는 것
	FPActor* GetLeader() const { return Leader; }
	float LeaderYaw() const;
	const FPVector3& GetSlot() const { return Slot; }
	const std::vector<EnemyShip*>& GetOthers() const { return Others; }
	void SetSailingLocation(const FPVector3& Position);	//x · z 만 (높이는 부력)
};
