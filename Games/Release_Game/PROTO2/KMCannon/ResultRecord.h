#pragma once
#include <string>
#include <vector>
#include "KMGameState.h"

// 입력 장치와 독립적인 기록 저장 및 조회
class ResultRecord
{
public:
	bool Save(const KMGameState& State, const KMPlayerState& Player);
	void LoadRanking();
	void SetNumber(const std::wstring& Value) { Number = Value; }
	const std::wstring& GetNotice() const { return Message; }
	const std::vector<std::wstring>& GetRanking() const { return Ranking; }
	static const int RANK_MAX = 10;

private:
	std::vector<std::wstring> Ranking;
	std::wstring Number;
	std::wstring Message;
};
