#include "FPLogSystem.h"
#include <Windows.h>
#include <filesystem>
#include <chrono>
#include <ctime>
#include <sstream>
#include <iomanip>

// exe가 위치한 폴더를 찾는다 (실패 시 현재 작업 디렉터리로 대체)
std::string FPLogSystem::GetExecutableDirectory()
{
	wchar_t Buffer[MAX_PATH] = {};
	const DWORD Length = GetModuleFileNameW(nullptr, Buffer, MAX_PATH);

	const std::filesystem::path ExePath = (Length == 0 || Length == MAX_PATH)
		? std::filesystem::current_path()
		: std::filesystem::path(Buffer);

	return ExePath.parent_path().string();
}

// 로그 한 줄 앞에 붙는 "YYYY-MM-DD HH:MM:SS" 타임스탬프 생성
std::string FPLogSystem::GetTimeStamp()
{
	const std::chrono::system_clock::time_point Now = std::chrono::system_clock::now();
	const std::time_t NowTime = std::chrono::system_clock::to_time_t(Now);

	std::tm LocalTime = {};
	localtime_s(&LocalTime, &NowTime);

	std::ostringstream Oss;
	Oss << std::put_time(&LocalTime, "%Y-%m-%d %H:%M:%S");

	return Oss.str();
}

// exe와 같은 경로에 Log.txt를 생성(매 실행마다 새로 덮어씀)
FPLogSystem::FPLogSystem()
{
	const std::string LogFilePath = GetExecutableDirectory() + "\\Log.txt";
	LogFile.open(LogFilePath, std::ios::out | std::ios::trunc);
}

FPLogSystem::~FPLogSystem()
{
	if (LogFile.is_open())
	{
		LogFile.close();
	}
}

// Log.txt에 타임스탬프와 함께 한 줄 기록
void FPLogSystem::WriteLog(const std::string& LogText)
{
	std::lock_guard<std::mutex> Lock(LogMutex);

	if (!LogFile.is_open())
	{
		return;
	}

	LogFile << "[" << GetTimeStamp() << "] " << LogText << "\n";
	LogFile.flush();
}
