#include "../../Engine/ForestPearlEngine/ForestPearlEngine.h"
#include <exception>

#include "../../Engine/ForestPearlEngine/Utility/FPSystemTimer.h"
#include "Runner.h"

//Engine의 게임 실행 진입점
void Runner::Run()
{
    FPSystemTimer::Get();

    ForestPearlEngine& FPEngine = ForestPearlEngine::GetGameEngine();

    bool bIsSuccess;

    unsigned int profileID1 = FPSystemTimer::Get().StartProfileTimer();
    bIsSuccess = FPEngine.PreInitialize();

    FPSystemTimer::Get().EndProfileTimer("[Runner] 엔진 PreInitializer Time : ", profileID1);

    if (!bIsSuccess)
        return;

    //PreLoad 이후 Asset 을 비동기로 Loading 하는 동안 Loading Screen 을 출력 (실패 또는 취소 시 Initialize / GameLoop 는 실행하지 않음)
    bIsSuccess = FPEngine.AssetLoadingLoop();
    if (!bIsSuccess)
        return;

    bIsSuccess = FPEngine.Initialize();
    if (!bIsSuccess)
        return;

    FPEngine.GameLoop();

    FPEngine.Finalize();
}
