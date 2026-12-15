#pragma once
#include <string>
#include "KMGameState.h"

//결과 화면 기록 저장 : R → 번호 입력 (숫자 · Backspace) → Enter 저장 / Esc 취소
//  저장 = ForestPearlEngine/Saved/KM_Records.csv 에 한 줄 추가 (엑셀로 열림). 결과 한 번에 한 번만
//  KMGameMode 가 멤버로 들고 Tick 에서 Update, KMHud 가 읽어서 그림
class ResultRecord
{
public:
	void Update(const KMGameState& State, const KMPlayerState& Player);	//매 프레임 : 결과 화면일 때만 키 받음
	bool IsOpen() const { return bOpen; }
	bool IsSaved() const { return bSaved; }
	bool OwnsKeys() const { return bOpen || bWaitEnterUp; }	//true = Enter 를 이쪽이 씀 (결과 → 로비 안 넘어감)
	const std::wstring& GetNumber() const { return Number; }
	const std::wstring& GetNotice() const { return Message; }

private:
	bool Pressed(int Key);			//누른 순간 한 번
	bool Save(const KMGameState& State, const KMPlayerState& Player);

	bool bOpen = false;				//번호 입력 중
	bool bSaved = false;			//이번 결과를 이미 저장했나 (결과 화면을 나가면 false)
	bool bWaitEnterUp = false;		//저장한 Enter 를 뗄 때까지 (같은 Enter 로 로비로 넘어가지 않게)
	std::wstring Number;			//입력한 번호
	std::wstring Message;			//저장됨 · 실패 · 안내
	bool Held[256] = {};			//이전 프레임에 눌려 있었나
};
