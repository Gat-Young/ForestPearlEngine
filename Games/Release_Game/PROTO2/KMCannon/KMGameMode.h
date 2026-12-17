#pragma once
#include "../GameMode.h"		//ControllerList = GameController 그대로 물려받음
#include "KMGameState.h"
#include "../GameStruct.h"	//FCameraPreset
#include "CannonBall.h"			//ETeam
#include "ResultRecord.h"
#include <string>
#include <vector>

class Ship;
class EnemyShip;
class ShipModel;

//////////////////////////////////////////////////////////////////////////////
//
// KMCannon 규칙 : 상태 진행 · 점수 계산 · 적 배 보임 / AI 켜고 끄기 지시
//
//  - 레벨 JSON "gamemode": "KMGameMode"
//  - World 가 GameMode 를 액터보다 먼저 BeginPlay 함 → 첫 Tick 에서 Start
//  - P + 1 ~ 7 = 그 상태로 강제 SET (초기값으로). Enter = 로비 → 시작, 결과 → 로비로
//  - 적 배 = 레벨에 놓인 EnemyShip_<배 종류> : 각자 처음 자리에서 독립적으로 항해 · 탐색 · 전투 (EnemyShip · EnemyAI)
//    GameMode 는 상태 표대로 보임 · AI 켜고 끄기를 지시하고, 처음부터 할 때 (로비) 처음 자리로 되돌림 (ResetToSpawn)
//
class KMGameMode : public GameMode
{
	KMGameState State;
	Ship* Player = nullptr;
	std::vector<EnemyShip*> Enemies;		//레벨의 모든 적 배 (EnemyShip 자식 전부). Actor 수가 바뀌면 다시 모음
	struct EnemySpawn { std::string ClassName, Name; FPVector3 Location, Rotation; };
	std::vector<EnemySpawn> EnemySpawns;	//레벨에 처음 놓였던 적 (Start 때 기억) : 침몰해서 삭제된 적을 처음부터 할 때 다시 만들기 위해
	size_t KnownActorCount = 0;			//Enemies 를 모을 때의 World Actor 수 (달라졌으면 적이 생기거나 사라진 것)
	bool bStarted = false;
	bool bOrbitOn = true;				//로비 카메라 자동 회전 켬/끔 (오른Shift + Y 토글)
	bool bOrbitToggleHeld = false;		//오른Shift + Y 이전 프레임에 눌려 있었나
#ifdef _DEBUG
	bool bEnemyDebugHeld = false;		//오른Shift + N 이전 프레임에 눌려 있었나 (적 AI 영역 원 표시 켬/끔, Debug 빌드만)
#endif
	ResultRecord Record;				//결과 화면 기록 저장 (R → 번호 입력 → Enter)
	bool bPaused = false;				//설정창 (Esc) : 게임 타이머 멈춤
	bool bEscHeld = false;				//Esc 이전 프레임에 눌려 있었나 (누른 순간 한 번만)
	bool bRestartHeld = false;			//P 이전 프레임에 눌려 있었나 (설정창에서 처음부터 하기)
	bool bEnterHeld = false;
	bool bBlockEnterStart = false;		//결과 → 타이틀 복귀에 쓴 Enter 가 눌려 있는 동안 게임 시작을 막음 (뗄 때 풀림)

	//카메라 이동 출발점 (상태 들어갈 때 지금 카메라)
	FCameraPreset CamStart = {};
	float TurnStartYaw = 0, TurnStartPitch = 0;

	void Start();
	void EndBattle(EResult R);
	void UpdateScore();
	void RefreshEnemies();				//레벨의 적 배 목록 다시 모음
	void RespawnEnemies();				//삭제된 (침몰한) 적을 처음 자리에 다시 만듦 (로비로 갈 때)

public:
	virtual void Tick() override;

	void UpdateLetterbox();			//Letterbox 두께 : 로비에서만 켜짐, 시작(P+2) 동안 타이틀 이미지가 사라지는 것과 똑같이 줄어 사라짐
	void SetPhase(EPhase P);		//강제 SET + 그 상태 초기값 (P+숫자 · 자동 진행 · Enter 공통)
	bool OnKey();					//Ship::CannonInput 이 먼저 부름. 처리했으면 true
	bool CanMove() const;			//상태 표 bCanMove (결과 · 귀환 = 배 안 움직임)
	bool CanFire() const;			//상태 표 bCanFire (로비 · 항해 · 전투만)
	bool IsPlayUI() const;			//게임 UI (체력 바 · 크로스헤어 · 타이머 · 공격 휠) 를 보이는 상태 : Letterbox 가 다 사라진 항해부터 전투까지 (타이틀 · 시작 연출 · 결과에서는 숨김)
	bool IsPaused() const { return bPaused; }
	bool IsResultReady() const;
	float GetPhaseDuration() const;	//지금 상태 Duration (상태 표). 0 = 시간으로 안 넘어감
	void Restart();				//처음부터 하기 : 처음 켰을 때처럼 (로비 · 전투 1 · 배 · 카메라 처음 자리 · 포탄 · 불 정리), 일시정지 풂
	void SetPaused(bool bPause);	//true = 게임 타이머 멈춤 (DeltaTime 0, TotalTime 고정)
	const KMGameState& GetState() const { return State; }
	const ResultRecord& GetRecord() const { return Record; }

	void OnShot(int Count);						//플레이어가 쏨
	void OnHit(ETeam Shooter, bool bCritical);	//포탄이 배를 맞힘 : 명중 판정이 생기면 CannonBall 이 부름
	void ApplyHitDamage(ShipModel* Victim);		//맞은 배의 체력을 깎음 (전투 때만) : 플레이어 배 = Ship::Health, 적 배 = EnemyShip::TakeDamage
};
