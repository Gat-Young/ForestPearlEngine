#include "FPLogSystem.h"
#include <Windows.h>
#include <filesystem>
#include <chrono>
#include <ctime>
#include <sstream>
#include <iomanip>
#include <iostream>

namespace
{
	// 표준 출력 스트림의 내용을 Log.txt 와 원래 콘솔 양쪽으로 보내는 버퍼
	// 자체 버퍼를 두지 않으므로 게임이 멈춰도 직전 출력이 남음
	// 콘솔 출력이 멈추는 경우에도 기록이 남도록 파일에 먼저 씀
	class FPNarrowLogBuffer : public std::streambuf
	{
		public :
			FPNarrowLogBuffer(FPLogSystem& InLogSystem, std::streambuf* InConsole)
				: LogSystem(InLogSystem), Console(InConsole) {}

		protected :
			int_type overflow(int_type Value) override
			{
				if (traits_type::eq_int_type(Value, traits_type::eof()))
				{
					return traits_type::not_eof(Value);
				}

				// 숫자는 한 글자씩 들어오므로 매번 flush 하지 않고, 줄이 끝날 때만 flush
				const char Character = traits_type::to_char_type(Value);
				LogSystem.Write(&Character, 1, Character == '\n');
				Console->sputc(Character);

				return Value;
			}

			std::streamsize xsputn(const char* Data, std::streamsize Count) override
			{
				LogSystem.Write(Data, static_cast<size_t>(Count), true);
				Console->sputn(Data, Count);

				// 콘솔 출력이 실패해도 스트림이 fail 상태가 되어 이후 기록이 끊기지 않도록 성공으로 처리
				return Count;
			}

			int sync() override
			{
				LogSystem.Flush();
				Console->pubsync();
				return 0;
			}

		private :
			FPLogSystem& LogSystem;
			std::streambuf* Console;
	};

	// wcout / wcerr 용 버퍼 : 파일에는 narrow 출력과 같은 인코딩(시스템 ANSI 코드 페이지)으로 변환해서 기록
	class FPWideLogBuffer : public std::wstreambuf
	{
		public :
			FPWideLogBuffer(FPLogSystem& InLogSystem, std::wstreambuf* InConsole)
				: LogSystem(InLogSystem), Console(InConsole) {}

		protected :
			int_type overflow(int_type Value) override
			{
				if (traits_type::eq_int_type(Value, traits_type::eof()))
				{
					return traits_type::not_eof(Value);
				}

				const wchar_t Character = traits_type::to_char_type(Value);
				WriteToFile(&Character, 1, Character == L'\n');
				Console->sputc(Character);

				return Value;
			}

			std::streamsize xsputn(const wchar_t* Data, std::streamsize Count) override
			{
				WriteToFile(Data, static_cast<size_t>(Count), true);
				Console->sputn(Data, Count);
				return Count;
			}

			int sync() override
			{
				LogSystem.Flush();
				Console->pubsync();
				return 0;
			}

		private :
			void WriteToFile(const wchar_t* Data, size_t Count, bool bFlush)
			{
				if (Count == 0) return;

				const int Length = WideCharToMultiByte(CP_ACP, 0, Data, static_cast<int>(Count), nullptr, 0, nullptr, nullptr);
				if (Length <= 0) return;

				std::string Converted(static_cast<size_t>(Length), '\0');
				WideCharToMultiByte(CP_ACP, 0, Data, static_cast<int>(Count), &Converted[0], Length, nullptr, nullptr);

				LogSystem.Write(Converted.data(), Converted.size(), bFlush);
			}

		private :
			FPLogSystem& LogSystem;
			std::wstreambuf* Console;
	};
}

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

	RedirectStandardStreams();
}

// 표준 출력 스트림의 버퍼를 교체 (원래 버퍼는 콘솔 출력용으로 계속 사용)
void FPLogSystem::RedirectStandardStreams()
{
	CoutBuffer = std::make_unique<FPNarrowLogBuffer>(*this, std::cout.rdbuf());
	CerrBuffer = std::make_unique<FPNarrowLogBuffer>(*this, std::cerr.rdbuf());
	ClogBuffer = std::make_unique<FPNarrowLogBuffer>(*this, std::clog.rdbuf());
	WcoutBuffer = std::make_unique<FPWideLogBuffer>(*this, std::wcout.rdbuf());
	WcerrBuffer = std::make_unique<FPWideLogBuffer>(*this, std::wcerr.rdbuf());

	std::cout.rdbuf(CoutBuffer.get());
	std::cerr.rdbuf(CerrBuffer.get());
	std::clog.rdbuf(ClogBuffer.get());
	std::wcout.rdbuf(WcoutBuffer.get());
	std::wcerr.rdbuf(WcerrBuffer.get());
}

// Log.txt에 타임스탬프와 함께 한 줄 기록
void FPLogSystem::WriteLog(const std::string& LogText)
{
	std::lock_guard<std::mutex> Lock(LogMutex);

	AppendLocked(LogText.data(), LogText.size());
	AppendLocked("\n", 1);
	LogFile.flush();
}

// Asset Loading Worker Thread 에서도 출력하므로 잠금 상태에서 기록
void FPLogSystem::Write(const char* Data, size_t Count, bool bFlush)
{
	std::lock_guard<std::mutex> Lock(LogMutex);

	AppendLocked(Data, Count);

	// flush 된 내용은 OS 가 보관하므로 프로세스가 강제 종료되어도 파일에 남음
	if (bFlush) LogFile.flush();
}

void FPLogSystem::Flush()
{
	std::lock_guard<std::mutex> Lock(LogMutex);

	LogFile.flush();
}

// 줄 단위로 나눠 기록하면서 각 줄의 첫머리에 타임스탬프를 붙임 (LogMutex 를 잡은 상태에서 호출)
void FPLogSystem::AppendLocked(const char* Data, size_t Count)
{
	if (!LogFile.is_open())
	{
		return;
	}

	size_t Begin = 0;
	while (Begin < Count)
	{
		if (bAtLineStart)
		{
			LogFile << "[" << GetTimeStamp() << "] ";
			bAtLineStart = false;
		}

		size_t End = Begin;
		while (End < Count && Data[End] != '\n') ++End;

		if (End < Count)
		{
			++End;
			bAtLineStart = true;
		}

		LogFile.write(Data + Begin, static_cast<std::streamsize>(End - Begin));
		Begin = End;
	}
}
