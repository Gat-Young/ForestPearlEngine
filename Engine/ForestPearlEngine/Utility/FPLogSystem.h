#pragma once
#include <string>
#include <fstream>
#include <mutex>

// Engine 전역에서 사용하는 파일 로그 기록용 SingleTone
// exe와 동일한 경로에 Log.txt 파일을 만들고, WriteLog() 호출마다 한 줄씩 기록한다
class FPLogSystem
{
	public :
		static FPLogSystem& Get()
		{
			static FPLogSystem Instance;
			return Instance;
		}

		void WriteLog(const std::string& LogText);

	private :
		FPLogSystem();
		~FPLogSystem();
		FPLogSystem(const FPLogSystem&) = delete;
		FPLogSystem& operator=(const FPLogSystem&) = delete;

		static std::string GetExecutableDirectory();
		static std::string GetTimeStamp();

	private :
		std::ofstream LogFile;
		std::mutex LogMutex;
};
