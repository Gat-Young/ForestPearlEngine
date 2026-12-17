#pragma once
#include "EnemyMove.h"

//조향 : 자리(타겟) = 플레이어 둘레의 자기 궤도대 (레벨 자리 기준 각도 · 반지름) 안에서 오가는 점 → 맴돌며 다가왔다 물러남
//  배는 그 자리 쪽으로 뱃머리를 돌리며 앞으로만 감 (옆으로 안 미끄러짐). 회전 · 속도 = 플레이어 기준 ± 편차
//  다른 적 · 플레이어와 부딪칠 것 같으면 미리 돌아 피하고 (가까우면 감속 · 빠르게 지나감), 플레이어가 가까이 오면 도망
class EnemySteerMove : public EnemyMove
{
	float EntryTime = 0, EntryDuration = 0;
	float EntryBoost = 0;					//> 0 = 등장 중 : 플레이어보다 이만큼까지 빠르게 (m/초)

	//궤도대 : 레벨 자리 (플레이어 배 기준) 의 각도 · 반지름
	float BaseAngle = 0, BaseRadius = 0;
	float FrameYaw = 0;						//궤도 기준 방향 = 플레이어 요를 늦게 따라감

	//조향 상태
	float Yaw = 0;							//지금 뱃머리 방향 (도)
	float Speed = 0;						//지금 속도 (m/초)
	FPVector3 PrevLeaderPos = { 0, 0, 0 };	//플레이어 속도 구하기용
	float FleeTimer = 0;					//> 0 = 도망 중
	FPVector3 FleeAway = { 0, 0, 1 };		//도망 방향 (플레이어 → 나)
	float ScareTimer = 0;					//> 0 = 맞아서 빠르게 도망 중 (Scare)
	bool bScareReturn = false;				//맞아서 도망친 뒤 자리로 돌아오는 중 (RETURN_SPEED 로 조금 빠르게)
	float BurstTimer = 0;					//> 0 = 충돌 피해 빠르게 지나가는 중
	float UTurnSide = 0;					//U턴 중 도는 방향 (+1 오른쪽 · -1 왼쪽 · 0 = U턴 아님)
	bool bAvoidBrake = false;				//이번 프레임 : 앞에 부딪칠 상대 → 감속

	//배마다 조금씩 다르게 (BeginEntry 때마다 새로 뽑음) : 똑같이 움직이지 않도록
	float TurnRate = 0;						//최대 회전 속도 (도/초) = 플레이어 ShipTurnSpeed ± TURN_SPEED_VAR
	float SwingTime = 0;
	float SideW = 1, SidePhase = 0;			//좌우로 오감 (사인)
	float RadiusW = 1, RadiusPhase = 0;		//가까워졌다 멀어졌다 (사인)

	void InitOrbit(EnemyShip& Ship);		//레벨 자리 → 궤도대
	void RollVariation(EnemyShip& Ship);
	void ResetToSlot(EnemyShip& Ship);		//바로 자리에 · 플레이어 방향으로
	void Steer(EnemyShip& Ship, float dt);
	FPVector3 Spot(EnemyShip& Ship) const;	//궤도 위 지금 자리

public:
	const char* Name() const override { return "Steer"; }
	void Start(EnemyShip& Ship, bool bSnap) override;
	void BeginEntry(EnemyShip& Ship, float Duration) override;
	void EndEntry(EnemyShip& Ship, bool bSnap) override;
	void Tick(EnemyShip& Ship, float dt) override;
	FPVector3 Velocity() const override;
	void Scare(EnemyShip& Ship) override;
};
