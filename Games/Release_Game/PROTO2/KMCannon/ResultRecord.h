#pragma once
#include <string>
#include <vector>
#include "KMGameState.h"

//결과 화면 기록 저장 : 전투가 끝나서 결과 화면에 들어오면 바로 저장 (한 번만). P+6 로 바로 오면 저장 안 함
//  저장 = ForestPearlEngine/Saved/KM_Records.csv 에 한 줄 추가 (엑셀로 열림). 결과 한 번에 한 번만
//  L = 랭킹 (CSV 를 읽어 점수 순 1 ~ RANK_MAX 위) / L · Esc 닫기
//  KMGameMode 가 멤버로 들고 Tick 에서 Update, KMHud 가 읽어서 그림
class ResultRecord
{
public:
	void Update(const KMGameState& State, const KMPlayerState& Player);	//매 프레임 : 결과 화면일 때만 키 받음
	bool IsSaved() const { return bSaved; }
	const std::wstring& GetNotice() const { return Message; }
	bool IsRankingOpen() const { return bRanking; }
	//랭킹 한 줄 : 숫자 시트로 그리는 값만 (글자는 0 ~ 9 - : % . 공백)
	struct RankRow
	{
		int Score = 0;
		char Grade = 0;			//'S' ~ 'D' (예전 승리 · 무승부 줄 = 0)
		std::string Number;		//참가 번호 (없으면 빈칸)
		std::string Acc;		//명중률 "53%"
		std::string When;		//저장 시각 "2026-12-18 04:35:40"
	};
	const std::vector<RankRow>& GetRows() const { return Rows; }	//점수 순 1위부터 최대 RANK_MAX 줄 (비었으면 기록 없음)
	const std::wstring& GetNumber() const { return Number; }	//입력 중인 참가 번호
	bool IsNumberSaved() const { return bNumberSaved; }
	bool IsNewBest() const;	//이번 결과가 저장됐고 그게 1위 (기록 없던 첫판 포함, 같은 점수면 먼저 세운 기록이 1위라 아님)
	bool OwnsKeys() const { return (!Number.empty() && !bNumberSaved) || bEnterUsed; }	//true = Enter 를 번호 저장이 씀 (로비로 안 감)

	static const int RANK_MAX = 10;	//랭킹에 보여줄 줄 수
	static const int NUMBER_MAX = 8;	//참가 번호 자릿수

private:
	bool Pressed(int Key);			//누른 순간 한 번
	bool Save(const KMGameState& State, const KMPlayerState& Player);
	void LoadRanking();				//CSV → Ranking
	bool SaveNumber();				//방금 저장한 줄 (SavedWhen) 의 번호 열만 Number 로 바꿔 파일 다시 씀
	void UpdateNumberInput();		//숫자 · Backspace · Enter

	bool bRanking = false;			//랭킹 보는 중
	std::vector<RankRow> Rows;		//결과 화면 들어올 때 · 번호 저장 뒤에 다시 읽음
	bool bLoaded = false;			//이번 결과 화면에서 기록을 읽었나

	bool bSaved = false;			//이번 결과를 이미 저장했나 (결과 화면을 나가면 false)
	std::wstring SavedWhen;			//방금 저장한 줄의 저장 시각 (= 그 줄 찾는 열쇠)
	std::wstring Number;			//입력 중인 참가 번호 (숫자만, 최대 NUMBER_MAX)
	bool bNumberSaved = false;		//지금 Number 를 파일에 넣었나 (숫자를 고치면 false)
	bool bEnterUsed = false;		//이번 프레임 Enter 를 번호 저장에 씀 → 같은 프레임에 로비로 안 넘어가게
	std::wstring Message;			//저장됨 · 실패 · 안내
	bool Held[256] = {};			//이전 프레임에 눌려 있었나
};
