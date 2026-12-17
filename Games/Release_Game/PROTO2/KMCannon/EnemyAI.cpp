#include "EnemyAI.h"
#include "EnemyAIState.h"
#include "EnemyShip.h"
#include "ShipModel.h"
#include "KMSound.h"
#include "ForestPearlEngine/FPWorld.h"
#include "ForestPearlEngine/Utility/FPGameplayStatics.h"
#include "ForestPearlEngine/FTransform.h"
#include <algorithm>
#include <iostream>
#include <random>

namespace
{
	const float ARRIVE_RADIUS_MIN = 4.0f;		//도착으로 치는 최소 거리 (m)
	const float ARRIVE_TURN_MARGIN = 1.2f;		//선회 반지름의 이 배수 안이면 도착 (목적지 둘레를 맴돌지 않게)
	const float FIRST_FIRE_DELAY = 1.5f;		//AI 가 켜지거나 Combat 에 처음 들어간 뒤 첫 발포 예고까지 최소 시간 (초)
	const float ATTACK_RETRY = 0.5f;			//쏠 포가 없거나 예고가 취소된 뒤 다시 시도하기까지 (초) : 선회로 뱃전 방향이 바뀌므로 짧게 자주
	const float NO_TARGET_DISTANCE = 1.0e9f;	//목표가 없을 때의 거리 (어떤 범위 조건도 통과 못 함)

	std::mt19937& Random()
	{
		static std::mt19937 Engine{ std::random_device{}() };
		return Engine;
	}
}

float EnemyAI::RandomFloat(float Min, float Max)
{
	return std::uniform_real_distribution<float>(Min, Max)(Random());
}

int EnemyAI::RandomInt(int Min, int Max)
{
	return std::uniform_int_distribution<int>(Min, Max)(Random());
}

const char* EnemyAI::GetStateName(EEnemyState S)
{
	static const char* NAMES[] = { "Inactive", "Patrol", "Chase", "OrbitAttack", "KeepDistance", "Return" };
	static_assert(sizeof(NAMES) / sizeof(NAMES[0]) == (int)EEnemyState::COUNT, "NAMES 개수 = EEnemyState 개수");
	return NAMES[(int)S];
}

EnemyAI::EnemyAI(EnemyShip* InOwner) : Owner(InOwner)
{
	Context.Owner = Owner;
	States[(int)EEnemyState::Inactive] = std::make_unique<InactiveState>();
	States[(int)EEnemyState::Patrol] = std::make_unique<PatrolState>();
	States[(int)EEnemyState::Chase] = std::make_unique<ChaseState>();
	States[(int)EEnemyState::OrbitAttack] = std::make_unique<OrbitAttackState>();
	States[(int)EEnemyState::KeepDistance] = std::make_unique<KeepDistanceState>();
	States[(int)EEnemyState::Return] = std::make_unique<ReturnState>();
}

EnemyAI::~EnemyAI() = default;

//////////////////////////////////////////////////////////////////////////////
// 켜기 · 끄기 · 처음으로
void EnemyAI::SetActive(bool bInActive)
{
	if (bActive == bInActive) return;	//이미 켜져 있으면 (Sail → Battle 처럼 이어질 때) 상태 · 발포 타이머를 건드리지 않음
	bActive = bInActive;

	if (bActive) FireTimer = FIRST_FIRE_DELAY + Owner->GetFireInterval() * 0.5f * RandomFloat(0.0f, 1.0f);	//적 배끼리 첫 발 엇갈리게
	else SetState(EEnemyState::Inactive);	//이동 · 사격 중단. 발포 예고도 SetState 가 취소
}

void EnemyAI::Reset()
{
	bActive = false;
	SetState(EEnemyState::Inactive);
	CancelAttack();
	Context.DesiredSpeed = 0.0f;
	Context.bCanAttack = false;
	Context.Target = nullptr;
	FireTimer = FIRST_FIRE_DELAY;
}

//////////////////////////////////////////////////////////////////////////////
// Context
void EnemyAI::ResolveTarget()
{
	FPWorld* World = Owner->GetWorld();

	//제거된 Actor 를 계속 쥐고 있지 않게 매 프레임 확인 (World 목록에 있나)
	if (Context.Target != nullptr)
	{
		const std::vector<FPActor*>& List = World->GetGameActorList();
		if (std::find(List.begin(), List.end(), Context.Target) == List.end()) Context.Target = nullptr;
	}
	if (Context.Target == nullptr) Context.Target = FPGameplayStatics::GetActorOfClass(World, "Ship");	//플레이어 = Ship 액터 (모델이 뭐든)
	Context.bTargetValid = (Context.Target != nullptr);
}

void EnemyAI::RefreshSpatial()
{
	Context.SpawnLocation = Owner->GetSpawnLocation();
	Context.CurrentLocation = Owner->GetActorLocation();
	Context.DistanceFromSpawn = EnemyAIMath::FlatDistance(Context.CurrentLocation, Context.SpawnLocation);

	if (Context.bTargetValid)
	{
		Context.TargetLocation = Context.Target->GetActorLocation();
		Context.TargetDistanceFromSpawn = EnemyAIMath::FlatDistance(Context.TargetLocation, Context.SpawnLocation);
		Context.DistanceToTarget = EnemyAIMath::FlatDistance(Context.CurrentLocation, Context.TargetLocation);
	}
	else
	{
		Context.TargetDistanceFromSpawn = NO_TARGET_DISTANCE;
		Context.DistanceToTarget = NO_TARGET_DISTANCE;
	}
}

void EnemyAI::UpdateContext()
{
	ResolveTarget();
	RefreshSpatial();
}

//////////////////////////////////////////////////////////////////////////////
// 판정 (State 들이 씀)
float EnemyAI::GetReengageRadius() const
{
	return Owner->GetLimitAreaRadius() - Owner->GetReengageMargin();
}

float EnemyAI::GetEnterOrbitRange() const
{
	return (Owner->GetPreferredRange() + Owner->GetAttackRange()) * 0.5f;
}

float EnemyAI::GetArriveRadius(float Speed) const
{
	const float TurnRate = (std::max)(Owner->GetTurnSpeed(), 1.0f) * PI / 180.0f;	//rad/s
	return (std::max)(ARRIVE_RADIUS_MIN, Speed / TurnRate * ARRIVE_TURN_MARGIN);	//선회 반지름 = 속도 ÷ 각속도
}

bool EnemyAI::IsLimitViolated() const
{
	return !Context.bTargetValid
		|| Context.DistanceFromSpawn >= Owner->GetLimitAreaRadius()
		|| Context.TargetDistanceFromSpawn > Owner->GetLimitAreaRadius();
}

bool EnemyAI::CanEngage(float AreaRadius) const
{
	return Context.bTargetValid
		&& Context.DistanceFromSpawn <= AreaRadius
		&& Context.TargetDistanceFromSpawn <= AreaRadius;
}

bool EnemyAI::IsTargetInSearchArea() const
{
	return Context.bTargetValid && Context.DistanceToTarget <= Owner->GetSearchAreaRadius();
}

void EnemyAI::SetMove(const FPVector3& Direction, float Speed)
{
	const FPVector3 Flat = EnemyAIMath::Flat(Direction);
	if (Flat.LengthSq() > 0.000001f) Context.DesiredDirection = Flat.Normalize();	//길이 0 이면 이전 유효 방향 유지
	Context.DesiredSpeed = Speed;
}

//////////////////////////////////////////////////////////////////////////////
// State Tree
void EnemyAI::SetState(EEnemyState Next)
{
	if (Next == Current) return;	//같은 상태가 이어지는 동안 Enter 를 다시 안 부름

	const bool bWasCombat = IsCombatState(Current);
#if ENEMY_AI_DEBUG
	std::cout << "[EnemyAI] " << Owner->GetName() << " : " << GetStateName(Current) << " -> " << GetStateName(Next) << std::endl;
#endif
	States[(int)Current]->Exit(*this);
	Current = Next;
	States[(int)Current]->Enter(*this);

	if (!IsCombatState(Current)) CancelAttack();	//Return · Inactive · Patrol : 발포 예고 · 정해 둔 포 취소
	else if (!bWasCombat) FireTimer = (std::max)(FireTimer, FIRST_FIRE_DELAY);	//Combat 에 처음 들어갈 때만 (Combat 안의 전환에서는 FireTimer 를 안 건드림)
}

EEnemyState EnemyAI::ResolveTransition() const
{
	//우선순위 1 : Combat 공통 LimitArea · 목표 소멸 검사 (하위 상태마다 따로 안 만듦)
	if (IsCombatState(Current) && IsLimitViolated()) return EEnemyState::Return;

	//우선순위 2 · 3 : 지금 상태의 탐색 · 사거리 조건. 우선순위 4 : 그대로
	return States[(int)Current]->Evaluate(*this);
}

void EnemyAI::UpdateStateTree(float DeltaTime)
{
	if (!bActive)
	{
		SetState(EEnemyState::Inactive);	//우선순위 0
	}
	else
	{
		if (Current == EEnemyState::Inactive) SetState(EEnemyState::Patrol);	//켜짐 → Active { Patrol }
		SetState(ResolveTransition());
	}

	States[(int)Current]->Update(*this, DeltaTime);
}

//////////////////////////////////////////////////////////////////////////////
// 공격
void EnemyAI::CancelAttack()
{
	ChargeTime = -1.0f;
	ChargeFire::Cancel(Shots);
}

void EnemyAI::UpdateAttack(float DeltaTime)
{
	//이동 · 부력 · 피격 흔들림이 끝난 뒤의 최신 위치로 다시 확인
	RefreshSpatial();

	ShipModel* Model = Owner->GetModel();
	Context.bCanAttack = bActive && IsCombatState(Current) && Model != nullptr && Context.bTargetValid
		&& Context.DistanceFromSpawn < Owner->GetLimitAreaRadius()
		&& Context.TargetDistanceFromSpawn <= Owner->GetLimitAreaRadius()
		&& Context.DistanceToTarget <= Owner->GetAttackRange();

	if (!bActive || !IsCombatState(Current))
	{
		if (ChargeTime >= 0.0f) CancelAttack();
		return;
	}

	//간격 : 예고 시작 사이 (Combat 안의 상태 전환으로는 초기화 안 됨)
	FireTimer -= DeltaTime;
	if (ChargeTime < 0.0f)
	{
		if (FireTimer > 0.0f) return;
		if (!Context.bCanAttack) { FireTimer = 0.0f; return; }		//조건이 될 때까지 대기 (시간이 마이너스로 쌓이지 않게)
		ChargeTime = 0.0f;
		ChargeFire::Cancel(Shots);
		FireTimer += Owner->GetFireInterval();
	}

	//예고 중에도 조건을 계속 확인 : 사거리 · 영역을 벗어나면 취소
	if (!Context.bCanAttack)
	{
		CancelAttack();
		FireTimer = ATTACK_RETRY;
		return;
	}

	//예고 첫 프레임 : 플레이어 쪽을 보는 포마다 지금 포신 방향으로 떨어질 자리를 정해 둠 (예고 동안 원이 그 자리에 고정)
	if (Shots.empty() && ChargeTime == 0.0f)
	{
		if (ChargeFire::Lock(*Model, Context.TargetLocation, Shots) == 0)
		{
			CancelAttack();		//그쪽에 포 없음 → 선회하며 뱃전이 향할 때 다시
			FireTimer = ATTACK_RETRY;
			return;
		}
	}

	//움직이는 동안 쏠 수 없게 된 포 (뱃전이 돌아감 · 정해 둔 자리까지 못 닿음) 는 예고에서도 뺌
	if (ChargeFire::Validate(*Model, Shots) == 0)
	{
		CancelAttack();
		FireTimer = ATTACK_RETRY;
		return;
	}

	const float ChargeTotal = (std::max)(Owner->GetChargeTime(), 0.01f);
	ChargeTime += DeltaTime;
	if (ChargeTime < ChargeTotal)
	{
		ChargeFire::Charge(*Model, Shots, ChargeTime / ChargeTotal);
		return;
	}

	//발사 : 쏘는 순간 포구 위치로 다시 확인해서 쏠 수 있는 포만 (ChargeFire::Fire)
	const int Fired = ChargeFire::Fire(*Model, Shots);
	CancelAttack();
	if (Fired > 0)
	{
		if (KMSound* Sound = static_cast<KMSound*>(FPGameplayStatics::GetActorOfClass(Owner->GetWorld(), "KMSound")))
			Sound->PlayEnemyFire(Model->GetActorTransform().Location);	//일제사격 한 번에 한 번, 쏜 배 자리에서
	}
}
