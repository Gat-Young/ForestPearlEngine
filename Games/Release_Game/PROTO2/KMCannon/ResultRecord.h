#pragma once
#include <string>
#include <vector>
#include "KMGameState.h"

//결과 화면 기록 저장 : R = 바로 저장 (번호 입력 없음)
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
	const std::vector<std::wstring>& GetRanking() const { return Ranking; }	//화면에 그릴 줄 (1위부터)
	const std::wstring& GetBest() const { return Best; }	//저장된 1위 한 줄 (기록 없으면 빈 글자 = 안 띄움)

	static const int RANK_MAX = 10;	//랭킹에 보여줄 줄 수

private:
	bool Pressed(int Key);			//누른 순간 한 번
	bool Save(const KMGameState& State, const KMPlayerState& Player);
	void LoadRanking();				//CSV → Ranking

	bool bRanking = false;			//랭킹 보는 중
	std::vector<std::wstring> Ranking;
	std::wstring Best;				//1위 줄 : 결과 화면 들어올 때 · 저장 뒤에 다시 읽음
	bool bLoaded = false;			//이번 결과 화면에서 기록을 읽었나

	bool bSaved = false;			//이번 결과를 이미 저장했나 (결과 화면을 나가면 false)
	std::wstring Message;			//저장됨 · 실패 · 안내
	bool Held[256] = {};			//이전 프레임에 눌려 있었나
};
