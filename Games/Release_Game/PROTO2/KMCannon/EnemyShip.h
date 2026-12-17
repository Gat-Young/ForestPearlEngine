#pragma once
#include "ForestPearlEngine/Object/Actor.h"
#include "ForestPearlEngine/FTransform.h"
#include "ShipBuoyancy.h"
#include "EnemyAI.h"
#include "ShipHealth.h"
#include <memory>
#include <string>
#include <vector>

class FPSceneComponent;
class ShipModel;
class FPWorld;
class EnemyDebugRing;

//////////////////////////////////////////////////////////////////////////////
//
// 적 배 몸통 (공통 부모) : 직접 만들지 않고 배 종류마다 자식 Actor (EnemyShip_Frigate …) 를 레벨 JSON 에 놓음
//
//  - 자식은 ShipModel 종류 (GetShipModelClassName) 와 설정값 (생성자에서 아래 protected 값을 정함) 만 줌
//  - ShipModel 하나를 BeginPlay 에서 만들어 Root 에 붙임. 만든 뒤 바꾸지 않음 (모델 교체 · Player 기준 상대 위치 없음)
//  - 레벨 JSON 의 location · rotation.y = SpawnLocation · SpawnRotation (처음 자리 · 항해 방향). 이후 독립 항해
//    요 0 = +Z 로 항해 (Ship 과 같은 규약 : 앞 = (sin 요, 0, cos 요)). 모델의 앞 방향 보정 (180°) 은 모델 쪽에서 따로 처리
//
//  영역 (XZ 평면 원)
//    MoveArea   : 중심 SpawnLocation, 평소 무작위 항해
//    SearchArea : 중심 내 현재 위치, 플레이어 탐색
//    LimitArea  : 중심 SpawnLocation, 추적 · 전투 허용 한계
//
//  EnemyShip : 이동 (회전 · 속도 · 위치) · 부력 · 모델 관리   ← 여기 (KMGameMode 가 보임 · AI 켜기를 지시)
//  EnemyAI   : 어디로 · 언제 쏠까 (State Tree + 공격)
//  ShipModel : 실제로 쏘기 (모델마다 다름)
//
class EnemyShip : public FPActor
{
protected:
	FPSceneComponent* Root = nullptr;		//모델이 여기에 붙음
	ShipModel* Model = nullptr;				//이 배의 모델 (BeginPlay 에서 만든 뒤 그대로)
	ShipBuoyancy Buoyancy{this};
	std::unique_ptr<EnemyAI> AI;
	bool bShown = true;						//KMGameMode 가 정함 (모델이 만들어지기 전에 불려도 기억)

	FPVector3 SpawnLocation = { 0.0f, 0.0f, 0.0f };		//BeginPlay 때 레벨에 놓인 자리 (플레이어 · 내 이동에 따라 안 바뀜)
	FPVector3 SpawnRotation = { 0.0f, 0.0f, 0.0f };

	//영역 (m)
	float MoveAreaRadius = 100.0f;
	float SearchAreaRadius = 150.0f;
	float LimitAreaRadius = 300.0f;
	float ReengageMargin = 30.0f;			//LimitArea 가장자리에서 Chase ↔ Return 이 반복되지 않게 : 다시 쫓으려면 (LimitArea − 이 값) 안으로

	//속도 (m/s) · 회전 (도/초) · 가속 (m/s²)
	float PatrolSpeed = 3.0f;
	float ChaseSpeed = 7.0f;
	float CombatSpeed = 5.0f;				//OrbitAttack · KeepDistance
	float ReturnSpeed = 5.0f;
	float TurnSpeed = 30.0f;
	float Acceleration = 2.0f;

	//사거리 (m) : AttackRange 는 실제 포가 닿는 거리를 넘을 수 없음 (BeginPlay 에서 모델 포구로 재서 줄임)
	float AttackRange = 80.0f;				//이보다 멀면 쏘지 않음 · OrbitAttack → Chase
	float PreferredRange = 60.0f;			//OrbitAttack 이 유지하려는 선회 거리
	float MinAttackRange = 40.0f;			//이보다 가까우면 OrbitAttack → KeepDistance

	//사격 (초)
	float FireInterval = 10.0f;				//발포 예고 시작 사이 간격
	float ChargeTime = 2.0f;				//발포 예고 : 쏠 포 자리가 이만큼 서서히 빨개진 뒤 발사

	float CurrentSpeed = 0.0f;				//지금 속도 (m/s)

	//침몰 : 체력 0 이면 AI 를 끄고 몸체 여러 자리에서 연기를 뿜으며 천천히 수면 아래로 가라앉은 뒤 삭제 (처음부터 하기에서 KMGameMode 가 다시 만듦)
	bool bSinking = false;
	float SinkTime = 0.0f;					//가라앉기 시작한 뒤 (초)
	float SinkDepth = 0.0f;					//다 가라앉았을 때 내려간 깊이 (m) : 갑판 맨 위가 수면 밑으로
	std::vector<FPVector3> SmokeSpots;		//연기 뿜는 자리 (모델 기준, 시작할 때 몸체 안에서 무작위로 정함)

	//체력 : 자식이 MaxHealth 를 정하고 BeginPlay 에서 가득 채움
	float MaxHealth = 100.0f;
	ShipHealth Health;

#if ENEMY_AI_DEBUG
	//디버그 표시 (Debug 빌드만) : 영역 · 사거리 원 + 목적지 · 목표 표시
	enum EDebugRing { RingMove, RingSearch, RingLimit, RingAttack, RingPreferred, RingDestination, RingTarget, RING_COUNT };
	EnemyDebugRing* DebugRings[RING_COUNT] = {};
	static bool bDebugDraw;
	void CreateDebugRings();
	void UpdateDebugRings();
#endif

protected:
	virtual const char* GetShipModelClassName() const = 0;	//이 배가 만들 ShipModel 의 클래스 이름 (ShipModel_<Id>)

	void CreateModel();
	void ValidateSettings();		//설정값 검사 · 모델 포구로 AttackRange 확인 (BeginPlay, 모델을 만든 뒤)
	void UpdateMovement(float DeltaTime);
	void BeginSinking();
	bool UpdateSinking(float DeltaTime);	//연기 · 가라앉기. 삭제를 요청했으면 true (그 뒤로 이 Actor 를 건드리지 않음)

public:
	virtual void Initialize() override;
	virtual void BeginPlay() override;
	virtual void Tick() override;

	//레벨에 놓인 모든 EnemyShip 자식 (GetAllActorsOfClass 는 클래스 이름이 정확히 같은 것만 찾아서 dynamic_cast 로 모음)
	static void GetAll(FPWorld* World, std::vector<EnemyShip*>& Out);

#if ENEMY_AI_DEBUG
	//영역 · 사거리 원 표시 켬/끔 (파랑 MoveArea · 초록 SearchArea · 빨강 LimitArea · 주황 AttackRange · 노랑 PreferredRange(플레이어 중심) · 하늘 목적지 · 보라 목표)
	static void SetDebugDraw(bool bOn) { bDebugDraw = bOn; }
	static bool IsDebugDraw() { return bDebugDraw; }
#endif

	ShipModel* GetModel() const { return Model; }

	void TakeDamage(float Damage) { Health.TakeDamage(Damage); }
	void RestoreHealth() { Health.Reset(); }	//처음 자리로 돌아오면 체력 회복 (ReturnState)
	const ShipHealth& GetHealth() const { return Health; }	//체력 바 · 승패 판정이 읽음

	void SetAIActive(bool bActive);
	void SetShown(bool bInShown);
	void ResetToSpawn();			//게임 처음부터 : 처음 자리 · 방향 · 속도 · AI · 맞은 불 · 흔들림

	//설정값 (EnemyAI · State 가 읽음)
	const FPVector3& GetSpawnLocation() const { return SpawnLocation; }
	const FPVector3& GetSpawnRotation() const { return SpawnRotation; }
	void SetSpawnPoint(const FPVector3& Location, const FPVector3& Rotation);	//처음 자리를 정하고 거기로 (KMGameMode 가 삭제된 적을 다시 만들 때)
	std::string GetEnemyClassName() const;	//이 Actor 의 클래스 이름 "EnemyShip_<Id>" (모델 클래스 "ShipModel_<Id>" 와 같은 규칙)
	bool IsSinking() const { return bSinking; }
	float GetMoveAreaRadius() const { return MoveAreaRadius; }
	float GetSearchAreaRadius() const { return SearchAreaRadius; }
	float GetLimitAreaRadius() const { return LimitAreaRadius; }
	float GetReengageMargin() const { return ReengageMargin; }
	float GetPatrolSpeed() const { return PatrolSpeed; }
	float GetChaseSpeed() const { return ChaseSpeed; }
	float GetCombatSpeed() const { return CombatSpeed; }
	float GetReturnSpeed() const { return ReturnSpeed; }
	float GetTurnSpeed() const { return TurnSpeed; }
	float GetAttackRange() const { return AttackRange; }
	float GetPreferredRange() const { return PreferredRange; }
	float GetMinAttackRange() const { return MinAttackRange; }
	float GetFireInterval() const { return FireInterval; }
	float GetChargeTime() const { return ChargeTime; }

	const EnemyAI& GetAI() const { return *AI; }
};
