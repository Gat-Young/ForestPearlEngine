#pragma once

enum class EPhase  { PreLobby, Lobby, LobbyToSail, Sail, SailToBattle, Battle, Result, ResultToLobby, COUNT };	//P+0 ~ P+7 (번호 = 순서)
//카메라가 다음 자리로 이동하는 사이 상태 (XToY). 새 이동 상태가 생기면 여기만 추가
inline bool IsTransition(EPhase P)
{
	return P == EPhase::LobbyToSail || P == EPhase::SailToBattle || P == EPhase::ResultToLobby;
}

//화면 · 기록에 보이는 등급 이름 : S A B C D → 수 우 미 양 가 (안에서는 글자 그대로 씀)
inline const wchar_t* GradeText(char G)
{
	switch (G) { case 'S': return L"수"; case 'A': return L"우"; case 'B': return L"미"; case 'C': return L"양"; case 'D': return L"가"; }
	return L"-";	//0 = 판정 없음 (P+6 로 바로 옴)
}

enum class EResult { None, Win, Lose, Draw };

//게임 전체 현황 : UI 는 읽기만, 쓰는 곳은 KMGameMode 하나
struct KMGameState
{
	EPhase  Phase = EPhase::Lobby;
	float   PhaseTime = 0;			//이 상태에 들어온 뒤 (초)
	float   BattleTimeLeft = 0;		//전투 남은 시간 (화면 위 타이머)
	EResult Result = EResult::None;	//배경음 (_Win · _Lose) 용 : 등급에서 정함 (화면엔 등급만)
	char    Grade = 0;				//결과 등급 'S' · 'A' · 'B' · 'C' · 'D' (0 = 없음 : P+6 로 바로 옴)
	bool    bBattleEnded = false;	//전투가 끝나서 결과로 왔나 (EndBattle). P+6 로 바로 온 결과 = false → 기록 저장 안 함
	int     BattleIndex = 0;		//지금 전투 = Battles.json 의 몇 번째 (0 부터). P+8 = 다음
	int     BattleCount = 0;		//Battles.json 전투 수 (0 = 파일 없음 → 레벨 그대로)
};

//플레이어 기록 (Ship 이 가짐) : 세고 점수 매기는 건 KMGameMode
struct KMPlayerState
{
	int Shots = 0;			//쏜 포탄 수
	int Hits = 0;			//맞힌 수 (크리티컬 포함)
	int CriticalHits = 0;	//그중 크리티컬
	int Damaged = 0;		//피격 수 = 맞은 일제사격 수 (몇 발이 맞든 한 번에 1) → 등급
	int DamagedBalls = 0;	//내 배에 맞은 적 포탄 수 → 점수 감점
	int Score = 0;			//GameMode 가 계산해서 씀 → 결과 화면
};
