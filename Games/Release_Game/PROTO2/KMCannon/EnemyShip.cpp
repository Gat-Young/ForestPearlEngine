#include "EnemyShip.h"
#include "KMGameMode.h"
#include "../Ship.h"
#include "ShipModel.h"
#include "../AOcean.h"
#include "CannonBall.h"
#if ENEMY_AI_DEBUG
#include "EnemyDebugRing.h"
#endif
#include "ForestPearlEngine/FPSceneComponent.h"
#include "ForestPearlEngine/FPGameTimer.h"
#include "ForestPearlEngine/FPWorld.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>

namespace
{
	const float MODEL_FRONT_YAW = 180.0f;	//모델 앞 방향 보정 (배 기준 도) : 플레이어 Ship 과 같음. 항해 요와는 따로
	const float MIN_ALIGN_SPEED = 0.4f;		//목표 방향과 반대로 틀어져 있을 때도 이 비율의 속도는 냄 (제자리에 서지 않고 큰 원을 그리며 돌게)
}

void EnemyShip::Initialize()
{
	Root = new FPSceneComponent(this);
	SetRootComponent(Root);
	AI = std::make_unique<EnemyAI>(this);
#if ENEMY_AI_DEBUG
	CreateDebugRings();
#endif
}

void EnemyShip::BeginPlay()
{
	//레벨에 놓인 자리 · 방향이 처음 자리 (이후 AI 가 항해하며 옮김)
	SpawnLocation = GetActorLocation();
	SpawnRotation = GetActorRotation();

	Health.Init(MaxHealth);
	Buoyancy.SetOceanMaterial(AOcean::FindOceanMaterial(GetWorld()));	//수면은 AOcean 의 Material (플레이어와 같은 Instance)
	CreateModel();
	ValidateSettings();
}

void EnemyShip::GetAll(FPWorld* World, std::vector<EnemyShip*>& Out)
{
	Out.clear();
	for (FPActor* Actor : World->GetGameActorList())
		if (EnemyShip* Enemy = dynamic_cast<EnemyShip*>(Actor))
			Out.push_back(Enemy);
}

//모델 하나를 만들어 Root 에 붙임 (이름 "<이 배>_<배 종류 Id>"). 플레이어 Player = nullptr → 적 팀
void EnemyShip::CreateModel()
{
	const std::string ClassName = GetShipModelClassName();

	std::string Id = ClassName;
	for (const FShipType* Type : ShipModel::GetShipTypes())
		if (Type->ClassName == ClassName) { Id = Type->Id; break; }

	Model = static_cast<ShipModel*>(GetWorld()->SpawnActor(ClassName, GetName() + "_" + Id));
	if (Model == nullptr)
	{
		std::cout << "[EnemyShip] spawn failed : " << ClassName << " (GameProjectLoader.cpp 에 등록했는지 확인)" << std::endl;
		return;
	}
	Model->Setup(this, nullptr, FPVector3(0.0f, 0.0f, 0.0f), MODEL_FRONT_YAW);
	Model->SetShown(bShown);

	//모델이 정해졌으니 부력 설정을 부력 컴포넌트에 한 번 넘김 (이후 모델은 바뀌지 않음)
	Model->SetupBuoyancy(Buoyancy);
}

void EnemyShip::UpdateBuoyancy()
{
	if (Model == nullptr) return;

	const auto* Timer = GetWorld()->GetGameTimer();
	float HeightChange = 0.0f;
	FPVector3 BuoyancyRotation(0.0f, 0.0f, 0.0f);
	if (Buoyancy.CalculateBuoyancy(Timer->TotalTime(), Timer->DeltaTime(), BuoyancyRotation, HeightChange))
		Root->AddWorldOffset(FPVector3(0.0f, HeightChange, 0.0f));

	//계산이 실패해도 (수면 없음) 모델 자세는 기본으로 맞춤
	Model->ApplyBuoyancyTilt(0.0f, 0.0f, BuoyancyRotation);
}

//설정값 검사 (거리 · 속도) + AttackRange 를 실제 포 사거리에 맞춤
void EnemyShip::ValidateSettings()
{
	const std::string Name = GetName();

	//실제 포 사거리 : 포구가 지금 향한 방향으로 쏜 포탄이 수면에 닿는 수평 거리의 평균 (포 사격은 이 자리로 날아감)
	//  AttackRange 가 이보다 길면 플레이어가 사거리 안에 있어도 포탄은 못 미치므로 AttackRange 를 이 값까지만
	if (Model != nullptr && !Model->GetMuzzles().empty())
	{
		const FTransform Pose = Model->GetActorTransform();
		float Sum = 0.0f;
		int Count = 0;
		for (const ShipModel::Muzzle& M : Model->GetMuzzles())
		{
			FPVector3 Pos, Dir, Spot;
			Model->MuzzleWorld(Pose, M, Pos, Dir);
			const auto& C = Model->CannonConfig(Model->GetMuzzleAttackDirection(M));
			float Time;
			if (!CannonBall::Landing(Pos, Dir * C.ProjectileSpeed, Spot, Time)) continue;
			FPVector3 H = Spot - Pos;
			H.y = 0;
			if (H.Length() > C.MaxRange) continue;
			Sum += H.Length();
			++Count;
		}
		if (Count > 0)
		{
			const float CannonRange = Sum / Count;
			std::cout << "[EnemyShip] " << Name << " : 포 평균 사거리 " << CannonRange << " m (AttackRange " << AttackRange << ")" << std::endl;
			if (AttackRange > CannonRange)
			{
				AttackRange = CannonRange;
				if (PreferredRange >= AttackRange) PreferredRange = AttackRange * 0.75f;
				if (MinAttackRange >= PreferredRange) MinAttackRange = PreferredRange * 0.5f;
				std::cout << "[EnemyShip] " << Name << " : AttackRange 를 포 사거리로 줄임 → Attack " << AttackRange << " / Preferred " << PreferredRange << " / Min " << MinAttackRange << std::endl;
			}
		}
	}

	const float ReengageRadius = LimitAreaRadius - ReengageMargin;
	const bool bValid =
		MoveAreaRadius > 0.0f && SearchAreaRadius > 0.0f && LimitAreaRadius > MoveAreaRadius
		&& ReengageMargin > 0.0f && ReengageRadius >= MoveAreaRadius
		&& MinAttackRange > 0.0f && MinAttackRange < PreferredRange && PreferredRange < AttackRange
		&& PatrolSpeed > 0.0f && ChaseSpeed > 0.0f && CombatSpeed > 0.0f && ReturnSpeed > 0.0f
		&& MaxHealth > 0.0f && TurnSpeed > 0.0f && Acceleration > 0.0f && FireInterval > 0.0f && ChargeTime >= 0.0f;
	if (!bValid)
		std::cout << "[EnemyShip] " << Name << " : 설정값 오류 (MoveArea < Limit 안쪽 재추적 범위, Min < Preferred < Attack, 속도 · 회전 · 간격 > 0) 확인" << std::endl;

	//선회 : 반지름 = 속도 ÷ 각속도. 선회 거리 (PreferredRange) 가 최소 선회 반지름보다 작으면 원을 그리지 못하고 밖으로 밀려남
	const float TurnRadius = CombatSpeed / (TurnSpeed * PI / 180.0f);
	if (TurnRadius > PreferredRange * 0.8f)
		std::cout << "[EnemyShip] " << Name << " : 최소 선회 반지름 " << TurnRadius << " m 가 PreferredRange " << PreferredRange << " m 에 비해 큼 (CombatSpeed 를 줄이거나 TurnSpeed 를 올릴 것)" << std::endl;
}

void EnemyShip::Tick()
{
	const float dt = GetWorld()->GetGameTimer()->DeltaTime();
	if (dt <= 0.0f) return;

	if (!bSinking && Health.IsDead()) BeginSinking();	//체력 0 : AI 끄고 가라앉기 시작

	AI->UpdateContext();
	AI->UpdateStateTree(dt);		//가고 싶은 방향 · 속도를 정함
	UpdateMovement(dt);				//실제 이동

	UpdateBuoyancy();
	if (Model != nullptr) Model->ApplyHitRock();	//근처 착수 파도 흔들림 (부력 뒤에 모양으로만)

	if (!bSinking && Health.IsDead()) BeginSinking();
	AI->UpdateAttack(dt);			//포구 위치가 최신인 지금 사격
#if ENEMY_AI_DEBUG
	UpdateDebugRings();
#endif
	if (bSinking && UpdateSinking(dt)) return;	//삭제를 요청했으면 더 건드리지 않음
	__super::Tick();
}

//AI 가 정한 방향으로 선체를 돌리고 (TurnSpeed 로 제한 · 최단 각도) 앞으로 항해. 옆으로 미끄러지지 않음
//  앞 = (sin 요, 0, cos 요) : Ship 과 같음. 영역 경계는 State 가 방향으로 유도하고 위치를 강제로 옮기지 않음
void EnemyShip::UpdateMovement(float DeltaTime)
{
	const EnemyAIContext& C = AI->GetContext();

	FPVector3 Rotation = GetActorRotation();
	float Yaw = Rotation.y;
	float TargetSpeed = C.DesiredSpeed;
	float Remain = 0.0f;	//돌고 난 뒤에도 남은 각도 (도)

	if (TargetSpeed > 0.0f)
	{
		const float TargetYaw = std::atan2(C.DesiredDirection.x, C.DesiredDirection.z) * 180.0f / PI;
		const float Diff = std::remainder(TargetYaw - Yaw, 360.0f);		//가까운 쪽 (−180 ~ 180)
		const float MaxStep = TurnSpeed * DeltaTime;
		const float Step = (std::max)(-MaxStep, (std::min)(Diff, MaxStep));
		Yaw += Step;
		Remain = Diff - Step;
		Rotation.y = Yaw;
		SetActorRotation(Rotation);

		//목표 방향과 많이 어긋나 있으면 속도를 줄여 큰 원 대신 제자리에서 방향부터 맞춤
		const float Align = (std::max)(0.0f, std::cos(Remain * PI / 180.0f));
		TargetSpeed *= MIN_ALIGN_SPEED + (1.0f - MIN_ALIGN_SPEED) * Align;
	}

	//가속 · 감속
	const float MaxChange = Acceleration * DeltaTime;
	CurrentSpeed += (std::max)(-MaxChange, (std::min)(TargetSpeed - CurrentSpeed, MaxChange));
	if (C.DesiredSpeed <= 0.0f && CurrentSpeed < 0.01f) CurrentSpeed = 0.0f;

	if (CurrentSpeed > 0.0f)
	{
		const float Radian = Yaw * PI / 180.0f;
		FPVector3 Delta = FPVector3(std::sin(Radian), 0.0f, std::cos(Radian)) * (CurrentSpeed * DeltaTime);
		// 양쪽 이동을 각자의 Tick에서 순서대로 검사해 상대 이동을 두 번 적용하지 않는다.
		auto* Mode = dynamic_cast<KMGameMode*>(GetWorld()->GetAuthGameMode());
		auto* Player = Mode ? Mode->GetPlayer() : nullptr;
		ShipModel::Contact H;
		if (Model && Model->IsCombatTarget() && Player && Player->GetModel() && Mode->CanMove()
			&& Model->SweepHull(*Player->GetModel(), Delta, H) && Dot(Delta, H.Normal) > 0)
		{
			if (!H.Overlap && !Health.IsDead() && DeltaTime > 0)
				Player->ResolveRamContact(Model, H.Other, H.Own, H.Normal * -1.0f, Delta * (1.0f / DeltaTime));
			Delta = Delta * (std::max)(0.0f, H.Time - 0.01f / (std::max)(Delta.Length(), 0.01f));
		}
		Root->AddWorldOffset(Delta);
	}
}

//체력 0 : AI 를 끄고 (발포 예고도 사라짐) 몸체 상자 안 무작위 자리 여러 곳을 연기 자리로 정함
void EnemyShip::BeginSinking()
{
	bSinking = true;
	SinkTime = 0.0f;
	AI->SetActive(false);
	if (Model != nullptr) Model->BeginSinking();
}

//연기를 뿜으며 모델을 수면 아래로 내림 (시작은 느리고 점점 빨라짐). 다 내려가면 모델과 자신을 삭제
bool EnemyShip::UpdateSinking(float DeltaTime)
{
	SinkTime += DeltaTime;
	if (Model != nullptr)
	{
		Model->UpdateSinking(SinkTime, DeltaTime, Root->GetComponentLocation().y);
	}

	if (SinkTime < ShipModel::SinkDuration) return false;

	//삭제 : Tick 순회 중에는 World 가 delete 를 순회가 끝난 뒤로 미룸. 모델 (부착된 자식) 을 먼저
	FPWorld* World = GetWorld();
	if (Model != nullptr)
	{
		Buoyancy.ClearBuoyancyPoints();	//지워질 모델의 부력 설정 해제 (물리 상태도 초기화)
		World->DestroyActor(Model);
		Model = nullptr;
	}
	World->DestroyActor(this);
	return true;
}

void EnemyShip::SetSpawnPoint(const FPVector3& Location, const FPVector3& Rotation)
{
	SpawnLocation = Location;
	SpawnRotation = Rotation;
	ResetToSpawn();
}

//모델 클래스 이름 "ShipModel_<Id>" 의 앞을 바꿔 "EnemyShip_<Id>" (자식 클래스 이름 규칙)
std::string EnemyShip::GetEnemyClassName() const
{
	std::string Name = GetShipModelClassName();
	const std::string Prefix = "ShipModel_";
	if (Name.compare(0, Prefix.size(), Prefix) == 0) Name.replace(0, Prefix.size(), "EnemyShip_");
	return Name;
}

void EnemyShip::SetShown(bool bInShown)
{
	bShown = bInShown;
	if (Model != nullptr) Model->SetShown(bShown);
}

void EnemyShip::SetAIActive(bool bActive)
{
	if (bSinking) return;	//가라앉는 배는 AI 를 다시 켜지 않음
	AI->SetActive(bActive);
}

void EnemyShip::ResetToSpawn()
{
	SetActorLocation(SpawnLocation);
	SetActorRotation(SpawnRotation);
	CurrentSpeed = 0.0f;
	Health.Reset();
	bSinking = false;		//가라앉던 중이면 취소하고 원래 높이로
	SinkTime = 0.0f;
	if (Model != nullptr) Model->SetDepthOffset(0.0f);
	Buoyancy.ResetMotion();
	AI->Reset();
	if (Model != nullptr) Model->ClearDamage();
}

#if ENEMY_AI_DEBUG
bool EnemyShip::bDebugDraw = false;

void EnemyShip::CreateDebugRings()
{
	struct RingDesc { const char* Path; float R, G, B; };
	static const RingDesc DESC[RING_COUNT] =
	{
		{ "EnemyDebug_Ring_Move", 0.1f, 0.4f, 1.0f },			//파랑
		{ "EnemyDebug_Ring_Search", 0.1f, 1.0f, 0.2f },			//초록
		{ "EnemyDebug_Ring_Limit", 1.0f, 0.1f, 0.1f },			//빨강
		{ "EnemyDebug_Ring_Attack", 1.0f, 0.5f, 0.0f },			//주황
		{ "EnemyDebug_Ring_Preferred", 1.0f, 1.0f, 0.1f },		//노랑
		{ "EnemyDebug_Ring_Destination", 0.1f, 1.0f, 1.0f },	//하늘
		{ "EnemyDebug_Ring_Target", 1.0f, 0.1f, 1.0f },			//보라
	};
	for (int i = 0; i < RING_COUNT; ++i)
	{
		DebugRings[i] = new EnemyDebugRing(this, DESC[i].Path, DESC[i].R, DESC[i].G, DESC[i].B);
		DebugRings[i]->SetupAttachment(Root);
	}
}

//매 Tick 끝 : 영역 중심 · 반지름을 지금 값으로. 선박 모델이 안 보이거나 표시가 꺼져 있으면 숨김
void EnemyShip::UpdateDebugRings()
{
	const bool bOn = bDebugDraw && bShown;
	for (EnemyDebugRing* Ring : DebugRings) Ring->SetActive(bOn);
	if (!bOn) return;

	const EnemyAIContext& C = AI->GetContext();
	const float Y = 2.0f;	//수면 위로 띄워 물결에 안 가리게
	FPVector3 Self = GetActorLocation();	Self.y = Y;
	FPVector3 Spawn = SpawnLocation;		Spawn.y = Y;

	DebugRings[RingMove]->Place(Spawn, MoveAreaRadius);
	DebugRings[RingSearch]->Place(Self, SearchAreaRadius);
	DebugRings[RingLimit]->Place(Spawn, LimitAreaRadius);
	DebugRings[RingAttack]->Place(Self, AttackRange);

	const EEnemyState State = AI->GetState();
	const bool bCombat = IsCombatState(State) && C.bTargetValid;
	FPVector3 Target = C.TargetLocation;	Target.y = Y;
	DebugRings[RingPreferred]->SetActive(bCombat);
	DebugRings[RingTarget]->SetActive(bCombat);
	if (bCombat)
	{
		DebugRings[RingPreferred]->Place(Target, PreferredRange);	//OrbitAttack 이 유지하려는 선회 원 (플레이어 중심)
		DebugRings[RingTarget]->Place(Target, 3.0f);
	}

	const bool bMoving = (State == EEnemyState::Patrol || State == EEnemyState::Return);
	DebugRings[RingDestination]->SetActive(bMoving);
	if (bMoving)
	{
		FPVector3 Destination = C.Destination;	Destination.y = Y;
		DebugRings[RingDestination]->Place(Destination, 3.0f);
	}
}
#endif
