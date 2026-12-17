#pragma once

enum class EPhase  { Lobby, LobbyToSail, Sail, SailToBattle, Battle, Result, ResultToLobby, COUNT };	//P+1 ~ P+7

enum class EResult { None, Win, Lose, Draw };

enum class EBattleAreaState { Safe, Warning, OutOfBounds, Defeated };
enum class EBattleEndReason { None, AllEnemiesDefeated, PlayerDestroyed, TimeExpired, OutOfBounds };

//게임 전체 현황 : UI 는 읽기만, 쓰는 곳은 KMGameMode 하나
struct KMGameState
{
	EPhase  Phase = EPhase::Lobby;
	float   PhaseTime = 0;			//이 상태에 들어온 뒤 (초)
	float   BattleTimeLeft = 0;		//전투 남은 시간 (화면 위 타이머)
	int     DefeatedShips = 0;
	EResult Result = EResult::None;
	EBattleEndReason EndReason = EBattleEndReason::None;
	EBattleAreaState BattleAreaState = EBattleAreaState::Safe;
	float BattleAreaDistance = 0.0f;
	float BoundaryRemaining = 5500.0f;
	float BoundaryDangerRatio = 0.0f;
};

//플레이어 기록 (Ship 이 가짐) : 세고 점수 매기는 건 KMGameMode
struct KMPlayerState
{
	int Shots = 0;			//쏜 포탄 수
	int Hits = 0;			//맞힌 수 (크리티컬 포함)
	int CriticalHits = 0;	//그중 크리티컬
	int Damaged = 0;		//맞은 수 (적 포탄이 내 배에 명중)
	int Score = 0;			//GameMode 가 계산해서 씀 → 결과 화면
};
