#pragma once

#include "EnemyAI.h"
#include <cmath>

//////////////////////////////////////////////////////////////////////////////
//
// 적 배 State Tree 의 상태 : EnemyAI 가 시작할 때 하나씩 만들어 계속 재사용 (전환마다 new 하지 않음)
//
//  Enter    : 들어갈 때 한 번 (같은 상태가 이어지는 동안은 다시 안 부름)
//  Update   : 매 Tick. 하는 일은 가고 싶은 방향 · 속도를 EnemyAI::SetMove 로 정하는 것 하나 (실제 이동은 EnemyShip)
//  Exit     : 나갈 때 한 번 (Enter 보다 먼저 부름)
//  Evaluate : 이 상태에서 어디로 갈지 (우선순위 2 · 3 : 탐색 · 사거리 조건). Combat 공통 LimitArea 검사 (우선순위 1) 는 EnemyAI 가 먼저 함
//
class EnemyAIState
{
public:
	virtual ~EnemyAIState() = default;

	virtual EEnemyState GetId() const = 0;
	virtual void Enter(EnemyAI& AI) {}
	virtual void Update(EnemyAI& AI, float DeltaTime) {}
	virtual void Exit(EnemyAI& AI) {}
	virtual EEnemyState Evaluate(const EnemyAI& AI) const { return GetId(); }	//기본 = 그대로 유지
};

//XZ 평면 계산 (Y 는 파도 · 부력으로 흔들리므로 행동 판단에 안 씀)
namespace EnemyAIMath
{
	inline FPVector3 Flat(const FPVector3& V) { return FPVector3(V.x, 0.0f, V.z); }
	inline float FlatDistance(const FPVector3& A, const FPVector3& B) { const float dx = A.x - B.x, dz = A.z - B.z; return sqrtf(dx * dx + dz * dz); }
	inline FPVector3 FlatDirection(const FPVector3& From, const FPVector3& To) { return Flat(To - From).Normalize(); }	//길이 0 이면 (0, 0, 0)

	//플레이어 → 나 방향 (Radial, 길이 1) 과 선회 접선 (Tangent, 길이 1). 겹쳐서 방향을 못 구하면 false
	//  Tangent = Cross(Up, Radial) = Right (플레이어가 오른쪽 뱃전), Left 는 부호 반대
	//  OrbitAttack 의 이동과 EnemyAI 의 궤도 진입 판정이 같이 씀
	inline bool OrbitVectors(const EnemyAIContext& C, FPVector3& OutRadial, FPVector3& OutTangent)
	{
		const FPVector3 Radial = Flat(C.CurrentLocation - C.TargetLocation);
		if (Radial.LengthSq() < 0.0001f) return false;

		OutRadial = Radial.Normalize();
		OutTangent = Cross(FPVector3(0.0f, 1.0f, 0.0f), OutRadial).Normalize();
		if (C.OrbitDirection == EOrbitDirection::Left) OutTangent = OutTangent * -1.0f;
		return true;
	}
}

//Inactive : AI 꺼짐. 이동 · 사격 없음 (부력은 EnemyShip 이 계속)
class InactiveState : public EnemyAIState
{
public:
	virtual EEnemyState GetId() const override { return EEnemyState::Inactive; }
	virtual void Update(EnemyAI& AI, float DeltaTime) override;
};

//Patrol : SpawnLocation 중심 MoveArea 안에서 무작위 목적지 → 도착하면 다음 목적지 (SelectRandomPosition → MoveToPosition)
class PatrolState : public EnemyAIState
{
	bool bHasDestination = false;
	float DestinationTime = 0.0f;	//이 목적지로 간 시간 (초) : 너무 오래 못 가면 새로 고름 (이동 실패)

	void SelectRandomPosition(EnemyAI& AI);
	void MoveToPosition(EnemyAI& AI);

public:
	virtual EEnemyState GetId() const override { return EEnemyState::Patrol; }
	virtual void Enter(EnemyAI& AI) override;
	virtual void Update(EnemyAI& AI, float DeltaTime) override;
	virtual EEnemyState Evaluate(const EnemyAI& AI) const override;
};

//Chase : 플레이어 현재 위치로 항해 (공격 궤도의 진입 구간 밖일 때). 진입 구간에 들어오면 OrbitAttack, 너무 가까우면 KeepDistance
class ChaseState : public EnemyAIState
{
public:
	virtual EEnemyState GetId() const override { return EEnemyState::Chase; }
	virtual void Update(EnemyAI& AI, float DeltaTime) override;
	virtual EEnemyState Evaluate(const EnemyAI& AI) const override;
};

//OrbitAttack : 플레이어 둘레를 이번 공격 주기의 선택 반경 (EnemyAI::GetOrbitSteeringRadius) 으로 원을 그리며 선회 (선회 방향은 공격 주기를 시작할 때 정함, 머무는 동안 안 바뀜)
class OrbitAttackState : public EnemyAIState
{
public:
	virtual EEnemyState GetId() const override { return EEnemyState::OrbitAttack; }
	virtual void Update(EnemyAI& AI, float DeltaTime) override;
	virtual EEnemyState Evaluate(const EnemyAI& AI) const override;
};

//KeepDistance : 플레이어가 선택 반경의 진입 구간보다 가까우면 접선 + 멀어지는 방향으로 거리 확보 (선회 방향은 공격 주기에서 정한 그대로)
class KeepDistanceState : public EnemyAIState
{
public:
	virtual EEnemyState GetId() const override { return EEnemyState::KeepDistance; }
	virtual void Update(EnemyAI& AI, float DeltaTime) override;
	virtual EEnemyState Evaluate(const EnemyAI& AI) const override;
};

//Return : SpawnLocation 으로 복귀 (사격 안 함). 가는 도중 플레이어를 다시 찾으면 Chase, 도착하면 Patrol
class ReturnState : public EnemyAIState
{
public:
	virtual EEnemyState GetId() const override { return EEnemyState::Return; }
	virtual void Enter(EnemyAI& AI) override;
	virtual void Update(EnemyAI& AI, float DeltaTime) override;
	virtual void Exit(EnemyAI& AI) override;	//처음 자리에 돌아왔으면 체력 회복
	virtual EEnemyState Evaluate(const EnemyAI& AI) const override;
};
