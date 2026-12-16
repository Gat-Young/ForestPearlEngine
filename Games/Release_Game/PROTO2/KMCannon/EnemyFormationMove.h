#pragma once
#include "EnemyMove.h"

//진형 고정 (예전 방식) : 매 프레임 자리 = 플레이어 위치 + 레벨 상대 위치 (월드 기준, 플레이어가 돌아도 진형은 안 돎). 회전 없음
//  등장 = 자리에서 ENTRY_FROM 만큼 떨어진 곳 → 자리로 Duration 초 동안 미끄러져 옴
class EnemyFormationMove : public EnemyMove
{
	float EntryTime = 0, EntryDuration = 0;	//EntryDuration > 0 = 등장 중
	FPVector3 PrevPos = { 0, 0, 0 }, Vel = { 0, 0, 0 };

	FPVector3 Spot(EnemyShip& Ship) const;

public:
	const char* Name() const override { return "Formation"; }
	void Start(EnemyShip& Ship, bool bSnap) override;
	void BeginEntry(EnemyShip& Ship, float Duration) override;
	void EndEntry(EnemyShip& Ship, bool bSnap) override;
	void Tick(EnemyShip& Ship, float dt) override;
	FPVector3 Velocity() const override { return Vel; }
};
