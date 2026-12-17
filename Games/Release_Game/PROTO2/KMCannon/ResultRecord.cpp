#include "ResultRecord.h"
#include <Windows.h>
#include <algorithm>
#include <ctime>
#include <filesystem>
#include <fstream>

namespace
{
	const size_t NUMBER_MAX = 12;	//번호 최대 자리 수

	std::string ToUtf8(const std::wstring& W)
	{
		int n = WideCharToMultiByte(CP_UTF8, 0, W.c_str(), (int)W.size(), nullptr, 0, nullptr, nullptr);
		std::string Out(n, '\0');
		WideCharToMultiByte(CP_UTF8, 0, W.c_str(), (int)W.size(), &Out[0], n, nullptr, nullptr);
		return Out;
	}

	std::wstring FromUtf8(const std::string& S)
	{
		int n = MultiByteToWideChar(CP_UTF8, 0, S.c_str(), (int)S.size(), nullptr, 0);
		std::wstring Out(n, L'\0');
		MultiByteToWideChar(CP_UTF8, 0, S.c_str(), (int)S.size(), &Out[0], n);
		return Out;
	}

	//ForestPearlEngine/Saved/KM_Records.csv (x64/Debug(Release)/Runner.exe 기준 두 단계 위)
	std::filesystem::path RecordFile()
	{
		wchar_t Exe[MAX_PATH] = {};
		GetModuleFileNameW(nullptr, Exe, MAX_PATH);
		return std::filesystem::path(Exe).parent_path().parent_path().parent_path() / "Saved" / "KM_Records.csv";
	}
}

bool ResultRecord::Pressed(int Key)
{
	bool bNow = (GetAsyncKeyState(Key) & 0x8000) != 0;
	bool bDown = bNow && !Held[Key];
	Held[Key] = bNow;
	return bDown;
}

void ResultRecord::Update(const KMGameState& State, const KMPlayerState& Player)
{
	//키 상태는 매 프레임 갱신 (결과 화면 들어오기 전에 누르고 있던 키가 바로 눌린 걸로 안 잡히게)
	bool bR = Pressed('R'), bL = Pressed('L'), bEnter = Pressed(VK_RETURN), bEsc = Pressed(VK_ESCAPE), bBack = Pressed(VK_BACK);
	int Digit = -1;
	for (int i = 0; i < 10; i++)
	{
		bool bTop = Pressed('0' + i), bPad = Pressed(VK_NUMPAD0 + i);	//둘 다 불러서 둘 다 갱신
		if (bTop || bPad) Digit = i;
	}
	if (bWaitEnterUp && !Held[VK_RETURN]) bWaitEnterUp = false;

	if (State.Phase != EPhase::Result)	//결과 화면을 벗어나면 정리
	{
		bOpen = false;
		bRanking = false;
		bSaved = false;
		Message.clear();
		return;
	}

	if (bRanking)	//랭킹 보는 중 : L · Esc 로 닫기만
	{
		if (bL || bEsc) bRanking = false;
		return;
	}

	if (!bOpen)
	{
		if (bL) { LoadRanking(); bRanking = true; Message.clear(); return; }
		if (bR && bSaved) Message = L"이번 결과는 이미 저장했습니다";
		else if (bR) { bOpen = true; Number.clear(); Message.clear(); }
		return;
	}

	if (Digit >= 0 && Number.size() < NUMBER_MAX) Number += (wchar_t)(L'0' + Digit);
	if (bBack && !Number.empty()) Number.pop_back();
	if (bEsc) { bOpen = false; Message = L"저장 취소"; return; }
	if (!bEnter) return;

	if (Number.empty()) { Message = L"번호를 입력하세요"; return; }
	bOpen = false;
	bWaitEnterUp = true;
	bSaved = Save(State, Player);
	if (!bSaved) Message = L"저장 실패 : Saved 폴더에 쓸 수 없음";
}

bool ResultRecord::Save(const KMGameState& State, const KMPlayerState& Player)
{
	namespace fs = std::filesystem;
	fs::path File = RecordFile();
	std::error_code ec;
	fs::create_directories(File.parent_path(), ec);
	bool bNew = !fs::exists(File, ec);

	std::ofstream Out(File, std::ios::app | std::ios::binary);
	if (!Out) return false;
	if (bNew) Out << "\xEF\xBB\xBF" << ToUtf8(L"저장시각,번호,전투,결과,점수,발사,명중,크리티컬,명중률,맞은수") << "\r\n";	//BOM = 엑셀이 한글을 바로 읽음

	static const wchar_t* RESULT_NAME[] = { L"없음", L"승리", L"패배", L"무승부" };
	std::time_t t = std::time(nullptr);
	std::tm Local{};
	localtime_s(&Local, &t);
	wchar_t When[32];
	wcsftime(When, 32, L"%Y-%m-%d %H:%M:%S", &Local);
	float Acc = (Player.Shots > 0) ? 100.0f * Player.Hits / Player.Shots : 0.0f;

	wchar_t Line[256];
	swprintf_s(Line, L"%s,%s,-,%s,%d,%d,%d,%d,%.0f%%,%d", When, Number.c_str(), RESULT_NAME[(int)State.Result],
		Player.Score, Player.Shots, Player.Hits, Player.CriticalHits, Acc, Player.Damaged);
	Out << ToUtf8(Line) << "\r\n";
	if (!Out) return false;

	Message = L"저장됨 : " + File.wstring();
	return true;
}

void ResultRecord::LoadRanking()
{
	//저장 열 순서 : 저장시각,번호,전투,결과,점수,... (새 열은 뒤에만 붙임 → 예전 줄도 그대로 읽힘. 전투 열은 이제 쓰지 않아 "-" 로 채움 : 예전 기록 파일의 열 위치를 유지)
	struct Row { int Score; std::wstring When, Number, Result; };
	std::vector<Row> Rows;
	std::ifstream In(RecordFile(), std::ios::binary);
	std::string Line;
	bool bHeader = true;
	while (std::getline(In, Line))
	{
		if (bHeader) { bHeader = false; continue; }	//첫 줄 = 제목 (BOM 포함)
		if (!Line.empty() && Line.back() == '\r') Line.pop_back();
		std::vector<std::wstring> F;
		std::wstring W = FromUtf8(Line);
		size_t a = 0, b;
		while ((b = W.find(L',', a)) != std::wstring::npos) { F.push_back(W.substr(a, b - a)); a = b + 1; }
		F.push_back(W.substr(a));
		if (F.size() < 5) continue;		//깨진 줄 건너뜀
		Rows.push_back({ _wtoi(F[4].c_str()), F[0], F[1], F[3] });
	}
	//점수 높은 순, 같으면 먼저 저장한 기록이 위 (stable)
	std::stable_sort(Rows.begin(), Rows.end(), [](const Row& A, const Row& B) { return A.Score > B.Score; });

	Ranking.clear();
	for (size_t i = 0; i < Rows.size() && i < RANK_MAX; i++)
	{
		wchar_t Buf[160];
		swprintf_s(Buf, L"%2d위   번호 %-12s   점수 %6d   %s   %s", (int)i + 1, Rows[i].Number.c_str(), Rows[i].Score, Rows[i].Result.c_str(), Rows[i].When.c_str());
		Ranking.push_back(Buf);
	}
	if (Ranking.empty()) Ranking.push_back(L"저장된 기록이 없습니다");
}
