#pragma once
#include "../GameMode.h"		//ControllerList = GameController 그대로 물려받음
#include "KMGameState.h"
#include "../Ship.h"		//FCameraPreset
#include "CannonBall.h"			//ETeam
#include <vector>

class Ship;
class EnemyShip;

//////////////////////////////////////////////////////////////////////////////
//
// KMCannon 규칙 : 상태 진행 · 점수 계산 · 적 등장 / 사격 지시
//
//  - 레벨 JSON "gamemode": "KMGameMode"
//  - World 가 GameMode 를 액터보다 먼저 BeginPlay 함 → 첫 Tick 에서 Start
//  - P + 1 ~ 7 = 그 상태로 강제 SET (초기값으로). Enter = 로비 → 시작, 결과 → 로비로
//
class KMGameMode : public GameMode
{
	KMGameState State;
	Ship* Player = nullptr;
	std::vector<EnemyShip*> Enemies;
	bool bStarted = false;

	//카메라 이동 출발점 (상태 들어갈 때 지금 카메라)
	FCameraPreset CamStart = {};
	float TurnStartYaw = 0, TurnStartPitch = 0;

	void Start();
	void EndBattle(EResult R);
	void UpdateScore();

public:
	virtual void Tick() override;

	void SetPhase(EPhase P);		//강제 SET + 그 상태 초기값 (P+숫자 · 자동 진행 · Enter 공통)
	bool OnKey();					//Ship::CannonInput 이 먼저 부름. 처리했으면 true
	bool CanFire() const { return State.Phase == EPhase::Sail || State.Phase == EPhase::Battle; }
	const KMGameState& GetState() const { return State; }

	void OnShot(int Count);						//플레이어가 쏨
	void OnHit(ETeam Shooter, bool bCritical);	//포탄이 배를 맞힘 : 명중 판정이 생기면 CannonBall 이 부름
};
