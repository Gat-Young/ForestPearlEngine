#pragma once
#include "../GameMode.h"		//ControllerList = GameController 그대로 물려받음
#include "KMGameState.h"
#include "../GameStruct.h"	//FCameraPreset
#include "CannonBall.h"			//ETeam
#include <string>
#include <vector>

class FreeCamPawn;
enum class EGameInputMode { Title, Transition, Gameplay, Result, Menu, FreeCam };

class Ship;
class EnemyShip;
class ShipModel;

//////////////////////////////////////////////////////////////////////////////
//
// KMCannon 규칙 : 상태 진행 · 점수 계산 · 적 배 보임 / AI 켜고 끄기 지시
//
//  - 레벨 JSON "gamemode": "KMGameMode"
//  - World 가 GameMode 를 액터보다 먼저 BeginPlay 함 → 첫 Tick 에서 Start
//  - 적 배 = 레벨에 놓인 EnemyShip_<배 종류> : 각자 처음 자리에서 독립적으로 항해 · 탐색 · 전투 (EnemyShip · EnemyAI)
//    GameMode 는 상태 표대로 보임 · AI 켜고 끄기를 지시하고, 처음부터 할 때 (로비) 처음 자리로 되돌림 (ResetToSpawn)
//
class KMGameMode : public GameMode
{
	KMGameState State;
	FBattleAreaConfig BattleArea;
	Ship* Player = nullptr;
	std::vector<EnemyShip*> Enemies;		//레벨의 모든 적 배 (EnemyShip 자식 전부). Actor 목록 구성이 바뀌면 다시 모음
	struct EnemySpawn
	{
		std::string ClassName, Name;
		FPVector3 Location, Rotation;
		std::string DisplayName;
		bool bSoloZone = false;
	};
	std::vector<EnemySpawn> EnemySpawns;	//레벨에 처음 놓였던 적 (Start 때 기억) : 침몰해서 삭제된 적을 처음부터 할 때 다시 만들기 위해
	unsigned KnownActorListVersion = 0;	//Enemies 를 모을 때의 World Actor 목록 버전 (달라졌으면 Actor 가 생기거나 사라진 것 : 개수가 같아도 알아챔)
	bool bStarted = false;
	bool bTimerFrozen = false;		//디버그 : 전투 타이머 멈춤 (F3)
	bool bMenuOpen = false;
	bool bFreeCam = false;
	FreeCamPawn* FreeCam = nullptr;
	void SetPaused(bool bPause);
	void ClearBattleEffects();

	//카메라 이동 출발점 (상태 들어갈 때 지금 카메라)
	FCameraPreset CamStart = {};
	float TurnStartYaw = 0, TurnStartPitch = 0;

	void Start();
	void EndBattle(EResult Result, EBattleEndReason Reason);
	void UpdateBattleAreaState();
	void ResetBattleAreaState();
	void UpdateScore();
	void RefreshEnemies();				//레벨의 적 배 목록 다시 모음
	void RegisterEnemySpawns();
	void RespawnEnemies();				//삭제된 (침몰한) 적을 처음 자리에 다시 만듦 (로비로 갈 때)
	void UpdateMatch();				//페이즈 · 승패 진행 (일시정지 등으로 중간에 return 함)

public:
	virtual void Tick() override;

	void UpdateLetterbox();
	void SetPhase(EPhase P);
	EGameInputMode GetInputMode() const;		//지금 입력 모드 : Menu 가 열려 있으면 Menu, 아니면 GetBaseInputMode
	EGameInputMode GetBaseInputMode() const;	//Menu 를 빼고 본 입력 모드 (Menu 를 닫으면 돌아갈 모드)
	Ship* GetPlayer() const { return Player; }
	void StartGame();
	void OpenMenu();
	void CloseMenu();
	void EnterFreeCam();
	void RequestExitGame();
	FreeCamPawn* GetFreeCam() const { return FreeCam; }
	bool IsMenuOpen() const { return bMenuOpen; }
	void ToggleTimerFreeze();					//디버그 : 전투 타이머 멈춤 / 진행 전환
	bool IsTimerFrozen() const { return bTimerFrozen; }
	bool CanMove() const;
	bool CanFire() const;
	bool IsPlayUI() const;			//게임 UI (체력 바 · 크로스헤어 · 타이머 · 공격 휠) 를 보이는 상태 : Letterbox 가 다 사라진 항해부터 전투까지 (타이틀 · 시작 연출 · 결과에서는 숨김)
	bool IsPaused() const { return bMenuOpen || bFreeCam; }
	bool IsResultReady() const;
	bool IsSinkingDefeat() const;
	float GetPhaseDuration() const;	//지금 상태 Duration (상태 표). 0 = 시간으로 안 넘어감
	void Restart();				//처음부터 하기 : 처음 켰을 때처럼 (로비 · 전투 1 · 배 · 카메라 처음 자리 · 포탄 · 불 정리), 일시정지 풂
	std::string GetEnemyDisplayName(EnemyShip& Enemy) const;
	const KMGameState& GetState() const { return State; }

	void OnShot(int Count);						//플레이어가 쏨
	void OnHit(ETeam Shooter, bool bCritical);	//포탄이 배를 맞힘 : 명중 판정이 생기면 CannonBall 이 부름
	void ApplyHitDamage(ShipModel* Victim, float Damage);		//맞은 배의 체력을 깎음 (전투 때만) : 플레이어 배 = Ship::Health, 적 배 = EnemyShip::TakeDamage
};
