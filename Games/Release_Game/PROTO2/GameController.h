#pragma once
#include "ForestPearlEngine/FPAController.h"
#include "ForestPearlEngine/InputValue.h"
#include "ForestPearlEngine/Define/FPMath.h"
#include <chrono>

class FPInputMappingContext;
class KMGameMode;
class Ship;
enum class EGameInputMode;

//////////////////////////////////////////////////////////////////////////////
//
// PROTO2 입력 : 상태별 IMC 를 만들어 두고, 게임 상태(KMGameMode::GetInputMode)가 바뀔 때만 켜고 끔
//
//   기본 IMC (한 시점에 하나) : IMC_Title · IMC_Transition · IMC_Gameplay · IMC_Result · IMC_FreeCam   (Priority 0)
//   위에 얹는 IMC             : IMC_Aiming (LT 를 누르는 동안, 10) · IMC_Menu (Exclusive, 100) · IMC_Debug (키보드 디버그, 200)
//
//   입력 의미(IA)는 이 Controller 의 함수에 바인딩함. 실제로 쏠 수 있는지 · 어느 포가 쏘는지는 Ship 과 무기 시스템이 판단함.
//   직접 키 상태를 읽지 않음 (GetAsyncKeyState · XInputGetState 사용 안 함). 엔진 기본 IMC(IMC_Default)에는 아무것도 넣지 않음
//
class GameController : public FPAController
{
public:
	~GameController() override;

	void Initialize() override;
	void Tick() override;

	void RegisterInputContexts();				//상태별 IMC 를 만들고 Key 를 매핑
	void BindInputActions();					//IA 에 이 Controller 의 함수를 바인딩
	void ApplyInputMode(EGameInputMode Mode);	//모드에 맞는 IMC 로 바꿈 (Menu = 기본 IMC 는 그대로 두고 Menu IMC 를 위에 얹음)
	void RefreshInputMode();					//지금 게임 상태가 마지막으로 적용한 모드와 다르면 ApplyInputMode (상태를 바꾸는 입력 콜백에서도 바로 호출 : 같은 프레임의 나머지 입력이 새 IMC 로 처리되게)
	void EnterAiming();							//LT Down : 조준 시작 + IMC_Aiming 켜기
	void ExitAiming();							//LT Up   : 조준 끝 + IMC_Aiming 끄기

	bool bDebugInputEnabled = true;				//F1 · F2 · F11 · F12 디버그 입력 사용 (Release 에서 막으려면 false)

private:
	KMGameMode* GetMode();
	Ship* GetPlayerShip();
	bool CanUseDebugAction();
	void ApplyContinuousInput(float RealDelta);	//스틱처럼 계속 들어오는 값을 매 프레임 적용 (카메라 · 자유 카메라)

	// IA 콜백
	void OnShipTurn(FInputValue Value);
	void OnCameraMove(FInputValue Value);
	void OnSailSpeed(FInputValue Value);
	void OnBoostDown(FInputValue Value);
	void OnBoostUp(FInputValue Value);
	void OnAimDown(FInputValue Value);
	void OnAimUp(FInputValue Value);
	void OnMoveAimTarget(FInputValue Value);
	void OnSequenceFire(FInputValue Value);
	void OnTargetFire(FInputValue Value);
	void OnFireAll(FInputValue Value);
	void OnPrevShipModel(FInputValue Value);
	void OnNextShipModel(FInputValue Value);
	void OnStartGame(FInputValue Value);
	void OnStartNextGame(FInputValue Value);
	void OnOpenMenu(FInputValue Value);
	void OnCloseMenu(FInputValue Value);
	void OnRestartGame(FInputValue Value);
	void OnExitGame(FInputValue Value);
	void OnFreeCamMove(FInputValue Value);
	void OnFreeCamRotate(FInputValue Value);
	void OnEnterFreeCam(FInputValue Value);
	void OnHealPlayer(FInputValue Value);
	void OnForcePrevShipModel(FInputValue Value);
	void OnForceNextShipModel(FInputValue Value);
	void OnToggleTimer(FInputValue Value);
	void OnSpeedUp(FInputValue Value);
	void OnSpeedDown(FInputValue Value);
#if defined(_DEBUG)
	void OnTeleportToBattleZone(FInputValue Value);
#endif

	// IMC (이 Controller 가 소유 : 소멸자에서 InputSystem 의 활성 목록에서 뗀 뒤 지움)
	FPInputMappingContext* IMC_Title = nullptr;
	FPInputMappingContext* IMC_Transition = nullptr;
	FPInputMappingContext* IMC_Gameplay = nullptr;
	FPInputMappingContext* IMC_Aiming = nullptr;
	FPInputMappingContext* IMC_Result = nullptr;
	FPInputMappingContext* IMC_Menu = nullptr;
	FPInputMappingContext* IMC_FreeCam = nullptr;
	FPInputMappingContext* IMC_Debug = nullptr;

	FPInputMappingContext* ActiveBaseContext = nullptr;	//지금 켠 기본 IMC
	bool bAimingContextActive = false;
	bool bMenuContextActive = false;
	int AppliedMode = -1;								//마지막으로 적용한 EGameInputMode (-1 = 아직 없음)

	// 스틱 값 (콜백이 저장하고 Tick 이 적용. 스틱이 중립으로 돌아오면 0 이 들어옴)
	FPVector2 CameraInput = {};
	FPVector2 FreeCamMove = {};
	FPVector2 FreeCamLook = {};

	std::chrono::steady_clock::time_point LastFrame = std::chrono::steady_clock::now();
};
