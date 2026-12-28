#pragma once
#include <string>
#include <fstream>
#include <memory>
#include <mutex>
#include <streambuf>

// Engine 전역에서 사용하는 파일 로그 기록용 SingleTone
// exe와 동일한 경로에 Log.txt 파일을 만들고, 처음 생성될 때 std::cout / cerr / clog / wcout / wcerr 를 연결한다
// 이후의 표준 스트림 출력은 콘솔과 Log.txt 에 함께 남는다
class FPLogSystem
{
	public :
		static FPLogSystem& Get()
		{
			// 일부러 해제하지 않음 : 프로그램 종료 중(static 객체 소멸)의 출력까지 기록해야 함
			static FPLogSystem* Instance = new FPLogSystem();
			return *Instance;
		}

		// 콘솔에는 출력하지 않고 Log.txt 에만 한 줄 기록
		void WriteLog(const std::string& LogText);

		// 받은 내용을 그대로 기록 (줄이 시작될 때마다 타임스탬프를 붙임)
		void Write(const char* Data, size_t Count, bool bFlush);

		// 버퍼에 남은 내용을 OS 로 넘김
		void Flush();

	private :
		FPLogSystem();
		~FPLogSystem() = delete;
		FPLogSystem(const FPLogSystem&) = delete;
		FPLogSystem& operator=(const FPLogSystem&) = delete;

		void RedirectStandardStreams();
		void AppendLocked(const char* Data, size_t Count);

		static std::string GetExecutableDirectory();
		static std::string GetTimeStamp();

	private :
		std::ofstream LogFile;
		std::mutex LogMutex;
		bool bAtLineStart = true;

		std::unique_ptr<std::streambuf> CoutBuffer;
		std::unique_ptr<std::streambuf> CerrBuffer;
		std::unique_ptr<std::streambuf> ClogBuffer;
		std::unique_ptr<std::wstreambuf> WcoutBuffer;
		std::unique_ptr<std::wstreambuf> WcerrBuffer;
};
