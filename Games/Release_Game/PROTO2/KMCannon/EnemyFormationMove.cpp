#include "EnemyFormationMove.h"
#include "EnemyShip.h"
#include <algorithm>

namespace
{
	const FPVector3 ENTRY_FROM = { 0.0f, 0.0f, 120.0f };	//등장 시작 = 자리 (플레이어 + 레벨 상대 위치) 에서 이만큼 떨어진 곳 (월드, m)
}

FPVector3 EnemyFormationMove::Spot(EnemyShip& Ship) const
{
	FPActor* L = Ship.GetLeader();
	return (L != nullptr) ? L->GetActorLocation() + Ship.GetSlot() : Ship.GetSlot();
}

void EnemyFormationMove::Start(EnemyShip& Ship, bool)
{
	EntryDuration = 0;
	Ship.SetSailingLocation(Spot(Ship));	//위치가 진형에 묶여 있어서 언제나 바로 자리로
	FPVector3 R = Ship.GetActorRotation();
	Ship.SetActorRotation({ R.x, 0.0f, R.z });	//회전 없음 (레벨 방향)
	PrevPos = Ship.GetActorLocation();
	Vel = { 0, 0, 0 };
}

void EnemyFormationMove::BeginEntry(EnemyShip& Ship, float Duration)
{
	Start(Ship, true);
	EntryTime = 0;
	EntryDuration = Duration;
	Ship.SetSailingLocation(Spot(Ship) + ENTRY_FROM);
	PrevPos = Ship.GetActorLocation();
}

void EnemyFormationMove::EndEntry(EnemyShip& Ship, bool)
{
	EntryDuration = 0;
	Ship.SetSailingLocation(Spot(Ship));
}

void EnemyFormationMove::Tick(EnemyShip& Ship, float dt)
{
	FPVector3 Pos = Spot(Ship);
	if (EntryDuration > 0)
	{
		EntryTime += dt;
		float t = (std::min)(EntryTime / EntryDuration, 1.0f);
		t = t * t * (3 - 2 * t);		//처음 · 끝 부드럽게
		Pos = Pos + ENTRY_FROM * (1 - t);
		if (EntryTime >= EntryDuration) EntryDuration = 0;
	}
	Ship.SetSailingLocation(Pos);

	FPVector3 Now = Ship.GetActorLocation();
	if (dt > 0.0f) Vel = (Now - PrevPos) * (1.0f / dt);
	Vel.y = 0;
	PrevPos = Now;
}
