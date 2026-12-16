#include "EnemyShip.h"
#include "ShipModel.h"
#include "ForestPearlEngine/FPSceneComponent.h"
#include "ForestPearlEngine/FPGameTimer.h"
#include "ForestPearlEngine/FPWorld.h"
#include "ForestPearlEngine/Utility/FPGameplayStatics.h"
#include <algorithm>

namespace
{
	const FPVector3 ENTRY_FROM = { 0.0f, 0.0f, 60.0f };	//등장 시작 = 제자리(플레이어 + Relative) 에서 이만큼 떨어진 곳 (월드, m) // 데이터읽어오도록 변경 예정 //@TODO
}

void EnemyShip::Initialize()
{
	Root = new FPSceneComponent(this);
	SetRootComponent(Root);
	AI = std::make_unique<EnemyAI>(this);
}

void EnemyShip::BeginPlay()
{
	Buoyancy.BindOcean();
	Leader = FPGameplayStatics::GetActorOfClass(GetWorld(), "Ship");
	Relative = GetActorLocation();
	if (Leader != nullptr) Relative = Relative - Leader->GetActorLocation();

	//모델 : 레벨 rotation.y = 모델 앞 방향 → 모델 쪽으로 넘기고 몸통은 안 돌림 (부력 기울기 축이 몸통 기준)
	float Yaw = GetActorRotation().y;
	SetActorRotation({ 0.0f, 0.0f, 0.0f });
	ModelSlot.Init(this, nullptr, { 0.0f, 0.0f, 0.0f }, Yaw);
	Model = ModelSlot.Get();
}

void EnemyShip::Tick()
{
	float dt = GetWorld()->GetGameTimer()->DeltaTime();

	FPVector3 Pos = Spot();
	if (EntryDuration > 0)
	{
		EntryTime += dt;
		float t = (std::min)(EntryTime / EntryDuration, 1.0f);
		t = t * t * (3 - 2 * t);		//처음 · 끝 부드럽게
		Pos = Pos + ENTRY_FROM * (1 - t);
		if (EntryTime >= EntryDuration) EntryDuration = 0;
	}
	SetSailingLocation(Pos);
	Buoyancy.UpdatePose(Model, *Root, 0.0f, 0.0f);
	if (Model != nullptr) Model->ApplyHitRock();	//근처 착수 파도 흔들림 (부력 뒤에 모양으로만)

	if (bAIActive) AI->Tick(dt);
	__super::Tick();
}

void EnemyShip::SetShown(bool bShown)
{
	ModelSlot.SetShown(bShown);	//종류를 바꿔도 유지
}

void EnemyShip::SetSailingLocation(const FPVector3& Position)
{
	SetActorLocation({Position.x, GetActorLocation().y, Position.z});
}

void EnemyShip::SetAIActive(bool bActive)
{
	if (bActive && !bAIActive) AI->Restart();	//켜질 때마다 첫 발 엇갈리게
	bAIActive = bActive;
}

void EnemyShip::BeginEntry(float Duration)
{
	EntryTime = 0;
	EntryDuration = Duration;
	SetSailingLocation(Spot() + ENTRY_FROM);
}

void EnemyShip::EndEntry()
{
	EntryDuration = 0;
	SetSailingLocation(Spot());
}

FPVector3 EnemyShip::Spot() const
{
	return (Leader != nullptr) ? Leader->GetActorLocation() + Relative : Relative;
}
