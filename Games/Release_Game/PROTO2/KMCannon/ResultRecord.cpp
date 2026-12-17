#include "ResultRecord.h"
#include <Windows.h>
#include <algorithm>
#include <ctime>
#include <filesystem>
#include <fstream>

namespace
{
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

	//Runner.exe 가 있는 폴더/Saved/KM_Records.csv (Release 폴더만 옮겨도 기록이 같이 따라감)
	std::filesystem::path RecordFile()
	{
		wchar_t Exe[MAX_PATH] = {};
		GetModuleFileNameW(nullptr, Exe, MAX_PATH);
		return std::filesystem::path(Exe).parent_path() / "Saved" / "KM_Records.csv";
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
	bool bL = Pressed('L'), bEsc = Pressed(VK_ESCAPE);
	bEnterUsed = false;

	if (State.Phase != EPhase::Result)	//결과 화면을 벗어나면 정리
	{
		bRanking = false;
		bSaved = false;
		bLoaded = false;
		Message.clear();
		Number.clear();
		bNumberSaved = false;
		UpdateNumberInput();	//키 상태만 갱신 (결과 화면 밖에서 누른 숫자가 들어오자마자 입력되지 않게)
		Number.clear();
		return;
	}

	if (!bLoaded)	//결과 화면 들어온 첫 프레임 : 전투가 끝나서 왔으면 바로 저장 (한 번만) → 기록 읽기 (방금 기록이 1위일 수 있음)
	{
		bLoaded = true;
		if (!State.bBattleEnded) Message = L"전투를 끝내고 온 결과가 아니라 저장하지 않음";
		else if (!(bSaved = Save(State, Player))) Message = L"저장 실패 : 실행 파일 옆 Saved 폴더에 쓸 수 없음";
		LoadRanking();
	}

	if (bRanking)	//랭킹 보는 중 : L · Esc 로 닫기만
	{
		if (bL || bEsc) bRanking = false;
		return;
	}

	if (bL) { LoadRanking(); bRanking = true; Message.clear(); }
	if (bSaved) UpdateNumberInput();	//저장된 기록이 있을 때만 번호를 붙일 수 있음
}

void ResultRecord::UpdateNumberInput()
{
	//숫자 : 위쪽 숫자 키 · 숫자 패드 둘 다 (둘 다 불러서 키 상태를 둘 다 갱신)
	for (int i = 0; i < 10; i++)
	{
		bool bTop = Pressed('0' + i), bPad = Pressed(VK_NUMPAD0 + i);
		if ((bTop || bPad) && (int)Number.size() < NUMBER_MAX) { Number += (wchar_t)(L'0' + i); bNumberSaved = false; }
	}
	if (Pressed(VK_BACK) && !Number.empty()) { Number.pop_back(); bNumberSaved = false; }

	//Enter : 번호가 있고 아직 안 넣었으면 저장 (이 Enter 로는 로비로 안 감 = OwnsKeys)
	if (Pressed(VK_RETURN) && !Number.empty() && !bNumberSaved)
	{
		bEnterUsed = true;
		bNumberSaved = SaveNumber();
		Message = bNumberSaved ? L"번호 저장됨" : L"번호 저장 실패";
		if (bNumberSaved) LoadRanking();
	}
}

bool ResultRecord::SaveNumber()
{
	//파일 전체를 읽어 저장 시각이 SavedWhen 인 마지막 줄의 2 번째 열 (번호) 만 바꿔 다시 씀
	std::ifstream In(RecordFile(), std::ios::binary);
	if (!In) return false;
	std::vector<std::string> Lines;
	std::string L;
	while (std::getline(In, L)) { if (!L.empty() && L.back() == '\r') L.pop_back(); Lines.push_back(L); }
	In.close();

	std::string Key = ToUtf8(SavedWhen) + ",";
	for (int i = (int)Lines.size() - 1; i >= 1; i--)	//0 = 제목 줄
	{
		if (Lines[i].compare(0, Key.size(), Key) != 0) continue;
		size_t End = Lines[i].find(',', Key.size());	//번호 열 끝
		if (End == std::string::npos) return false;
		Lines[i] = Key + ToUtf8(Number) + Lines[i].substr(End);

		std::ofstream Out(RecordFile(), std::ios::binary | std::ios::trunc);
		if (!Out) return false;
		for (const std::string& Line : Lines) Out << Line << "\r\n";
		return (bool)Out;
	}
	return false;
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
	if (bNew) Out << "\xEF\xBB\xBF" << ToUtf8(L"저장시각,번호,전투,등급,점수,발사,명중,크리티컬,명중률,맞은수") << "\r\n";	//BOM = 엑셀이 한글을 바로 읽음

	const wchar_t* Grade = GradeText(State.Grade);	//4 번째 열 = 등급 수 우 미 양 가 (예전 줄은 S A … · 승리 · 무승부 글자 그대로)
	std::time_t t = std::time(nullptr);
	std::tm Local{};
	localtime_s(&Local, &t);
	wchar_t When[32];
	wcsftime(When, 32, L"%Y-%m-%d %H:%M:%S", &Local);
	float Acc = (Player.Shots > 0) ? 100.0f * Player.Hits / Player.Shots : 0.0f;

	wchar_t Line[256];
	//번호 열은 처음엔 빈칸 → 결과 화면에서 번호를 입력하고 Enter 하면 SaveNumber 가 이 줄에 채움 (저장 시각으로 찾음)
	SavedWhen = When;
	swprintf_s(Line,L"%s,,%d,%s,%d,%d,%d,%d,%.0f%%,%d", When, State.BattleIndex + 1, Grade,
		Player.Score, Player.Shots, Player.Hits, Player.CriticalHits, Acc, Player.Damaged);
	Out << ToUtf8(Line) << "\r\n";
	if (!Out) return false;

	Message = L"저장됨 : " + File.wstring();
	return true;
}

void ResultRecord::LoadRanking()
{
	//저장 열 순서 : 저장시각,번호,전투,결과,점수,... (새 열은 뒤에만 붙임 → 예전 줄도 그대로 읽힘)
	struct Row { int Score; std::vector<std::wstring> F; };	//F = 그 줄의 열 전부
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
		F.resize(10);					//뒤 열이 없는 예전 줄 = 빈칸
		Rows.push_back({ _wtoi(F[4].c_str()), F });
	}
	//점수 높은 순, 같으면 먼저 저장한 기록이 위 (stable)
	std::stable_sort(Rows.begin(), Rows.end(), [](const Row& A, const Row& B) { return A.Score > B.Score; });

	Ranking.clear();
	Best.clear();
	if (!Rows.empty())
	{
		const std::vector<std::wstring>& F = Rows[0].F;
		wchar_t Buf[256];
		swprintf_s(Buf, L"최고 기록   점수 %d   %s   번호 %s   전투 %s   발사 %s   명중 %s   크리티컬 %s   명중률 %s   맞은 수 %s   %s",
			Rows[0].Score, F[3].c_str(), F[1].empty() ? L"-" : F[1].c_str(), F[2].c_str(), F[5].c_str(), F[6].c_str(), F[7].c_str(), F[8].c_str(), F[9].c_str(), F[0].c_str());
		Best = Buf;
	}
	for (size_t i = 0; i < Rows.size() && i < RANK_MAX; i++)
	{
		wchar_t Buf[160];
		swprintf_s(Buf, L"%2d위   점수 %6d   %s   번호 %s   %s", (int)i + 1, Rows[i].Score, Rows[i].F[3].c_str(), Rows[i].F[1].empty() ? L"-" : Rows[i].F[1].c_str(), Rows[i].F[0].c_str());
		Ranking.push_back(Buf);
	}
	if (Ranking.empty()) Ranking.push_back(L"저장된 기록이 없습니다");
}
