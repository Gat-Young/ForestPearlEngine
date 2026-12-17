#pragma once
#include "../GameMode.h"		//ControllerList = GameController 그대로 물려받음
#include "KMGameState.h"
#include "../Ship.h"		//FCameraPreset
#include "CannonBall.h"			//ETeam
#include "ResultRecord.h"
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
//  - 오른Shift + , . = 적 배 종류 이전 · 다음 (테스트용, 상태 상관없이 적 전부)
//  - 전투마다 적 배 종류 · 수 = Assets/Model/KM/Battles.json (적 등장 = SailToBattle 때 입힘). P+8 = 다음 전투
//
class KMGameMode : public GameMode
{
public:
	//점수가 바뀐 일 (TakeScoreEvents) : bPlayer = 플레이어 배 위 (내 점수), false = 적 배 위 (그 적 입장 점수)
	struct FScoreEvent { ShipModel* Ship; int Delta; bool bPlayer; };
private:
	KMGameState State;
	Ship* Player = nullptr;
	std::vector<FScoreEvent> ScoreEvents;	//TakeScoreEvents 전까지 쌓임
	std::vector<EnemyShip*> Enemies;		//이름 순 (EnemyShip01, 02 …) = Battles.json "Enemies" 순서
	std::vector<std::vector<std::string>> Battles;	//전투마다 적 배 종류 id
	int EnemyCount = 0;					//이번 전투에 나오는 적 수 (앞에서부터). 나머지는 숨김 · AI 끔
	bool bStarted = false;
	bool bEnemyMoveKeyHeld = false;		//오른Shift + / 이전 프레임에 눌려 있었나
	bool bEnemySwitchHeld = false;		//오른Shift + , . 이전 프레임에 눌려 있었나 (누른 순간 한 번만)
	bool bOrbitOn = true;				//로비 카메라 자동 회전 켬/끔 (오른Shift + Y 토글)
	bool bOrbitToggleHeld = false;		//오른Shift + Y 이전 프레임에 눌려 있었나
	ResultRecord Record;				//결과 화면 기록 저장 (결과 화면 들어오면 바로 저장)
	bool bPaused = false;				//설정창 (Esc) : 게임 타이머 멈춤
	bool bEscHeld = false;				//Esc 이전 프레임에 눌려 있었나 (누른 순간 한 번만)
	bool bRestartHeld = false;			//P 이전 프레임에 눌려 있었나 (설정창에서 처음부터 하기)
	float LastDamageTime = -100.0f;		//마지막으로 피격을 센 전투 시각 (초) : 같은 일제사격 여러 발 = 1 번

	//카메라 이동 출발점 (상태 들어갈 때 지금 카메라)
	FCameraPreset CamStart = {};
	float TurnStartYaw = 0, TurnStartPitch = 0;

	void Start();
	void EndBattle();	//시간 끝 : 등급 판정 → 결과 화면
	void UpdateScore();
	void UpdateEnemySwitch();			//오른Shift + , . : 적 배 종류 바꾸기
	void LoadBattles();					//Battles.json → Battles
	void ApplyBattle();					//State.BattleIndex 전투의 적 종류 · 수 입힘

public:
	virtual void Tick() override;

	void SetPhase(EPhase P);		//강제 SET + 그 상태 초기값 (P+숫자 · 자동 진행 · Enter 공통)
	bool OnKey();					//Ship::CannonInput 이 먼저 부름. 처리했으면 true
	bool CanMove() const;			//상태 표 bCanMove (결과 · 귀환 = 배 안 움직임)
	bool CanFire() const;			//상태 표 bCanFire (로비 · 항해 · 전투만)
	bool IsPaused() const { return bPaused; }
	float GetPhaseDuration() const;	//지금 상태 Duration (상태 표). 0 = 시간으로 안 넘어감
	void Restart();				//처음부터 하기 : 처음 켰을 때처럼 (로비 · 전투 1 · 배 · 카메라 처음 자리 · 포탄 · 불 정리), 일시정지 풂
	void SetPaused(bool bPause);	//true = 게임 타이머 멈춤 (DeltaTime 0, TotalTime 고정)
	const KMGameState& GetState() const { return State; }
	const ResultRecord& GetRecord() const { return Record; }

	void OnShot(int Count);						//플레이어가 쏨
	void OnHit(ETeam Shooter, bool bCritical, ShipModel* HitShip, ShipModel* ShooterShip);	//포탄이 배를 맞힘 : 명중 판정이 생기면 CannonBall 이 부름

	//점수가 바뀐 일 → 배 위에 +100 / -50 띄우기 (ScorePopupHud 가 매 프레임 가져감)
	std::vector<FScoreEvent> TakeScoreEvents() { std::vector<FScoreEvent> Out; Out.swap(ScoreEvents); return Out; }
	Ship* GetPlayer() const { return Player; }
	char GetLiveGrade() const;	//전투 중 지금까지 기록으로 낸 등급 'S' ~ 'D' (MIN_SHOTS 발 전 = 0 : 아직 판정 안 함)
};
