#include "EnemyShip.h"
#include "ShipModel.h"
#include "../AOcean.h"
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
	if (auto* Ocean = static_cast<AOcean*>(FPGameplayStatics::GetActorOfClass(GetWorld(), "AOcean")))
		Buoyancy.SetOcean(Ocean->GetOceanComponent());
	Leader = FPGameplayStatics::GetActorOfClass(GetWorld(), "Ship");
	Relative = GetActorLocation();
	if (Leader != nullptr) Relative = Relative - Leader->GetActorLocation();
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

	if (bAIActive) AI->Tick(dt);
	__super::Tick();
}

void EnemyShip::SetShown(bool bShown)
{
	if (Model != nullptr) Model->SetShown(bShown);
}

void EnemyShip::SetSailingLocation(const FPVector3& Position)
{
	SetActorLocation(Position);
	if (!Model) return;

	const auto* Points = Model->GetBuoyancyPoints();
	float HeightChange = 0;
	if (Points && Buoyancy.Solve(*Points, Model->GetBuoyancyPivot(), {},
		GetWorld()->GetGameTimer()->TotalTime(), WaveTilt, HeightChange))
		Root->AddWorldOffset({0, HeightChange, 0});
	else
		WaveTilt = {};

	Model->SetRoll(0, WaveTilt);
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
