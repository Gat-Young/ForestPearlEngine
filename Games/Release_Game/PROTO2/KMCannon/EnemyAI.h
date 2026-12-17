#pragma once

#include "ChargeFire.h"
#include "ForestPearlEngine/Define/FPMath.h"
#include <memory>
#include <vector>

class EnemyShip;
class EnemyAIState;
class FPActor;

//디버그 : 상태가 바뀔 때마다 콘솔에 한 줄 (Debug 빌드만. Release 에서는 코드가 빠짐)
#ifdef _DEBUG
#define ENEMY_AI_DEBUG 1
#else
#define ENEMY_AI_DEBUG 0
#endif

//OrbitAttack 선회 방향 : 플레이어가 어느 쪽 뱃전에 오게 도나
//  Right = 플레이어가 오른쪽 뱃전 (위에서 보면 시계 방향), Left = 왼쪽 뱃전 (반시계)
//  엔진 좌표 : 앞 = (sin 요, 0, cos 요), 요가 커지면 오른쪽 (+X) 으로 돎. 접선 = Cross(Up, 중심에서 배로 가는 방향) 이 Right 쪽
enum class EOrbitDirection
{
	Left,
	Right
};

//공격 주기 단계 (EEnemyState 는 이동, 이것은 공격 타이밍) : Combat 안에서 Chase · OrbitAttack · KeepDistance 로 이동 상태가 바뀌어도 같은 공격 주기가 이어짐
enum class EEnemyAttackPhase
{
	None,			//활성 공격 주기 없음 (Combat 이 아님)
	AcquireOrbit,	//뽑은 궤도 반경으로 접근 · 정렬 중 (타이머 안 흐름)
	Waiting,		//궤도에 들어온 뒤 발사 시점을 기다리는 중
	Charging,		//발포 예고 중 (쏠 포 · 착탄 자리 고정)
	Firing			//순차 발사 중 (무작위 순서로 한 발씩. 다 쏘면 새 공격 주기)
};

//State Tree 의 잎 상태 (상위 묶음 : Inactive / Active { Patrol · Combat { Chase · OrbitAttack · KeepDistance } · Return })
enum class EEnemyState
{
	Inactive,
	Patrol,
	Chase,
	OrbitAttack,
	KeepDistance,
	Return,
	COUNT
};

inline bool IsCombatState(EEnemyState S)	//Combat 묶음 : 공통으로 LimitArea 를 검사하고, 사격이 가능한 상태
{
	return S == EEnemyState::Chase || S == EEnemyState::OrbitAttack || S == EEnemyState::KeepDistance;
}

//State 들이 같이 쓰는 값 : 상태 갱신 전에 한 번 채움 (상태마다 Actor 검색 · 거리 계산을 되풀이하지 않게)
//  영역 반지름 · 속도 같은 설정값은 여기에 복사하지 않고 EnemyShip 의 값을 그대로 읽음
//  모든 거리는 XZ 평면 기준 (파도 · 부력으로 생기는 Y 차이는 행동 판단에 안 씀)
struct EnemyAIContext
{
	EnemyShip* Owner = nullptr;
	FPActor* Target = nullptr;			//플레이어 배 (사라졌으면 nullptr)

	FPVector3 SpawnLocation = { 0.0f, 0.0f, 0.0f };
	FPVector3 CurrentLocation = { 0.0f, 0.0f, 0.0f };
	FPVector3 TargetLocation = { 0.0f, 0.0f, 0.0f };

	FPVector3 Destination = { 0.0f, 0.0f, 0.0f };		//지금 가려는 자리 (Patrol 의 무작위 목적지 · Return 의 SpawnLocation)
	FPVector3 DesiredDirection = { 0.0f, 0.0f, 1.0f };	//State 가 정한 가고 싶은 방향 (XZ, 길이 1). EnemyShip::UpdateMovement 가 읽음

	float DistanceFromSpawn = 0.0f;			//나 ↔ SpawnLocation
	float TargetDistanceFromSpawn = 0.0f;	//플레이어 ↔ SpawnLocation
	float DistanceToTarget = 0.0f;			//나 ↔ 플레이어

	float DesiredSpeed = 0.0f;				//State 가 정한 속도 (m/s). EnemyShip::UpdateMovement 가 읽음

	EOrbitDirection OrbitDirection = EOrbitDirection::Left;

	bool bTargetValid = false;
	bool bCanAttack = false;				//UpdateAttack 이 이동 뒤 최신 위치로 다시 계산
};

//////////////////////////////////////////////////////////////////////////////
//
// 적 배의 머리 : 어디로 갈지 (State Tree) 와 언제 쏠지 (공격 처리) 를 정함. EnemyShip 이 하나 가짐
//
//  EnemyShip::Tick 순서 : UpdateContext → UpdateStateTree → (EnemyShip 이동) → (부력 · 피격 흔들림) → UpdateAttack
//
//  EnemyAI           : 값 갱신 · 상태 전환 · 공격 처리  ← 여기
//  EnemyAIState      : 상태 하나의 진입 · 갱신 · 종료 · 전환 조건 (EnemyAIState.h). 이동 방향 · 속도만 정함
//  EnemyShip         : 실제 이동 (회전 · 속도 · 위치)
//  ShipModel · ChargeFire : 실제로 쏘기
//
//  전환 우선순위 : 0 비활성 → Inactive / 1 Combat 에서 LimitArea 위반 · 목표 소멸 → Return / 2 · 3 각 상태의 Evaluate (탐색 · 사거리) / 4 유지
//
class EnemyAI
{
public:
	explicit EnemyAI(EnemyShip* InOwner);
	~EnemyAI();
	EnemyAI(const EnemyAI&) = delete;
	EnemyAI& operator=(const EnemyAI&) = delete;

	void SetActive(bool bInActive);		//KMGameMode 가 켜고 끔. 끄면 Inactive (이동 · 사격 중단, 발포 예고 취소)
	bool IsActive() const { return bActive; }
	void Reset();						//처음 상태로 (비활성 · 공격 데이터 지움). 게임 처음부터 할 때

	void UpdateContext();				//Tick 맨 앞 : 목표 · 위치 · 거리 갱신
	void UpdateStateTree(float DeltaTime);	//상위 → 하위 전환 검사 뒤 지금 상태 Update
	void UpdateAttack(float DeltaTime);	//부력 · 피격 흔들림 뒤 (포구 위치가 최신일 때) 발포 예고 · 발사

	EnemyAIContext& GetContext() { return Context; }
	const EnemyAIContext& GetContext() const { return Context; }
	EnemyShip& GetOwner() const { return *Owner; }
	EEnemyState GetState() const { return Current; }
	static const char* GetStateName(EEnemyState S);

	//State 가 쓰는 판정 (설정값은 EnemyShip 에서 읽음)
	float GetReengageRadius() const;				//재추적 허용 반지름 = LimitArea − 여유 (경계에서 Chase ↔ Return 이 반복되지 않게)
	//공격 궤도 (플레이어 중심 원) : 공격 주기마다 [MinOrbitRadius, MaxOrbitRadius] 에서 한 번 뽑은 반경
	//  진입 구간 (반경 ± 15m) 에 들어와 접선 방향 25° 안으로 정렬하면 궤도에 진입, 유지 구간 (± 30m · 45°) 을 벗어나면 이탈 (오차로 매 프레임 흔들리지 않게 둘을 나눔)
	bool HasAttackCycle() const { return AttackPhase != EEnemyAttackPhase::None; }
	float GetOrbitRadius() const;					//지금 공격 주기의 선택 반경 (공격 주기가 없으면 중간값)
	float GetOrbitEnterLower() const;				//진입 구간 하한 · 상한
	float GetOrbitEnterUpper() const;
	float GetOrbitKeepLower() const;				//유지 구간 하한 · 상한 (Chase · KeepDistance 로 바꾸는 기준)
	float GetOrbitKeepUpper() const;
	float GetOrbitSteeringRadius() const;			//OrbitAttack 이 실제로 따라가는 반경 (선택 반경을 양 끝에서 5m 안쪽으로 : 끝 값이어도 진입 구간에 들어올 수 있게)
	bool IsOrbitAcquired() const;					//궤도 진입 : OrbitAttack · 진입 구간 · 접선 방향 25° 이내 · LimitArea 안
	bool IsOrbitMaintained() const;					//궤도 유지 : OrbitAttack · 유지 구간 · 접선 방향 45° 이내 · LimitArea 안
	float GetArriveRadius(float Speed) const;		//도착으로 치는 거리 : 선회 반지름보다 작으면 목적지 둘레를 맴돌므로 선회 반지름에 맞춤
	bool IsLimitViolated() const;					//Combat 중단 조건 : 목표 소멸 · 내가 LimitArea 도달 · 플레이어가 LimitArea 밖
	bool CanEngage(float AreaRadius) const;			//목표가 있고 나와 목표가 SpawnLocation 기준 AreaRadius 안
	bool IsTargetInSearchArea() const;				//플레이어가 내 위치 기준 SearchArea 안


	void SetMove(const FPVector3& Direction, float Speed);	//Update 에서 호출 : 길이 0 이면 이전 방향 유지

	static float RandomFloat(float Min, float Max);
	static int RandomInt(int Min, int Max);		//Min ~ Max 포함

private:
	static constexpr int STATE_COUNT = (int)EEnemyState::COUNT;

	EnemyShip* Owner = nullptr;
	std::unique_ptr<EnemyAIState> States[STATE_COUNT];	//생성자에서 한 번 만들어 계속 씀 (전환마다 새로 만들지 않음)
	EEnemyState Current = EEnemyState::Inactive;
	bool bActive = false;
	EnemyAIContext Context;

	//공격 주기 (Combat 에 처음 들어갈 때 BeginAttackCycle · 포탄을 쏘면 다시 · Combat 을 나가면 EndAttackCycle)
	EEnemyAttackPhase AttackPhase = EEnemyAttackPhase::None;
	float RandomOrbitRadius = 0.0f;		//이번 공격 주기의 궤도 반경 (m)
	float FireDelay = 0.0f;				//궤도에 진입한 뒤 실제로 쏘기까지 (초) : 0.3초부터 최대 지연 (MaxAttackDelay) 사이에서 궤도 진입 때 한 번 뽑음
	float OrbitElapsedTime = 0.0f;		//궤도에 진입한 뒤 흐른 시간 (초). 궤도에 못 들어간 동안은 안 흐름
	float ChargeBeginTime = 0.0f;		//발포 예고를 시작한 OrbitElapsedTime
	float RetryRemaining = 0.0f;		//쏠 포가 없어 예고를 취소한 뒤 다시 궤도 진입을 확인하기까지 남은 시간 (초)
	ChargeFire::Volley Volley;	//예고 시작에 정한 쏠 포 · 떨어질 자리

	void RefreshSpatial();				//위치 · 거리만 다시 계산 (UpdateContext · UpdateAttack 이 같이 씀)
	void ResolveTarget();				//목표가 살아 있는지 확인하고 없으면 다시 찾음
	void SetState(EEnemyState Next);	//이전 Exit → 새 Enter (같은 상태면 Enter 를 다시 안 부름)
	EEnemyState ResolveTransition() const;
	void CancelAttack();				//발포 예고 · 정해 둔 포 지움 (예고 원은 Charge 를 안 부르면 사라짐)
	void BeginAttackCycle();			//반경 · 선회 방향을 새로 뽑고 궤도 접근부터 다시 (예고는 취소)
	void StartOrbitWaiting();			//궤도에 진입한 순간 발사 시점을 뽑고 타이머 시작
	void ResetOrbitWaiting(float RetryDelay);	//같은 반경 · 방향을 유지한 채 예고 · 타이머를 지우고 궤도 진입부터 다시
	void EndAttackCycle();				//Combat 을 나갈 때 : 예고 · 단계 · 반경 · 타이머 모두 지움
	float GetOrbitMaxRadius() const;	//선택할 수 있는 반경의 상한 = min(MaxOrbitRadius, AttackRange)
	bool IsOrbitHeading(float MinDot) const;	//선체 앞이 접선 방향과 이루는 각이 허용 안인지 (MinDot = cos 허용각)
};
