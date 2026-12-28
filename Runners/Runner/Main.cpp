#include "Runner.h"
#include "../../Engine/ForestPearlEngine/Utility/FPLogSystem.h"

int main()
{
	// 가장 먼저 생성해야 이후의 모든 콘솔 출력이 Log.txt 에 남음
	FPLogSystem::Get();

	Runner run;
	run.Run();
}