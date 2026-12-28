#include "ForestPearlEngine.h"
#include "FPGameTimer.h"
#include "../ForestPearlEngine/Object/Object.h"
#include "../ForestPearlEngine/Object/Actor.h"
#include "Renderers/RenderingDevice.h"
#include "Renderers/Renderer.h"
#include "FPGameInstance.h"
#include "GameProjectLoader.h"
#include "EngineLoader.h"
#include "Systems/InputSystem.h"
#include "FPGameProjectSetting.h"
#include "FPAssetManager.h"
#include "FPEffectSystemManager.h"
#include "FPEffectRenderList.h"
#include "FPOceanRenderProxyList.h"
#include "FPAudioSystem.h"
#include "FPAssetLoadingSystem.h"
#include <chrono>
#include <iostream>
#include "MCLOG.h"
#include "../ForestPearlEngine/Utility/FPSystemTimer.h"

//싱글톤 엔진 객체 가져오기
ForestPearlEngine& ForestPearlEngine::GetGameEngine()
{
    static ForestPearlEngine GameEngineSingleton;

    return GameEngineSingleton;
}

//엔진 부팅 및 기본 설정 모듈 불러오기
bool ForestPearlEngine::PreInitialize()
{
    unsigned int profileID1 = FPSystemTimer::Get().StartProfileTimer();

    FPGameInstance::Get();

    FPSystemTimer::Get().EndProfileTimer("[ForestPearlEngine] FPGameInstance::Get() : ", profileID1);

    unsigned int profileID2 = FPSystemTimer::Get().StartProfileTimer();

    RegistProjectName();

    FPSystemTimer::Get().EndProfileTimer("[ForestPearlEngine] RegistProjectName() : ", profileID2);

    //GameProject.json 로딩 오류 확인 : GameSetting 이 없으면 아래 ProjectSetting() 이 진행될 수 없음
    FPAssetLoader* AssetLoader = static_cast<FPAssetLoader*>(FPGameInstance::Get().GetAssetLoader());
    if (AssetLoader->HasLoadError())
    {
        std::cout << "[ForestPearlEngine] GameProject.json 로딩 오류로 초기화를 중단합니다." << "\n";
        system("pause");
        return false;
    }

    unsigned int profileID3 = FPSystemTimer::Get().StartProfileTimer();

    FPGameProjectSetting* GameProjectSetting = static_cast<FPGameProjectSetting*>(FPGameInstance::Get().GetGameProjectSetting());
    GameProjectSetting->ProjectSetting();

    FPSystemTimer::Get().EndProfileTimer("[ForestPearlEngine] ProjectSetting() : ", profileID3);

    unsigned int profileID4 = FPSystemTimer::Get().StartProfileTimer();

    //윈도우 생성
    Hwnd = CreateFPEWindow(
                GameProjectSetting->GetWinClassName().c_str(), 
                GameProjectSetting->GetWinName().c_str(), 
                GameProjectSetting->GetWinWidth(),
                GameProjectSetting->GetWinHeight(),
                GameProjectSetting->GetFullScreen()
                );
    GameProjectSetting->SetHWND(Hwnd);
    GameProjectSetting->CalculateDisplaySize();

    //테두리 없는 전체화면은 JSON의 해상도가 아니라 모니터 해상도로 창이 만들어지므로,
    //SwapChain/BuiltIn RenderTarget의 기준이 되는 GameSettingData의 해상도를 실제 화면 크기로 맞춤
    if (GameProjectSetting->GetFullScreen())
    {
        GameProjectSetting->SyncGameSettingData();
    }

    FPSystemTimer::Get().EndProfileTimer("[ForestPearlEngine] CreateFPEWindow : ", profileID4);

    if (Hwnd == nullptr)
    {
        //std::cout << "윈도우 생성 실패" << std::endl;
        system("pause");
        return false;
    }

    unsigned int profileID5 = FPSystemTimer::Get().StartProfileTimer();

    // InputSystem 만들기
    RegisterFPRawInputDevices();

    FPSystemTimer::Get().EndProfileTimer("[ForestPearlEngine] RegisterFPRawInputDevices : ", profileID5);

    unsigned int profileID6 = FPSystemTimer::Get().StartProfileTimer();

    // RenderDevice 생성
    RenderDevice = &RenderingDevice::GetRenderingDevice();
    RenderDevice->SetMSAA(GameProjectSetting->GetMSAA());
    RenderDevice->SetAF(GameProjectSetting->GetAF());
    RenderDevice->SetVSync(GameProjectSetting->GetVSync());
    RenderDevice->SetHz(GameProjectSetting->GetHz());
    RenderDevice->SetSwapChainRect(GameProjectSetting->GetDisplayWidth(), GameProjectSetting->GetDeisplayHeight());

    FPSystemTimer::Get().EndProfileTimer("[ForestPearlEngine] RenderDevice 생성 : ", profileID6);

    unsigned int profileID7 = FPSystemTimer::Get().StartProfileTimer();

    //Render 등록
    Render = new Renderer(*RenderDevice);
    if (FAILED(Render->InitializeRenderer(Hwnd)))
    {
        std::cout << "[ForestPearlEngine] Renderer 초기화 실패로 초기화를 중단합니다. (" << RenderDevice->GetLastFailureDescription() << ")" << "\n";
        system("pause");
        return false;
    }

    FPSystemTimer::Get().EndProfileTimer("[ForestPearlEngine] Render 등록 : ", profileID7);

    unsigned int profileID8 = FPSystemTimer::Get().StartProfileTimer();

    LoadEngineAssets();

    FPSystemTimer::Get().EndProfileTimer("[ForestPearlEngine] LoadEngineAssets() : ", profileID8);

    //Manifest 로딩 오류 확인 : 필수 Asset 등록에 실패했으면 일부만 등록된 상태로 게임을 진행하지 않음
    if (AssetLoader->HasLoadError())
    {
        std::cout << "[ForestPearlEngine] EngineAssets.json 로딩 오류로 초기화를 중단합니다." << "\n";
        system("pause");
        return false;
    }

    unsigned int profileID10 = FPSystemTimer::Get().StartProfileTimer();

    LoadClassRegist();

    FPSystemTimer::Get().EndProfileTimer("[ForestPearlEngine] LoadClassRegist() : ", profileID10);

    unsigned int profileID11 = FPSystemTimer::Get().StartProfileTimer();

    LoadAssets();

    FPSystemTimer::Get().EndProfileTimer("[ForestPearlEngine] LoadAssets() : ", profileID11);

    if (AssetLoader->HasLoadError())
    {
        std::cout << "[ForestPearlEngine] GameAssets.json 로딩 오류로 초기화를 중단합니다." << "\n";
        system("pause");
        return false;
    }

    unsigned int profileID12 = FPSystemTimer::Get().StartProfileTimer();

    //Sound Asset 생성 전에 FMOD System을 먼저 생성 및 초기화
    static_cast<FPAudioSystem*>(FPGameInstance::Get().GetAudioSystem())->Initialize();

    //Asset Loading 시스템 초기화 (GameProject.json 의 Loading 설정). Worker Thread 는 AssetLoadingLoop 에서 시작
    static_cast<FPAssetLoadingSystem*>(FPGameInstance::Get().GetAssetLoadingSystem())->Initialize();

    FPSystemTimer::Get().EndProfileTimer("[ForestPearlEngine] AudioSystem / AssetLoadingSystem 초기화 : ", profileID12);

    unsigned int profileID13 = FPSystemTimer::Get().StartProfileTimer();

    //PreLoad : Loading Screen 에 필요한 최소 Asset 을 동기 방식으로 등록하고 GPU Resource 까지 만듦
    if (!PreLoad() || RenderDevice->IsDeviceLost())
    {
        RenderDevice->SetDeviceState(EGPUDeviceState::Failed);
        std::cout << "[ForestPearlEngine] PreLoad 실패로 초기화를 중단합니다." << "\n";
        system("pause");
        return false;
    }

    FPSystemTimer::Get().EndProfileTimer("[ForestPearlEngine] PreLoad() : ", profileID13);

    //필수 Resource 까지 만들어졌으므로 Frame 렌더링 가능
    RenderDevice->SetDeviceState(EGPUDeviceState::Ready);

    return true;
}

//PreLoad : Engine PreLoad 를 먼저, Game PreLoad 를 다음에 등록하고 (FPAssetLoader::RegisterPreLoadAssets), 등록된 Asset 의 GPU Resource 를 모두 만듦
//이 함수가 끝나기 전에는 LoadingScreenRenderPass 를 호출하지 않음
bool ForestPearlEngine::PreLoad()
{
    FPAssetLoader* AssetLoader = static_cast<FPAssetLoader*>(FPGameInstance::Get().GetAssetLoader());
    FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

    AssetLoader->RegisterPreLoadAssets();
    if (AssetLoader->HasLoadError())
    {
        std::cout << "[ForestPearlEngine] PreLoad Asset 등록 오류 (EngineAssets.json / GameAssets.json 의 PreLoad 확인)" << "\n";
        return false;
    }

    AssetManager->CreatePreLoadAssets();

    //Loading Screen 이 의존하는 필수 Resource 가 PreLoad 로 만들어졌는지 확인
    const bool bQuad2DReady = AssetManager->HasPositionBuffer(FPDefaultAssetName::Mesh_Quad2D) && AssetManager->HasIndexBuffer(FPDefaultAssetName::Mesh_Quad2D);
    const bool bShaderReady = AssetManager->HasVertexShader(FPDefaultAssetName::VertexShader_DefaultQuad2D);
    const bool bDepthReady = AssetManager->HastDepthStencilData(FPDefaultAssetName::DepthStencil_BackBuffer);
    const bool bStateReady = AssetManager->HasDepthStencilStateData(FPDefaultAssetName::DepthStencilState_DepthOff) && AssetManager->HasBlendStateData(FPDefaultAssetName::BlendState_Default);

    if (!bQuad2DReady || !bShaderReady || !bDepthReady || !bStateReady)
    {
        std::cout << "[ForestPearlEngine] Loading Screen 에 필요한 PreLoad Resource 가 없습니다 (Quad2D Mesh / Shader / BackBufferDepthStencil / State)" << "\n";
        return false;
    }

    return true;
}

//Asset 비동기 Loading : PreLoad 이후 나머지 Asset 을 등록 · Worker Thread 로 FBX CPU 데이터 생성 · GPU Resource 생성하는 동안 Loading Screen 을 반복 출력
//일반 GameLoop 와 독립적으로 실행하며 FPGameInstance::Tick (World · EffectSystem · AudioSystem) 은 호출하지 않음 (World 는 Loading 완료 뒤 Initialize 에서 만듦)
bool ForestPearlEngine::AssetLoadingLoop()
{
    FPAssetLoadingSystem* LoadingSystem = static_cast<FPAssetLoadingSystem*>(FPGameInstance::Get().GetAssetLoadingSystem());

    const std::chrono::steady_clock::time_point LoopStart = std::chrono::steady_clock::now();

    if (!LoadingSystem->StartLoading())
    {
        std::cout << "[ForestPearlEngine] Asset Loading 을 시작하지 못했습니다 : " << LoadingSystem->GetFirstError() << "\n";
        LoadingSystem->Finalize();
        system("pause");
        return false;
    }

    //Loading Screen 응답성 측정 (Frame Time)
    unsigned int FrameCount = 0;
    double TotalFrameMs = 0.0;
    double MaxFrameMs = 0.0;
    double FirstScreenMs = -1.0;

    std::chrono::steady_clock::time_point Prev = std::chrono::steady_clock::now();

    while (!LoadingSystem->IsLoadingComplete())
    {
        //Loading 실패 (등록 오류 · FBX 오류 · GPU 생성 오류) 는 Worker Thread 를 종료하고 중단
        if (LoadingSystem->HasLoadingError() || LoadingSystem->GetStage() == FPAssetLoadingStage::Failed)
        {
            LoadingSystem->RequestCancel();
            LoadingSystem->Finalize();
            std::cout << "[ForestPearlEngine] Asset Loading 오류로 초기화를 중단합니다 : " << LoadingSystem->GetFirstError() << "\n";
            system("pause");
            return false;
        }

        //Loading 중에도 Window 메시지를 처리 : 종료(WM_QUIT) 하면 Loading 을 취소하고 Worker Thread 를 모두 정리
        if (!MessagePump() || !bEngineLoop)
        {
            LoadingSystem->RequestCancel();
            LoadingSystem->Finalize();
            std::cout << "[ForestPearlEngine] Asset Loading 중 종료 요청으로 Loading 을 취소했습니다." << "\n";
            return false;
        }

        //Device 소실 복구 : Main Thread 에서 수행. 복구가 끝나면 이어서 Loading (이미 만든 Asset 만 다시 만들고 나머지는 작업 Queue 가 이어서 만듦)
        if (RenderDevice->ApplyRecoveryRequest()) Recovery.AttemptCount = 0;

        if (RenderDevice->IsDeviceLost())
        {
            if (!RecoverDevice())
            {
                Sleep(100);
                continue;
            }
        }

        ApplyPendingResize();
        if (RenderDevice->IsDeviceLost()) continue;

        const std::chrono::steady_clock::time_point Now = std::chrono::steady_clock::now();
        const float DeltaTime = std::chrono::duration<float>(Now - Prev).count();
        Prev = Now;

        //완료된 FBX 수신 · Asset 등록 · GPU Resource 생성 (프레임당 제한된 시간)
        LoadingSystem->Tick(DeltaTime);

        if (LoadingSystem->IsLoadingComplete() || LoadingSystem->HasLoadingError() || LoadingSystem->GetStage() == FPAssetLoadingStage::Failed)
        {
            continue;
        }

        //Loading 의 GPU 작업 중에 소실되었으면 이번 Frame 은 그리지 않음
        if (!RenderDevice->IsDeviceReady()) continue;

        Render->LoadingScreenRenderPass();
        Render->RenderTargetPresent();
        CountStableFrame();

        const double FrameMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - Now).count();

        //VSync 가 꺼져 있으면 Loading Screen 이 수천 FPS 로 돌며 Worker Thread 와 CPU 를 다투므로 너무 짧은 Frame 은 잠깐 양보
        if (FrameMs < 4.0) Sleep(1);

        if (FirstScreenMs < 0.0) FirstScreenMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - LoopStart).count();

        ++FrameCount;
        TotalFrameMs += FrameMs;
        if (FrameMs > MaxFrameMs) MaxFrameMs = FrameMs;
    }

    //Loading 이 끝났으므로 필수 엔진 공용 Resource (BRDF LUT) 를 만든다 : Quad2D · Shader · RenderTarget 이 모두 만들어진 뒤여야 함
    //IBL 굽기용 BRDF LUT는 SkyLight와 무관하게 딱 한 번만 미리 구움
    unsigned int ProfileID = FPSystemTimer::Get().StartProfileTimer();
    Render->BakeBRDFLUT();
    FPSystemTimer::Get().EndProfileTimer("[ForestPearlEngine] BakeBRDFLUT() : ", ProfileID);

    //Renderer 가 공용으로 쓰는 StaticMesh 를 미리 만들어 둠 : StaticMesh · Mesh · Material 이 모두 등록 · 생성된 뒤여야 함
    //만들지 못하면 로그를 남기고, 해당 StaticMesh 를 쓰는 Pass 는 그리기를 건너뜀
    static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager())->MakeRendererSharedStaticMesh();

    bAssetLoadingFinished = true;

    const double LoopMs = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - LoopStart).count();

    std::cout << "[ForestPearlEngine] AssetLoadingLoop 완료 : " << LoopMs << "ms / Loading Screen Frame " << FrameCount << "개"
        << " / 첫 출력까지 " << (FirstScreenMs < 0.0 ? 0.0 : FirstScreenMs) << "ms"
        << " / 평균 Frame " << (FrameCount > 0 ? TotalFrameMs / FrameCount : 0.0) << "ms"
        << " / 최대 Frame " << MaxFrameMs << "ms" << "\n";

    return true;
}

//Device 소실 복구
//Device(Renderer/RenderingDevice)와 Asset(FPAssetManager)을 구분해서 처리한다.
// 해제 : Pipeline Binding -> Asset -> Device (Asset을 먼저 해제해야 Device의 자식 객체가 남지 않음)
// 재생성 : Device -> Asset -> BRDF LUT (Asset 생성에 Device가 필요하고, BRDF LUT는 Asset(Mesh/Shader/State)이 필요)
//모든 해제 단계는 여러 번 호출해도 안전하므로, 도중에 실패해도 처음부터 다시 호출할 수 있다.
bool ForestPearlEngine::RecoverDevice()
{
    if (!Recovery.bInProgress) BeginDeviceRecovery();

    FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
    const FPGameSettingData* Setting = AssetManager->GetGameSettingData();

    //복구에 성공해도 곧바로 다시 소실되는 경우까지 포함해 횟수를 제한
    if (Recovery.AttemptCount >= Setting->DeviceRecoveryMaxRetry)
    {
        GiveUpDeviceRecovery();
        return false;
    }

    const std::chrono::steady_clock::time_point Now = std::chrono::steady_clock::now();
    const bool bRetry = RenderDevice->GetDeviceState() == EGPUDeviceState::Failed;
    if (bRetry && std::chrono::duration<float>(Now - Recovery.LastAttempt).count() < Setting->DeviceRecoveryRetryInterval)
    {
        //대기하는 동안에도 Window 메시지는 호출한 Loop 가 처리
        return false;
    }

    ++Recovery.AttemptCount;
    Recovery.LastAttempt = Now;

    unsigned int profileID = FPSystemTimer::Get().StartProfileTimer();

    std::cout << "[ForestPearlEngine] Device 복구 시작 (시도 " << Recovery.AttemptCount << "/" << Setting->DeviceRecoveryMaxRetry
        << ", 최초 원인 = " << Recovery.FirstLostFunction << " 0x" << std::hex << static_cast<unsigned long>(Recovery.FirstLostReason) << std::dec << ")" << "\n";

    const bool bSuccess = RunDeviceRecovery();

    FPSystemTimer::Get().EndProfileTimer("[ForestPearlEngine] RecoverDevice() : ", profileID);

    if (bSuccess)
    {
        static_cast<FPAssetLoadingSystem*>(FPGameInstance::Get().GetAssetLoadingSystem())->ResumeWorkers();
        EndDeviceRecovery();
        return true;
    }

    //부분적으로 만들어진 Resource 는 바로 정리 (다시 만들 Asset 목록은 AssetManager 가 유지)
    const std::string FailureDescription = RenderDevice->GetLastFailureDescription();
    RenderDevice->SetDeviceState(EGPUDeviceState::Releasing);
    ReleaseGPUResources();
    RenderDevice->SetDeviceState(EGPUDeviceState::Failed);

    //복구 중 종료 요청
    if (!bEngineLoop) return false;

    std::cout << "[ForestPearlEngine] Device 복구 실패 : 단계 = " << Recovery.FailedStep << " / Resource = " << Recovery.FailedResource
        << " / 마지막 오류 = " << FailureDescription << " / 시도 " << Recovery.AttemptCount << "\n";

    if (IsIconic(Hwnd))
    {
        //최소화 상태의 실패는 횟수에 넣지 않음
        --Recovery.AttemptCount;
    }
    else if (Recovery.AttemptCount >= Setting->DeviceRecoveryMaxRetry)
    {
        GiveUpDeviceRecovery();
    }

    return false;
}

bool ForestPearlEngine::RunDeviceRecovery()
{
    FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
    FPAssetLoadingSystem* LoadingSystem = static_cast<FPAssetLoadingSystem*>(FPGameInstance::Get().GetAssetLoadingSystem());
    FPGameProjectSetting* GameProjectSetting = static_cast<FPGameProjectSetting*>(FPGameInstance::Get().GetGameProjectSetting());

    auto Fail = [this](const char* Step, const std::string& Resource)
    {
        Recovery.FailedStep = Step;
        Recovery.FailedResource = Resource;
        return false;
    };

    //0. Asset Loading Worker 정지 (실행 중인 작업이 끝날 때까지 대기) : Texture Worker 가 옛 Device 로 GPU Texture 를 만드는 동안 Device 를 교체하면 안 됨
    //   이미 Worker 가 만들어 둔 (아직 등록되지 않은) GPU Texture 도 옛 Device 의 것이므로 버리고, MakeTexture 가 파일에서 다시 만들게 함
    LoadingSystem->PauseWorkers();
    LoadingSystem->DiscardWorkerGpuResults();

    //1. 이전 Device 의 GPU Resource 해제
    RenderDevice->SetDeviceState(EGPUDeviceState::Releasing);
    ReleaseGPUResources();

    //2. 대기 중인 창 크기가 있으면 새 SwapChain 에 반영
    if (bResizePending && !IsIconic(Hwnd))
    {
        bResizePending = false;
        GameProjectSetting->SetWinWidth(PendingWidth);
        GameProjectSetting->SetWinHeight(PendingHeight);
        GameProjectSetting->CalculateDisplaySize();
        GameProjectSetting->SyncGameSettingData();
    }
    RenderDevice->SetSwapChainRect(GameProjectSetting->GetDisplayWidth(), GameProjectSetting->GetDeisplayHeight());

    //3. Device · SwapChain · BackBuffer · Renderer 공용 Resource 재생성
    RenderDevice->SetDeviceState(EGPUDeviceState::RecreatingDevice);
    if (FAILED(Render->RecreateDeviceResources(Hwnd)))
    {
        return Fail("Device / Renderer 공용 Resource 생성", RenderDevice->GetLastFailureDescription());
    }

    //4. Asset 재생성 (IBL 은 굽기 큐에 다시 요청됨)
    if (!AssetManager->RecreateAllAssetData([this]() { return PumpDuringRecovery(); }))
    {
        return Fail("Asset GPU Resource 재생성", RenderDevice->GetLastFailureDescription());
    }

    //5. BRDF LUT / IBL 재생성
    //   Asset Loading 중에는 BRDF LUT 가 의존하는 Shader · State 가 아직 모두 만들어지지 않았을 수 있으므로 Loading 이 끝난 뒤에 처음 굽는다
    if (bAssetLoadingFinished)
    {
        if (!Render->BakeBRDFLUT()) return Fail("BRDF LUT 굽기", FPDefaultAssetName::RenderTarget_BRDFLUT);
        Render->IBLBakeRenderPass();
    }

    //6. Scene Capture · Planar Reflection 등 GPU 결과물 Cache 무효화
    Render->InvalidateRenderCaches();

    //7. 필수 Resource 검증 : 생성 함수를 호출한 것만으로는 완료가 아님
    std::string FailedResource;
    if (!AssetManager->VerifyRecoveredResources(FailedResource)) return Fail("필수 Resource 검증", FailedResource);

    if (RenderDevice->IsDeviceLost()) return Fail("복구 도중 Device 재소실", RenderDevice->GetDeviceLostFunction());

    RenderDevice->SetDeviceState(EGPUDeviceState::Ready);
    return true;
}

void ForestPearlEngine::BeginDeviceRecovery()
{
    Recovery.bInProgress = true;

    //연속된 실패 중이 아니면 이번 소실을 최초 원인으로 기록
    if (Recovery.AttemptCount == 0)
    {
        Recovery.FirstLostReason = RenderDevice->GetDeviceLostReason();
        Recovery.FirstLostFunction = RenderDevice->GetDeviceLostFunction();
    }

    FPGameTimer* GameTimer = static_cast<FPGameTimer*>(FPGameInstance::Get().GetGameTimer());
    if (!GameTimer->IsStopped())
    {
        GameTimer->Stop();
        Recovery.bTimerStopped = true;
    }

    static_cast<FPAudioSystem*>(FPGameInstance::Get().GetAudioSystem())->SetAllPaused(true);
}

void ForestPearlEngine::EndDeviceRecovery()
{
    //복구 중에 쌓였거나 눌린 채 남은 입력 정리
    static_cast<FPInputSystem*>(FPGameInstance::Get().GetInputSystem())->ResetKeyStates();
    static_cast<FPAudioSystem*>(FPGameInstance::Get().GetAudioSystem())->SetAllPaused(false);

    //복구에 걸린 시간은 DeltaTime 에 포함되지 않음
    if (Recovery.bTimerStopped)
    {
        static_cast<FPGameTimer*>(FPGameInstance::Get().GetGameTimer())->Start();
        Recovery.bTimerStopped = false;
    }

    Recovery.bInProgress = false;
    Recovery.StableFrameCount = 0;
}

void ForestPearlEngine::GiveUpDeviceRecovery()
{
    std::cout << "[ForestPearlEngine] Device 복구 포기 : 최초 원인 = " << Recovery.FirstLostFunction << " 0x" << std::hex << static_cast<unsigned long>(Recovery.FirstLostReason) << std::dec
        << " / 실패 단계 = " << Recovery.FailedStep << " / 실패 Resource = " << Recovery.FailedResource << " / 시도 " << Recovery.AttemptCount << "\n";

    RenderDevice->SetDeviceState(EGPUDeviceState::Failed);

    ShowWindow(Hwnd, SW_MINIMIZE);
    MessageBoxW(nullptr, L"그래픽 장치를 복구하지 못해 게임을 종료합니다.", L"ForestPearlEngine", MB_OK | MB_ICONERROR | MB_SETFOREGROUND);

    //Loop 를 빠져나가 정상 종료 절차(Finalize)를 수행
    bEngineLoop = false;
}

void ForestPearlEngine::ReleaseGPUResources()
{
    RenderDevice->ClearDeviceState();
    static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager())->ReleaseAllAssetData();

    //Device 일괄 해제 (FontBatch, 상수 버퍼, BackBuffer RTV, SwapChain, Context, Device, Factory) : SpriteFont 는 Asset 해제에서 이미 소멸
    Render->ReleaseDeviceResources();
}

bool ForestPearlEngine::PumpDuringRecovery()
{
    //MessagePump 가 WM_QUIT 을 소비하므로 여기서 Loop 종료를 기록
    if (!MessagePump()) bEngineLoop = false;
    return bEngineLoop;
}

void ForestPearlEngine::ApplyPendingResize()
{
    if (!bResizePending || !RenderDevice->IsDeviceReady() || IsIconic(Hwnd)) return;
    bResizePending = false;

    FPGameProjectSetting* GameProjectSetting = static_cast<FPGameProjectSetting*>(FPGameInstance::Get().GetGameProjectSetting());
    GameProjectSetting->SetWinWidth(PendingWidth);
    GameProjectSetting->SetWinHeight(PendingHeight);
    GameProjectSetting->CalculateDisplaySize();

    Render->ResizeRenderTarget();
}

void ForestPearlEngine::CountStableFrame()
{
    //복구 직후 곧바로 다시 소실되는 반복을 걸러내기 위해, 일정 Frame 이 지난 뒤에만 시도 횟수를 초기화
    constexpr unsigned int StableFrames = 300;

    if (Recovery.AttemptCount > 0 && RenderDevice->IsDeviceReady() && ++Recovery.StableFrameCount >= StableFrames)
    {
        Recovery.AttemptCount = 0;
        Recovery.StableFrameCount = 0;
    }
}

//BaseWorld 생성 및 Begin Play 수행
bool ForestPearlEngine::Initialize()
{
    //시작 Level 은 GameProject.json 의 StartLevel (등록 여부는 PreInitialize 에서 이미 확인)
    FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
    FPGameInstance::Get().OpenLevel(AssetManager->GetStartLevelName());
    FPGameInstance::Get().Initialize();
    FPGameInstance::Get().BeginPlay();
    return true;
}

//메인 게임 루프
void ForestPearlEngine::GameLoop()
{
    unsigned int RenderedLevelSerial = FPGameInstance::Get().GetLevelSerial();

    while (bEngineLoop)
    {
        ///////////////////
        //
        //  Game Loop
        //
        if (!MessagePump())
        {
            break;
        }

        //Debug 용 강제 복구 요청
        if (RenderDevice->ApplyRecoveryRequest()) Recovery.AttemptCount = 0;

        //Device 소실 복구 : 이전 Frame 에서 감지된 소실을 Frame 사이에서 복구
        //복구에 실패하면 Device가 없는 상태이므로 이번 Frame은 Game 로직과 렌더링을 모두 건너뛰고 잠시 뒤 다시 시도
        if (RenderDevice->IsDeviceLost())
        {
            if (!RecoverDevice())
            {
                Sleep(100);
                continue;
            }
        }

        ApplyPendingResize();
        if (RenderDevice->IsDeviceLost()) continue;

        FPGameInstance::Get().Tick();

        //
        ///////////////////

        //Level 이 바뀌었으면 이전 Level 객체를 참조하는 RenderData 를 모두 무효화
        if (RenderedLevelSerial != FPGameInstance::Get().GetLevelSerial())
        {
            RenderedLevelSerial = FPGameInstance::Get().GetLevelSerial();
            Render->InvalidateRenderLists();
        }
        
        ///////////////////
        // Make Render Queue
        // Game 로직이 모두 종료된 후 Render 요소들을 각 Queue에 넣어 Render에 보내줌
        //Ocean Tile Pool : Game 로직이 모두 끝난 최종 위치 기준으로 Tile 재배치 (Actor Tick 순서와 무관). RenderList 수집 이전에 호출
        static_cast<FPOceanRenderProxyList*>(FPGameInstance::Get().GetOceanRenderList())->UpdateTilePools();

        Render->CreateCamList();
        Render->CreatePostProcessList();
        Render->CreateLightRenderList();
        Render->CreateSkyLightRenderList();
        Render->UpdateGlobalLightingData();
        Render->CreateMeshRenderList();
        Render->CreateDecalRenderList();
        Render->CreateOceanRenderList();
        Render->CreateGizmoRenderList();
        Render->CreateNormalRenderList();
        Render->CreateUIRenderList();
        Render->CreateSceneCaptureList();
        Render->CreatePlanarReflectionList();
        Render->CreateCascadeShadowRenderList();

        //Frustum Culling : CameraList 와 Mesh RenderList 가 모두 만들어진 뒤 View 별 Visible Mesh 목록을 1회 생성 (Depth PrePass · MeshRenderPass 가 재사용)
        Render->CreateCameraVisibleMeshLists();

        //Effect Render Data 수집 : EffectSystemManager가 등록된 모든 EffectSystem의 CollectRenderData를 호출
        static_cast<FPEffectSystemManager*>(FPGameInstance::Get().GetEffectSystemManager())->CollectRenderData(*static_cast<FPEffectRenderList*>(FPGameInstance::Get().GetEffectRenderList()));

        ///////////////////
        // Rendering
        // Render Pass의 개념으로 동작
        // 단, Pass 별 객체를 만들기 보다는 Render Class에서 각 Pass의 함수를 만들어 호출 하는 방식으로 동작
        // Clear -> RenderPass 1 -> RenderPass 2 -> RenderPass 3 -> RenderPass N -> Preset 
        //Frame 도중에 Device 가 소실되면 각 Pass 가 시작할 때 상태를 검사해 건너뜀 (복구는 다음 Loop 의 처음에서 수행)
        Render->ClearDepthStencil();
        //IBL : AssetManager에 쌓인 굽기 요청을 소비해서 IrradianceMap/PrefilteredMap을 굽는다 (요청이 없으면 즉시 반환)
        Render->IBLBakeRenderPass();
        Render->PreDepthStencilRenderPass();
        Render->SceneCaptureRenderPass();                   //Object를 그리기 전 반드시 먼저 수행
        Render->MeshRenderPass();
        Render->WorldSpaceWidgetRenderPass();
        Render->BloomRenderPass();                          //WorldSpaceWidget까지 그려진 Scene RT에 Bloom 적용
        Render->PostProcessRenderPass();                    //MeshRenderPass 결과 -> PostProcess Material -> BackBuffer (Quad2D)
        Render->GizmoRenderPass();
        Render->NormalRenderPass();
        Render->UIRenderPass();
        Render->RenderTargetPresent();

        CountStableFrame();

        //이번 프레임의 모든 관련 RenderPass가 끝났으므로 Effect 유효 개수 초기화 (EffectSystem 내부 시뮬레이션에는 영향 없음)
        static_cast<FPEffectRenderList*>(FPGameInstance::Get().GetEffectRenderList())->Reset();

        //RenderList 사용량 Log (기본 꺼짐)
        Render->LogRenderListStats();
    }

}

//엔진 루프를 종료
void ForestPearlEngine::StopEngine()
{
    bEngineLoop = false;
}

//엔진 종료 및 메모리 해제
void ForestPearlEngine::Finalize()
{
    //Asset Loading Worker Thread 가 남아 있으면 종료 (정상 Loading 이 끝났으면 이미 종료된 상태)
    static_cast<FPAssetLoadingSystem*>(FPGameInstance::Get().GetAssetLoadingSystem())->Finalize();

    FPGameInstance::Get().Finalize();

    //World Finalize로 Audio Channel이 모두 정지된 이후 Sound Asset 해제 및 FMOD System 해제
    static_cast<FPAudioSystem*>(FPGameInstance::Get().GetAudioSystem())->Finalize();

    //Game 객체를 정리한 뒤 GPU Resource 를 해제 : Pipeline Binding -> Asset -> Renderer / Device
    RenderDevice->SetDeviceState(EGPUDeviceState::Releasing);
    RenderDevice->ClearDeviceState();
    static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager())->ReleaseAllAssetData();

    Render->Finalize();
}


//윈도우 생성 함수
HWND ForestPearlEngine::CreateFPEWindow(const wchar_t* className, const wchar_t* windowName, const int width, const int height, const bool bFullScreen)
{
    WNDCLASSEX wc = {};
    wc.cbSize = sizeof(WNDCLASSEX);
    wc.lpszClassName = className;
    wc.lpfnWndProc = WndProc; // 윈도우 프로시저(함수)의 포인터 등록
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW); // 기본 커서 지정 (표시 여부는 WM_SETCURSOR에서 GameSetting 값으로 결정)


    ATOM classId = 0;
    if (!GetClassInfoEx(HINSTANCE(), className, &wc))
    {
        classId = RegisterClassEx(&wc);

        if (0 == classId) return NULL;
    }

    //기본은 일반 창 : 클라이언트 영역이 width x height가 되도록 창 크기를 보정
    DWORD WindowStyle = WS_OVERLAPPEDWINDOW;
    int WindowX = CW_USEDEFAULT;
    int WindowY = CW_USEDEFAULT;

    RECT rc = { 0, 0, width, height };
    bool bBorderless = false;

    if (bFullScreen)
    {
        //테두리 없는 전체화면 : 주 모니터 전체를 덮는 WS_POPUP 창 (독점 전체화면이 아니므로 SwapChain은 창 모드를 그대로 사용)
        //WS_SYSMENU는 화면에 보이지 않지만 Alt+F4 등 시스템 명령이 동작하려면 필요
        MONITORINFO MonitorInfo = {};
        MonitorInfo.cbSize = sizeof(MONITORINFO);

        HMONITOR Monitor = MonitorFromPoint(POINT{ 0, 0 }, MONITOR_DEFAULTTOPRIMARY);

        if (GetMonitorInfo(Monitor, &MonitorInfo))
        {
            bBorderless = true;
            WindowStyle = WS_POPUP | WS_SYSMENU;
            WindowX = MonitorInfo.rcMonitor.left;
            WindowY = MonitorInfo.rcMonitor.top;
            rc = MonitorInfo.rcMonitor;
        }
    }

    if (!bBorderless)
    {
        AdjustWindowRect(&rc, WindowStyle, false);
    }

    HWND hWnd = CreateWindowEx(NULL, MAKEINTATOM(classId), L"", WindowStyle, WindowX, WindowY,
        rc.right - rc.left, rc.bottom - rc.top, HWND(), HMENU(), HINSTANCE(), this);

    if (NULL == hWnd) return (HWND)(NULL);

    ::SetWindowText((HWND)hWnd, windowName);

    ShowWindow((HWND)hWnd, SW_SHOW);
    UpdateWindow((HWND)hWnd);

    return hWnd;
}

//윈도우 콜백 함수
LRESULT CALLBACK ForestPearlEngine::WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    //WndProc에서 Engine 꺼내기
    ForestPearlEngine* Engine = nullptr;

    if (message == WM_NCCREATE)
    {
        CREATESTRUCT* CreateStruct =
            reinterpret_cast<CREATESTRUCT*>(lParam);

        Engine =
            static_cast<ForestPearlEngine*>(
                CreateStruct->lpCreateParams
                );

        SetWindowLongPtr(
            hWnd,
            GWLP_USERDATA,
            reinterpret_cast<LONG_PTR>(Engine)
        );
    }
    else
    {
        Engine =
            reinterpret_cast<ForestPearlEngine*>(
                GetWindowLongPtr(hWnd, GWLP_USERDATA)
                );
    }

    switch (message)
    {
    case WM_INPUT:
        //MCLOG(LogMC, "");
        
        static_cast<FPInputSystem*>(FPGameInstance::Get().GetInputSystem())->HandleRawInput(lParam);
        break;

    case WM_SETCURSOR:
    {
        // 클라이언트 영역 위에서만 GameSetting의 ShowCursor 값으로 커서 표시 여부를 결정한다. (창 테두리/타이틀바는 기본 처리)
        if (LOWORD(lParam) == HTCLIENT)
        {
            FPGameProjectSetting* GameProjectSetting = static_cast<FPGameProjectSetting*>(FPGameInstance::Get().GetGameProjectSetting());
            const bool bShowCursor = (GameProjectSetting == nullptr) || GameProjectSetting->GetShowCursor();
            SetCursor(bShowCursor ? LoadCursor(nullptr, IDC_ARROW) : nullptr);
            return TRUE;
        }
        return DefWindowProc(hWnd, message, wParam, lParam);
    }

    case WM_ACTIVATE:
        // 포커스를 잃거나 얻으면 눌려 있던 입력을 정리 (Gamepad 도 포커스가 없는 동안은 중립으로 처리됨)
        static_cast<FPInputSystem*>(FPGameInstance::Get().GetInputSystem())->OnWindowActivated(LOWORD(wParam) != WA_INACTIVE);
        break;

    case WM_SIZE:
    {
        //클라이언트로 변경된 크기
        int Width = LOWORD(lParam);
        int Height = HIWORD(lParam);

        //최소화(크기 0)는 무시하고 마지막으로 유효한 크기를 유지
        if (wParam == SIZE_MINIMIZED || Width == 0 || Height == 0) break;

        if (Engine != nullptr && Engine->Render != nullptr)
        {
            //크기와 요청만 기록 : 실제 변경은 Main Loop 의 ApplyPendingResize 가 수행
            Engine->PendingWidth = Width;
            Engine->PendingHeight = Height;
            Engine->bResizePending = true;
        }
        else
        {
            FPGameProjectSetting* GameProjectSetting = static_cast<FPGameProjectSetting*>(FPGameInstance::Get().GetGameProjectSetting());
            GameProjectSetting->SetWinWidth(Width);
            GameProjectSetting->SetWinHeight(Height);
            GameProjectSetting->CalculateDisplaySize();
        }

        break;
    }

#ifdef _DEBUG
    case WM_KEYDOWN:
        //Ctrl + Shift + F11 : 전체 Device 복구 절차를 강제로 실행 (실제 GPU 오류가 아닌 복구 시험용)
        if (wParam == VK_F11 && !(lParam & (1 << 30)) && (GetKeyState(VK_CONTROL) & 0x8000) && (GetKeyState(VK_SHIFT) & 0x8000))
        {
            RenderingDevice::GetRenderingDevice().RequestDeviceRecovery();
        }
        return DefWindowProc(hWnd, message, wParam, lParam);
#endif

    case WM_QUIT:
    case WM_DESTROY:
        PostQuitMessage(0);
        break;

    default:
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}

//윈도우 메시지 펌프
int ForestPearlEngine::MessagePump()
{
    MSG msg;
    ZeroMemory(&msg, sizeof(msg)); //msg 영역 초기화

    while (true)
    {
        if (PeekMessage(&msg, nullptr, 0, 0, PM_REMOVE))
        {
            if (msg.message == WM_QUIT)
                return FALSE;

            //나머지 메시지 리턴
            TranslateMessage(&msg);
            DispatchMessage(&msg);
        }
        else
        {
            return TRUE;
        }
    }

    return FALSE;
}



void ForestPearlEngine::RegisterFPRawInputDevices()
{
        // Raw Input 등록
    RAWINPUTDEVICE rid[2] = {};
    rid[0].usUsagePage = 0x01;
    rid[0].usUsage = 0x02;  // 마우스
    rid[0].dwFlags = 0;
    rid[0].hwndTarget = Hwnd;

    rid[1].usUsagePage = 0x01;
    rid[1].usUsage = 0x06;  // 키보드
    rid[1].dwFlags = 0;
    rid[1].hwndTarget = Hwnd;

    RegisterRawInputDevices(rid, 2, sizeof(RAWINPUTDEVICE));
}



//렌더러 정보 반환 함수
const TCHAR* ForestPearlEngine::GetAdapterDescription(int index) { return Render->GetRenderingDevice().GetAdapterDescription(index); }
UINT ForestPearlEngine::GetAdapterVendorID(int index) { return Render->GetRenderingDevice().GetAdapterVendorID(index); }
UINT ForestPearlEngine::GetAdapterDeviceID(int index) { return Render->GetRenderingDevice().GetAdapterDeviceID(index); }
UINT ForestPearlEngine::GetAdapterSubSysID(int index) { return Render->GetRenderingDevice().GetAdapterSubSysID(index); }
UINT ForestPearlEngine::GetAdapterRevision(int index) { return Render->GetRenderingDevice().GetAdapterRevision(index); }
SIZE_T ForestPearlEngine::GetAdapterVideoMem(int index) { return Render->GetRenderingDevice().GetAdapterVideoMem(index); }
SIZE_T ForestPearlEngine::GetAdapterSystemMem(int index) { return Render->GetRenderingDevice().GetAdapterSystemMem(index); }
SIZE_T ForestPearlEngine::GetAdapterSharedSysMem(int index) { return Render->GetRenderingDevice().GetAdapterSharedSysMem(index); }
LONG ForestPearlEngine::GetAdapterLuidHighPart(int index) { return Render->GetRenderingDevice().GetAdapterLuidHighPart(index); }
DWORD ForestPearlEngine::GetAdapterLuidLowPart(int index) { return Render->GetRenderingDevice().GetAdapterLuidLowPart(index); }

//모니터 정보 반환
const TCHAR* ForestPearlEngine::GetMonitorName(int AdapterIndex, int MonitorIndex) { return Render->GetRenderingDevice().GetMonitorName(AdapterIndex, MonitorIndex); };
RECT ForestPearlEngine::GetDesktopCoordinates(int AdapterIndex, int MonitorIndex) { return Render->GetRenderingDevice().GetDesktopCoordinates(AdapterIndex, MonitorIndex); };

//VRAM 정보 반환
double ForestPearlEngine::GetVRAMBudget(int AdapterIndex) { return Render->GetRenderingDevice().GetVRAMBudget(AdapterIndex); }
double ForestPearlEngine::GetVRAMCurrUsage(int AdapterIndex) { return Render->GetRenderingDevice().GetVRAMCurrUsage(AdapterIndex); }
double ForestPearlEngine::GetVRAMAvailableForReservation(int AdapterIndex) { return Render->GetRenderingDevice().GetVRAMAvailableForReservation(AdapterIndex); }
double ForestPearlEngine::GetVRAMCurrReservation(int AdapterIndex) { return Render->GetRenderingDevice().GetVRAMCurrReservation(AdapterIndex); }

//장치 개수 반환
int ForestPearlEngine::GetAdapterSize() { return Render->GetRenderingDevice().GetAdapterSize(); };
//장치의 모니터 개수 반환
int ForestPearlEngine::GetAdapterMonitorSize(int index) { return Render->GetRenderingDevice().GetAdapterMonitorSize(index); };

const TCHAR* ForestPearlEngine::GetSrtFeatureLevel() { return Render->GetRenderingDevice().GetSrtFeatureLevel(); };
UINT ForestPearlEngine::GetWidth() { return Render->GetRenderingDevice().GetWidth(); };
UINT ForestPearlEngine::GetHeight() { return Render->GetRenderingDevice().GetHeight(); };

//렌더링 정보 설정
void ForestPearlEngine::SetZEnable(bool State) { Render->SetZEnable(State); }
void ForestPearlEngine::SetbFill(bool State) { Render->SetbFill(State); }
void ForestPearlEngine::SetbCull(bool State) { Render->SetbCull(State); }
void ForestPearlEngine::SetbNormal(bool State) { Render->SetbNormal(State); }
