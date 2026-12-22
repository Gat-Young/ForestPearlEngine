#pragma once
#include "framework.h"
#include <vector>
#include <string>
#include <chrono>

class FPObject;
class FPActor;
class Renderer;
class RenderingDevice;
class FPGameInstance;

class ForestPearlEngine
{

	public:
		static ForestPearlEngine& GetGameEngine();
		bool PreInitialize();

		//PreLoad 이후 Asset 을 비동기로 Loading 하는 동안 Loading Screen 을 출력 (PreInitialize 성공 뒤, Initialize 전에 호출)
		//실패하거나 취소되면 false : Initialize / GameLoop 를 실행하지 않음
		bool AssetLoadingLoop();

		bool Initialize();
		void GameLoop();
		void Finalize();

	//엔진 기능 Function
	public:
		void StopEngine();

	//렌더러 정보 제공
	public:
		//장치 정보 반환 함수
		const TCHAR* GetAdapterDescription(int index);
		UINT GetAdapterVendorID(int index);
		UINT GetAdapterDeviceID(int index);
		UINT GetAdapterSubSysID(int index);
		UINT GetAdapterRevision(int index);
		SIZE_T GetAdapterVideoMem(int index);
		SIZE_T GetAdapterSystemMem(int index);
		SIZE_T GetAdapterSharedSysMem(int index);
		LONG GetAdapterLuidHighPart(int index);
		DWORD GetAdapterLuidLowPart(int index);

		//모니터 정보 반환
		const TCHAR* GetMonitorName(int AdapterIndex, int MonitorIndex);
		RECT GetDesktopCoordinates(int AdapterIndex, int MonitorIndex);

		//VRAM 정보 반환
		double GetVRAMBudget(int AdapterIndex);
		double GetVRAMCurrUsage(int AdapterIndex);
		double GetVRAMAvailableForReservation(int AdapterIndex);
		double GetVRAMCurrReservation(int AdapterIndex);

		//장치 개수 반환
		int GetAdapterSize();

		//장치의 모니터 개수 반환
		int GetAdapterMonitorSize(int index);


		const TCHAR* GetSrtFeatureLevel();
		UINT GetWidth();
		UINT GetHeight();

		//깊이 스텐실 버퍼 설정
		void SetZEnable(bool State);
		
		//렌더링 설정
		void SetbFill(bool State);
		void SetbCull(bool State);
		void SetbNormal(bool State);


	private:
		ForestPearlEngine() = default;

		//bFullScreen이 true이면 테두리 없는 창(WS_POPUP)으로 주 모니터 전체를 덮음 (width/height는 무시되고 모니터 해상도를 사용)
		HWND CreateFPEWindow(const wchar_t* className, const wchar_t* windowName, const int width, const int height, const bool bFullScreen = false);
		static LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam);

		int MessagePump();

		//Device 소실 복구 (Main Loop · AssetLoadingLoop 에서만 호출)
		// 해제 : 비동기 Loading 정지 -> Pipeline Binding -> Asset -> Device
		// 재생성 : Device -> Asset -> BRDF LUT / IBL -> Cache 무효화 -> 검증
		// 성공하면 true. 실패하면 false 이며 설정한 간격으로 다시 시도하고, 최대 횟수를 넘으면 종료
		bool RecoverDevice();
		bool RunDeviceRecovery();
		void BeginDeviceRecovery();		//Game 시간 · Audio 정지
		void EndDeviceRecovery();		//Game 시간 · Audio 재개, 입력 정리
		void GiveUpDeviceRecovery();
		void ReleaseGPUResources();		//Asset -> Renderer 순서의 GPU Resource 해제 (여러 번 호출해도 안전)
		bool PumpDuringRecovery();		//복구 중 Window 메시지 처리. 종료 요청이면 false

		//WM_SIZE 는 크기만 기록하고, 실제 크기 변경은 Frame 사이에서 수행
		void ApplyPendingResize();

		//Device 복구가 성공한 뒤 정상 Frame 이 충분히 지나면 시도 횟수를 초기화
		void CountStableFrame();

		//PreLoad : Loading Screen 에 필요한 최소 Asset 을 동기 방식으로 등록하고 GPU Resource 까지 생성
		bool PreLoad();

	private:
		////////////////////////////////
		// Engine Property
		bool bEngineLoop = true;

		//AssetLoadingLoop 가 정상 완료되어 모든 Asset 과 BRDF LUT 가 만들어졌나 (Device 복구가 BRDF LUT 를 다시 굽는 조건)
		bool bAssetLoadingFinished = false;

		////////////////////////////////
		// Device 복구 진행 정보
		struct FPDeviceRecoveryInfo
		{
			bool bInProgress = false;			//소실 감지부터 복구 성공까지
			bool bTimerStopped = false;			//복구 때문에 GameTimer 를 멈췄는가 (이미 멈춰 있었으면 재개하지 않음)
			int AttemptCount = 0;
			unsigned int StableFrameCount = 0;
			std::chrono::steady_clock::time_point LastAttempt;
			HRESULT FirstLostReason = S_OK;
			std::string FirstLostFunction;
			std::string FailedStep;
			std::string FailedResource;
		};
		FPDeviceRecoveryInfo Recovery;

		////////////////////////////////
		// 적용 대기 중인 창 크기
		bool bResizePending = false;
		int PendingWidth = 0;
		int PendingHeight = 0;

		////////////////////////////////
		// Game Property

		////////////////////////////////
		// Renderer
		Renderer* Render = nullptr;

		////////////////////////////////
		// RenderingDevice
		RenderingDevice* RenderDevice = nullptr;

		// 나중에 설정파일 로더로 변경할 것
		////////////////////////////////
		// Window Property

		std::wstring WinClassName;
		std::wstring WinName;
		int WinWidth = 960;
		int WinHeight = 600;
		int DisplayWidth;
		int DisplayHeight;

		////////////////////////////////
		// Render Property 
		// Window
		HWND Hwnd = nullptr;
		HDC BackHdc = nullptr;
		HDC FrontHdc = nullptr;
		HBITMAP BackBitmap = nullptr;
		HBITMAP DefaultBitmap = nullptr;

		////////////////////////////////
		// Input System 
		private:
			void RegisterFPRawInputDevices();
};

