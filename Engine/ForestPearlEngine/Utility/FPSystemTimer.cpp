#include "FPSystemTimer.h"
#include "FPLogSystem.h"
#include <iostream>
#include <sstream>

// 호출 시점의 시간을 기록하고 순차 증가하는 프로파일 ID를 발급
unsigned int FPSystemTimer::StartProfileTimer()
{
	std::lock_guard<std::mutex> Lock(TimerMutex);

	unsigned int ProfileID = NextProfileID++;
	ProfileTimerMap[ProfileID] = std::chrono::steady_clock::now();

	return ProfileID;
}

// ProfileID와 기록된 시간 사이의 경과 시간을 LogText 뒤에 붙여 ms 단위로 출력/Log.txt에 기록하고 ID를 제거
void FPSystemTimer::EndProfileTimer(std::string LogText, unsigned int ProfileID)
{
	std::lock_guard<std::mutex> Lock(TimerMutex);

	auto Iter = ProfileTimerMap.find(ProfileID);
	if (Iter == ProfileTimerMap.end())
		return;

	std::chrono::steady_clock::time_point StartTime = Iter->second;
	std::chrono::steady_clock::time_point EndTime = std::chrono::steady_clock::now();

	double ElapsedMs = std::chrono::duration<double, std::milli>(EndTime - StartTime).count();

	std::ostringstream Oss;
	Oss << LogText << ElapsedMs << "ms";

	std::cout << Oss.str() << std::endl;
	FPLogSystem::Get().WriteLog(Oss.str());

	ProfileTimerMap.erase(Iter);
}

// 결과를 출력/기록하지 않고 ProfileID만 제거
void FPSystemTimer::CancelProfileTimer(unsigned int ProfileID)
{
	std::lock_guard<std::mutex> Lock(TimerMutex);

	ProfileTimerMap.erase(ProfileID);
}