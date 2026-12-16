#pragma once
#include <chrono>
#include <mutex>
#include <string>
#include <unordered_map>

// Engine과 연결되지 않은 독립적인 SingleTone 프로파일링 타이머
class FPSystemTimer
{
	public :
		static FPSystemTimer& Get()
		{
			static FPSystemTimer Instance;
			return Instance;
		}

		unsigned int StartProfileTimer();
		void EndProfileTimer(std::string LogText, unsigned int ProfileID);

		// 결과를 기록하지 않고 ProfileID를 폐기 (Start만 해두고 쓰지 않게 된 타이머 정리용)
		void CancelProfileTimer(unsigned int ProfileID);

	private :
		FPSystemTimer() = default;

	private :
		//Asset Loading Worker Thread 등 여러 Thread 가 호출해도 안전하도록 Map · ID 접근을 보호
		//(결과 출력도 한 번에 한 Thread 씩 : cout 과 Log 줄이 섞이지 않게 함)
		std::mutex TimerMutex;
		std::unordered_map<unsigned int, std::chrono::steady_clock::time_point> ProfileTimerMap;
		unsigned int NextProfileID = 0;
};