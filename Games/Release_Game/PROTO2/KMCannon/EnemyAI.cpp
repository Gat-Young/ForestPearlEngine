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
	const float ORBIT_ENTER_TOLERANCE = 15.0f;	//궤도 진입 허용 거리 오차 (m) : 선택 반경 ± 이만큼 안에 들어와야 진입
	const float ORBIT_KEEP_TOLERANCE = 30.0f;	//궤도 이탈 허용 거리 오차 (m) : 진입 뒤에는 ± 이만큼까지 봐줌 (히스테리시스)
	const float ORBIT_ENTER_COS = 0.9063f;		//궤도 진입 방향 허용각 25° 의 cos (선체 앞 ↔ 접선)
	const float ORBIT_KEEP_COS = 0.7071f;		//궤도 이탈 방향 허용각 45° 의 cos
	const float ORBIT_STEER_MARGIN = 5.0f;		//OrbitAttack 이 따라가는 반경을 [최소, 최대] 양 끝에서 안쪽으로 당기는 양 (m)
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

	if (!bActive) SetState(EEnemyState::Inactive);	//이동 · 사격 중단. 발포 예고도 SetState 가 취소
}

void EnemyAI::Reset()
{
	bActive = false;
	SetState(EEnemyState::Inactive);
	EndAttackCycle();
	Context.DesiredSpeed = 0.0f;
	Context.bCanAttack = false;
	Context.Target = nullptr;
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
		if (std::find(List.begin(), List.end(), Context.Target) == List.end() || Context.Target->IsPendingDestroy()) Context.Target = nullptr;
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

//////////////////////////////////////////////////////////////////////////////
// 공격 궤도 (반경 · 구간)
float EnemyAI::GetOrbitMaxRadius() const
{
	return (std::min)(Owner->GetMaxOrbitRadius(), Owner->GetAttackRange());
}

float EnemyAI::GetOrbitRadius() const
{
	//공격 주기가 없는 짧은 틈 (Combat 이지만 아직 BeginAttackCycle 전) 에는 가운데 값으로 전환을 판단
	if (AttackPhase == EEnemyAttackPhase::None) return (Owner->GetMinOrbitRadius() + GetOrbitMaxRadius()) * 0.5f;
	return RandomOrbitRadius;
}

float EnemyAI::GetOrbitEnterLower() const { return (std::max)(Owner->GetMinOrbitRadius(), GetOrbitRadius() - ORBIT_ENTER_TOLERANCE); }
float EnemyAI::GetOrbitEnterUpper() const { return (std::min)(GetOrbitMaxRadius(), GetOrbitRadius() + ORBIT_ENTER_TOLERANCE); }
float EnemyAI::GetOrbitKeepLower() const { return (std::max)(Owner->GetMinOrbitRadius(), GetOrbitRadius() - ORBIT_KEEP_TOLERANCE); }
float EnemyAI::GetOrbitKeepUpper() const { return (std::min)(GetOrbitMaxRadius(), GetOrbitRadius() + ORBIT_KEEP_TOLERANCE); }

float EnemyAI::GetOrbitSteeringRadius() const
{
	const float Lower = Owner->GetMinOrbitRadius() + ORBIT_STEER_MARGIN;
	const float Upper = GetOrbitMaxRadius() - ORBIT_STEER_MARGIN;
	return std::clamp(GetOrbitRadius(), Lower, (std::max)(Lower, Upper));
}

//선체 앞 (요 기준 XZ 방향) 이 접선 방향과 허용각 안인지
bool EnemyAI::IsOrbitHeading(float MinDot) const
{
	FPVector3 Radial, Tangent;
	if (!EnemyAIMath::OrbitVectors(Context, Radial, Tangent)) return false;

	const float Yaw = Owner->GetActorRotation().y * PI / 180.0f;
	const FPVector3 Forward(sinf(Yaw), 0.0f, cosf(Yaw));
	return Dot(Forward, Tangent) >= MinDot;
}

bool EnemyAI::IsOrbitAcquired() const
{
	const float Distance = Context.DistanceToTarget;
	return Current == EEnemyState::OrbitAttack && !IsLimitViolated()
		&& Distance >= GetOrbitEnterLower() && Distance <= GetOrbitEnterUpper()
		&& IsOrbitHeading(ORBIT_ENTER_COS);
}

bool EnemyAI::IsOrbitMaintained() const
{
	const float Distance = Context.DistanceToTarget;
	return Current == EEnemyState::OrbitAttack && !IsLimitViolated()
		&& Distance >= GetOrbitKeepLower() && Distance <= GetOrbitKeepUpper()
		&& IsOrbitHeading(ORBIT_KEEP_COS);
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
	//내 현재 위치와 내 스폰 위치 둘 다 기준으로 검사 : 스폰 기준을 더해 다른 구역의 탐지 영역이 겹치지 않게
	return Context.bTargetValid
		&& Context.DistanceToTarget <= Owner->GetSearchAreaRadius()
		&& Context.TargetDistanceFromSpawn <= Owner->GetSearchAreaRadius();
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
	//Combat 에 처음 들어갈 때만 반경 · 방향을 새로 뽑음 (새 상태의 Enter · Update 보다 먼저). Combat 안의 전환 (Chase ↔ OrbitAttack ↔ KeepDistance) 에서는 그대로
	if (!bWasCombat && IsCombatState(Next)) BeginAttackCycle();

	States[(int)Current]->Exit(*this);
	Current = Next;
	States[(int)Current]->Enter(*this);

	if (!IsCombatState(Current)) EndAttackCycle();	//Return · Inactive · Patrol : 공격 주기 · 발포 예고 · 정해 둔 포 모두 취소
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
// 공격 주기 : 궤도 반경 뽑기 → 궤도 접근 · 진입 → 발사 시점 뽑기 → 예고 → 발사 → (쏘면) 새 주기
void EnemyAI::CancelAttack()
{
	ChargeFire::Cancel(Volley);
}

void EnemyAI::BeginAttackCycle()
{
	CancelAttack();
	RandomOrbitRadius = RandomFloat(Owner->GetMinOrbitRadius(), GetOrbitMaxRadius());
	Context.OrbitDirection = RandomInt(0, 1) == 0 ? EOrbitDirection::Left : EOrbitDirection::Right;
	AttackPhase = EEnemyAttackPhase::AcquireOrbit;
	FireDelay = 0.0f;
	OrbitElapsedTime = 0.0f;
	ChargeBeginTime = 0.0f;
	RetryRemaining = 0.0f;
#if ENEMY_AI_DEBUG
	std::cout << "[EnemyAI] " << Owner->GetName() << " CycleBegin Radius=" << RandomOrbitRadius
		<< " Direction=" << (Context.OrbitDirection == EOrbitDirection::Left ? "Left" : "Right") << std::endl;
#endif
}

void EnemyAI::StartOrbitWaiting()
{
	//광역 경고 시간을 포함해 궤도 진입 후 0.3초부터 최대 지연 (MaxAttackDelay) 사이에서 발사한다. (피할 시간을 최소한 보장)
	constexpr float MIN_FIRE_DELAY = 0.3f;
	FireDelay = RandomFloat(MIN_FIRE_DELAY, (std::max)(MIN_FIRE_DELAY, Owner->GetMaxAttackDelay()));
	OrbitElapsedTime = 0.0f;
	ChargeBeginTime = 0.0f;
	AttackPhase = EEnemyAttackPhase::Waiting;
#if ENEMY_AI_DEBUG
	std::cout << "[EnemyAI] " << Owner->GetName() << " OrbitAcquired Distance=" << Context.DistanceToTarget << " Delay=" << FireDelay << std::endl;
#endif
}

void EnemyAI::ResetOrbitWaiting(float RetryDelay)
{
#if ENEMY_AI_DEBUG
	if (AttackPhase == EEnemyAttackPhase::Waiting || AttackPhase == EEnemyAttackPhase::Charging)
		std::cout << "[EnemyAI] " << Owner->GetName() << " Cancel Elapsed=" << OrbitElapsedTime << " Retry=" << RetryDelay << std::endl;
#endif
	CancelAttack();
	AttackPhase = EEnemyAttackPhase::AcquireOrbit;
	OrbitElapsedTime = 0.0f;
	ChargeBeginTime = 0.0f;
	RetryRemaining = RetryDelay;
}

void EnemyAI::EndAttackCycle()
{
	CancelAttack();
	AttackPhase = EEnemyAttackPhase::None;
	RandomOrbitRadius = 0.0f;
	FireDelay = 0.0f;
	OrbitElapsedTime = 0.0f;
	ChargeBeginTime = 0.0f;
	RetryRemaining = 0.0f;
}

void EnemyAI::UpdateAttack(float DeltaTime)
{
	//이동 · 부력 · 피격 흔들림이 끝난 뒤의 최신 위치로 다시 확인
	RefreshSpatial();

	ShipModel* Model = Owner->GetModel();
	const bool bCombat = bActive && IsCombatState(Current) && Model != nullptr && Context.bTargetValid && !IsLimitViolated();
	Context.bCanAttack = bCombat && Context.DistanceToTarget <= Owner->GetAttackRange();

	if (!bCombat)	//비활성 · 침몰 · Combat 이탈 · 목표 소멸 · LimitArea 위반 : 예고도 공격 주기도 취소 (LimitArea 위반은 곧 Return 으로 바뀜)
	{
		if (AttackPhase != EEnemyAttackPhase::None) EndAttackCycle();
		return;
	}
	if (AttackPhase == EEnemyAttackPhase::None) BeginAttackCycle();

	//순차 발사 중 : 궤도 · 사거리를 다시 따지지 않고 남은 포를 마저 쏨 (Combat 을 벗어나면 위에서 이미 취소됨)
	if (AttackPhase == EEnemyAttackPhase::Firing)
	{
		ChargeFire::UpdateFire(*Model, Volley, DeltaTime);
		if (!ChargeFire::IsFiring(Volley)) BeginAttackCycle();		//다 쏜 뒤에만 새 반경 · 방향
		return;
	}

	//궤도에 들어오기 전에는 시간이 흐르지 않음. 들어온 프레임에는 경과 0 으로 이어서 아래를 처리 (발사 시점 = ChargeTime 이면 바로 예고)
	bool bEntered = false;
	if (AttackPhase == EEnemyAttackPhase::AcquireOrbit)
	{
		RetryRemaining = (std::max)(0.0f, RetryRemaining - DeltaTime);
		if (RetryRemaining > 0.0f || !Context.bCanAttack || !IsOrbitAcquired()) return;
		StartOrbitWaiting();
		bEntered = true;
	}

	//대기 · 예고 중 궤도를 벗어나거나 사거리 밖이면 예고를 취소하고 같은 반경으로 다시 궤도 진입부터
	if (!Context.bCanAttack || !IsOrbitMaintained())
	{
		ResetOrbitWaiting(0.0f);
		return;
	}

	if (!bEntered) OrbitElapsedTime += DeltaTime;
	const float ChargeTotal = (std::min)(Owner->GetChargeTime(), FireDelay);

	//예고 시작에 착탄점을 분산하고 광역 경고를 고정한다.
	if (AttackPhase == EEnemyAttackPhase::Waiting)
	{
		if (OrbitElapsedTime < (std::max)(0.0f, FireDelay - ChargeTotal)) return;

		const int Locked = ChargeFire::LockTowardTarget(*Model, Context.TargetLocation, Volley);
		if (Locked == 0)
		{
			ResetOrbitWaiting(ATTACK_RETRY);	//쏠 포 없음 (뱃전이 안 향함 · 재장전 · 못 닿음) → 같은 반경에서 다시
			return;
		}
		AttackPhase = EEnemyAttackPhase::Charging;
		ChargeBeginTime = OrbitElapsedTime;
#if ENEMY_AI_DEBUG
		std::cout << "[EnemyAI] " << Owner->GetName() << " ChargeStart Elapsed=" << OrbitElapsedTime << " ReadyMuzzles=" << Locked << std::endl;
#endif
		return;
	}

	//움직이는 동안 쏠 수 없게 된 포 (뱃전이 돌아감 · 정해 둔 자리까지 못 닿음) 는 예고에서도 뺌
	if (ChargeFire::Validate(*Model, Volley) == 0)
	{
		ResetOrbitWaiting(ATTACK_RETRY);
		return;
	}

	const float WarningTime = (std::max)(0.001f, FireDelay - ChargeBeginTime);
	const float Progress = std::clamp((OrbitElapsedTime - ChargeBeginTime) / WarningTime, 0.0f, 1.0f);
	ChargeFire::Charge(Volley, Progress);
	if (OrbitElapsedTime < FireDelay) return;

	//발사 : 무작위 순서로 한 발씩 (ChargeFire::BeginFire 가 첫 발, 나머지는 Firing 단계에서 UpdateFire)
	const int Fired = ChargeFire::BeginFire(*Model, Volley);
	if (Fired <= 0)
	{
		ResetOrbitWaiting(ATTACK_RETRY);	//한 발도 못 쏨 : 주기를 끝내지 않고 같은 반경에서 다시
		return;
	}

	if (KMSound* Sound = static_cast<KMSound*>(FPGameplayStatics::GetActorOfClass(Owner->GetWorld(), "KMSound")))
		Sound->PlayEnemyFire(Model->GetActorTransform().Location);	//일제사격 한 번에 한 번, 쏜 배 자리에서
#if ENEMY_AI_DEBUG
	std::cout << "[EnemyAI] " << Owner->GetName() << " Fire Fired=" << Fired << " Elapsed=" << OrbitElapsedTime << std::endl;
#endif
	AttackPhase = EEnemyAttackPhase::Firing;
	if (!ChargeFire::IsFiring(Volley)) BeginAttackCycle();		//첫 발에 다 쐈으면 바로 새 반경 · 방향
}
