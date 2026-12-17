#include "EnemyAIState.h"
#include "EnemyShip.h"
#include <algorithm>
#include <iostream>

namespace
{
	//Patrol
	const float PATROL_LOOKAHEAD = 12.0f;		//MoveArea 를 벗어날지 미리 보는 앞쪽 거리 (m)
	const float PATROL_MIN_TRAVEL = 15.0f;		//새 목적지는 지금 자리에서 최소 이만큼 (m) : 제자리 맴돌기 방지
	const float PATROL_MIN_TIMEOUT = 15.0f;		//목적지로 이만큼은 기다려 줌 (초). 그보다 (거리 ÷ 속도 × 3) 이 크면 그만큼
	const int PATROL_PICK_TRIES = 6;

	//OrbitAttack : 거리 오차 1m 당 방향을 중심 쪽으로 틀 양 (접선 1 기준), 최대
	const float DISTANCE_CORRECTION = 0.08f;
	const float MAX_DISTANCE_CORRECTION = 1.0f;

	//KeepDistance : 접선 · 멀어지는 방향 비율
	const float TANGENT_WEIGHT = 1.0f;
	const float ESCAPE_WEIGHT = 1.0f;

}

//////////////////////////////////////////////////////////////////////////////
// Inactive
void InactiveState::Update(EnemyAI& AI, float DeltaTime)
{
	AI.SetMove(FPVector3(0.0f, 0.0f, 0.0f), 0.0f);	//방향은 그대로, 속도만 0
}

//////////////////////////////////////////////////////////////////////////////
// Patrol
void PatrolState::Enter(EnemyAI& AI)
{
	bHasDestination = false;	//들어올 때마다 새 목적지
}

void PatrolState::Update(EnemyAI& AI, float DeltaTime)
{
	EnemyShip& Ship = AI.GetOwner();
	const EnemyAIContext& C = AI.GetContext();

	if (bHasDestination)
	{
		DestinationTime += DeltaTime;
		const float Distance = EnemyAIMath::FlatDistance(C.CurrentLocation, C.Destination);
		const float Timeout = (std::max)(PATROL_MIN_TIMEOUT, Distance / (std::max)(Ship.GetPatrolSpeed(), 0.1f) * 3.0f);
		const bool bArrived = Distance <= AI.GetArriveRadius(Ship.GetPatrolSpeed());
		if (bArrived || DestinationTime > Timeout) bHasDestination = false;	//도착 · 이동 실패 때만 새로 고름 (Tick 마다 아님)
	}

	if (!bHasDestination) SelectRandomPosition(AI);
	MoveToPosition(AI);
}

//MoveArea 안에 고르게 퍼진 무작위 자리 (반지름에 sqrt : 가운데에 몰리지 않게)
void PatrolState::SelectRandomPosition(EnemyAI& AI)
{
	EnemyShip& Ship = AI.GetOwner();
	EnemyAIContext& C = AI.GetContext();

	FPVector3 Picked = C.SpawnLocation;
	for (int i = 0; i < PATROL_PICK_TRIES; ++i)
	{
		const float Angle = EnemyAI::RandomFloat(0.0f, 2.0f * PI);
		const float Radius = sqrtf(EnemyAI::RandomFloat(0.0f, 1.0f)) * Ship.GetMoveAreaRadius();
		Picked = FPVector3(C.SpawnLocation.x + cosf(Angle) * Radius, C.SpawnLocation.y, C.SpawnLocation.z + sinf(Angle) * Radius);
		if (EnemyAIMath::FlatDistance(Picked, C.CurrentLocation) >= PATROL_MIN_TRAVEL) break;
	}

	C.Destination = Picked;
	bHasDestination = true;
	DestinationTime = 0.0f;
}

//목적지 쪽으로. 앞쪽 예상 위치가 MoveArea 밖이면 안쪽(SpawnLocation) 방향을 섞어 경계에서 부드럽게 틀어줌 (순간이동 보정 없음)
void PatrolState::MoveToPosition(EnemyAI& AI)
{
	EnemyShip& Ship = AI.GetOwner();
	const EnemyAIContext& C = AI.GetContext();

	FPVector3 Direction = EnemyAIMath::FlatDirection(C.CurrentLocation, C.Destination);

	const float Yaw = Ship.GetActorRotation().y * PI / 180.0f;
	const FPVector3 Ahead = C.CurrentLocation + FPVector3(sinf(Yaw), 0.0f, cosf(Yaw)) * PATROL_LOOKAHEAD;
	if (EnemyAIMath::FlatDistance(Ahead, C.SpawnLocation) > Ship.GetMoveAreaRadius())
		Direction = Direction + EnemyAIMath::FlatDirection(C.CurrentLocation, C.SpawnLocation);

	AI.SetMove(Direction, Ship.GetPatrolSpeed());
}

EEnemyState PatrolState::Evaluate(const EnemyAI& AI) const
{
	//Player 탐색 : 내 SearchArea 안 + 목표 · 나 모두 재추적 허용 범위 (LimitArea − 여유) 안
	if (AI.CanEngage(AI.GetReengageRadius()) && AI.IsTargetInSearchArea()) return EEnemyState::Chase;
	return EEnemyState::Patrol;
}

//////////////////////////////////////////////////////////////////////////////
// Chase
void ChaseState::Update(EnemyAI& AI, float DeltaTime)
{
	const EnemyAIContext& C = AI.GetContext();
	AI.SetMove(EnemyAIMath::FlatDirection(C.CurrentLocation, C.TargetLocation), AI.GetOwner().GetChaseSpeed());
}

EEnemyState ChaseState::Evaluate(const EnemyAI& AI) const
{
	//공격 궤도의 진입 구간 (선택 반경 ± 15m) 에 들어오면 OrbitAttack, 그보다 가까우면 KeepDistance (진입 구간 밖이면 계속 추격)
	const float Distance = AI.GetContext().DistanceToTarget;
	if (Distance > AI.GetOrbitEnterUpper()) return EEnemyState::Chase;
	if (Distance < AI.GetOrbitEnterLower()) return EEnemyState::KeepDistance;
	return EEnemyState::OrbitAttack;
}

//////////////////////////////////////////////////////////////////////////////
// OrbitAttack
void OrbitAttackState::Update(EnemyAI& AI, float DeltaTime)
{
	EnemyShip& Ship = AI.GetOwner();
	const EnemyAIContext& C = AI.GetContext();

	FPVector3 Radial, Tangent;
	if (!EnemyAIMath::OrbitVectors(C, Radial, Tangent))
	{
		AI.SetMove(FPVector3(0.0f, 0.0f, 0.0f), Ship.GetCombatSpeed());	//겹침 : 이전 방향 유지
		return;
	}

	//플레이어가 움직여도 이번 공격 주기의 선택 반경을 유지하도록 접선에 거리 오차 보정을 섞음 (매 Tick 최신 플레이어 위치가 중심)
	//  멀면(오차 +) 중심 쪽 (−Radial), 가까우면(오차 −) 바깥쪽 (+Radial)
	const float Error = C.DistanceToTarget - AI.GetOrbitSteeringRadius();
	const float Correction = (std::max)(-MAX_DISTANCE_CORRECTION, (std::min)(Error * DISTANCE_CORRECTION, MAX_DISTANCE_CORRECTION));
	AI.SetMove(Tangent - Radial * Correction, Ship.GetCombatSpeed());
}

EEnemyState OrbitAttackState::Evaluate(const EnemyAI& AI) const
{
	//유지 구간 (선택 반경 ± 30m) 을 벗어나면 이동 상태만 바뀜 (공격 주기의 반경 · 방향은 그대로)
	const float Distance = AI.GetContext().DistanceToTarget;
	if (Distance > AI.GetOrbitKeepUpper()) return EEnemyState::Chase;
	if (Distance < AI.GetOrbitKeepLower()) return EEnemyState::KeepDistance;
	return EEnemyState::OrbitAttack;
}

//////////////////////////////////////////////////////////////////////////////
// KeepDistance
void KeepDistanceState::Update(EnemyAI& AI, float DeltaTime)
{
	EnemyShip& Ship = AI.GetOwner();
	const EnemyAIContext& C = AI.GetContext();

	FPVector3 Radial, Tangent;
	if (!EnemyAIMath::OrbitVectors(C, Radial, Tangent))
	{
		AI.SetMove(FPVector3(0.0f, 0.0f, 0.0f), Ship.GetCombatSpeed());
		return;
	}

	//옆으로 미끄러지지 않고, 이 방향으로 선체를 돌려 앞으로 항해 (EnemyShip::UpdateMovement)
	AI.SetMove(Tangent * TANGENT_WEIGHT + Radial * ESCAPE_WEIGHT, Ship.GetCombatSpeed());
}

EEnemyState KeepDistanceState::Evaluate(const EnemyAI& AI) const
{
	//선택 반경의 진입 구간으로 돌아오면 OrbitAttack, 진입 구간보다 멀어졌으면 Chase
	const float Distance = AI.GetContext().DistanceToTarget;
	if (Distance > AI.GetOrbitEnterUpper()) return EEnemyState::Chase;
	if (Distance >= AI.GetOrbitEnterLower()) return EEnemyState::OrbitAttack;
	return EEnemyState::KeepDistance;
}

//////////////////////////////////////////////////////////////////////////////
// Return
void ReturnState::Enter(EnemyAI& AI)
{
	AI.GetContext().Destination = AI.GetContext().SpawnLocation;
}

void ReturnState::Update(EnemyAI& AI, float DeltaTime)
{
	const EnemyAIContext& C = AI.GetContext();
	AI.SetMove(EnemyAIMath::FlatDirection(C.CurrentLocation, C.SpawnLocation), AI.GetOwner().GetReturnSpeed());
}

void ReturnState::Exit(EnemyAI& AI)
{
	//처음 자리 (도착 반경) 에 돌아온 채로 나가면 체력 회복. 복귀 도중 다시 쫓으러 나가면 회복 안 함
	if (AI.GetContext().DistanceFromSpawn <= AI.GetArriveRadius(AI.GetOwner().GetReturnSpeed()))
		AI.GetOwner().RestoreHealth();
}

EEnemyState ReturnState::Evaluate(const EnemyAI& AI) const
{
	const EnemyAIContext& C = AI.GetContext();

	//복귀 중 재탐색 (우선순위 2) : MoveArea 에 들어온 것만으로 복귀를 끝내지 않고, 재추적 허용 범위 안에서만 다시 쫓음
	if (AI.CanEngage(AI.GetReengageRadius()) && AI.IsTargetInSearchArea()) return EEnemyState::Chase;

	//SpawnLocation 도착 → Patrol
	if (C.DistanceFromSpawn <= AI.GetArriveRadius(AI.GetOwner().GetReturnSpeed())) return EEnemyState::Patrol;
	return EEnemyState::Return;
}
