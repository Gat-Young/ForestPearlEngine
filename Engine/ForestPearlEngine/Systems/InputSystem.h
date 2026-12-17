#pragma once

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <queue>
#include <set>
#include <string>
#include <utility>
#include <vector>
#include <Xinput.h>
#pragma comment(lib, "Xinput.lib")
#include "KeyStateEnum.h"
#include "../InputValue.h"
#include "../Define/FPMath.h"
#include "../FPGameInstanceSubSystem.h"
#include "../Object/Components/InputMappingContext.h"

enum class XBOX_GAMEPAD
{
	GAMEPAD_LSTICK = 0x100,
	GAMEPAD_RSTICK = 0x101,

	GAMEPAD_A = 0x0102,
	GAMEPAD_B = 0x0103,
	GAMEPAD_X = 0x0104,
	GAMEPAD_Y = 0x0105,

	GAMEPAD_LEFT_SHOULDER = 0x0106,
	GAMEPAD_RIGHT_SHOULDER = 0x0107,

	GAMEPAD_START = 0x0108,
	GAMEPAD_BACK = 0x0109,
	GAMEPAD_DPAD_UP = 0x010A,
	GAMEPAD_DPAD_DOWN = 0x010B,
	GAMEPAD_DPAD_LEFT = 0x010C,
	GAMEPAD_DPAD_RIGHT = 0x010D,

	GAMEPAD_LEFT_THUMB = 0x010E,
	GAMEPAD_RIGHT_THUMB = 0x010F,

	GAMEPAD_LEFT_TRIGER = 0x0110,
	GAMEPAD_RIGHT_TRIGER = 0x0111
};

// 마우스 휠/이동은 표준 VK_ 코드가 없어 게임패드와 동일한 방식(0x100 이상 커스텀 VKey)으로 식별한다.
enum class CUSTOM_MOUSE_INPUT
{
	MOUSE_WHEEL = 0x0112,	// 세로 휠 (RI_MOUSE_WHEEL)
	MOUSE_HWHEEL = 0x0113,	// 가로 휠 (RI_MOUSE_HWHEEL)
	MOUSE_MOVE = 0x0114	// 마우스 이동 (상대 델타, lLastX/lLastY)
};

struct FKeyInputInfo
{
	USHORT VKey;
	enum EKeyState KeyState;
	struct FInputValue InputValue;
};

// 활성화된 IMC 한 개 : InputComponent(Controller) 마다 따로 가짐
struct FActiveMappingContext
{
	FPInputMappingContext* Context = nullptr;
	int Priority = 0;
	EInputContextPolicy Policy = EInputContextPolicy::Overlay;
	unsigned long long ActivationOrder = 0;		// 같은 Priority 에서는 나중에 켠 IMC 가 먼저 검색됨
};

class FPInputComponent;

//////////////////////////////////////////////////////////////////////////////
//
// 입력 수집 + 다중 IMC 기반 IA 실행
//
//  RawInput / XInput -> InputQueue -> DispatchInput() -> (활성 IMC 를 우선순위 순으로 검색) -> IA -> FPInputComponent::ExecuteAction -> BindMethod 콜백
//
//  - 프레임당 한 번 : TickInputSystem (입력 수집) -> DispatchInput (IA 실행). 둘 다 GameTimer 와 무관하게 FPGameInstance::Tick 맨 앞에서 실행됨
//  - IMC 는 InputComponent(Controller) 별로 켜고 끔. Priority 가 높은 IMC 부터 검색하고, 같은 Priority 는 나중에 켠 IMC 가 먼저
//  - 상위 IMC 에 매핑된 Key 는 그 IMC 에서 소비됨 (현재 KeyState 에 맞는 바인딩이 없어도 하위 IMC 로 넘기지 않음)
//  - Exclusive IMC 는 하위 IMC 로 어떤 입력도 넘기지 않음
//  - IMC 가 바뀌면 이미 눌려 있던 입력은 이전 IA 에 Up(0) 으로 종료하고, 새 IMC 에서 다시 Down 으로 처리하지 않음 (손을 뗄 때까지 무시)
//
class FPInputSystem : public FPGameInstanceSubSystem
{
public:
	FPInputSystem();
	~FPInputSystem();

	// 소멸 중이거나 아직 없으면 nullptr (Actor 소멸자처럼 수명이 불확실한 곳용)
	static FPInputSystem* TryGet() { return Instance; }

	void HandleRawInput(LPARAM LParam);

	// 입력 수집 : 이번 프레임의 키보드 · 마우스 변화를 확정하고 Gamepad 를 Polling 해 InputQueue 를 채움
	void TickInputSystem();

	// 입력 실행 : InputQueue 의 이벤트를 모든 InputComponent 에 전달 (활성 IMC 검색 -> IA 실행)
	void DispatchInput();

	// ------------------------------------------------------------------
	// 입력 상태 조회 (이번 프레임 기준. 다음 TickInputSystem 까지 유지)
	// ------------------------------------------------------------------
	bool IsKeyHeld(USHORT VKey) const;
	bool IsKeyDownThisFrame(USHORT VKey) const;
	bool IsKeyUpThisFrame(USHORT VKey) const;
	FInputValue GetKeyValue(USHORT VKey) const;
	bool bIsKeyDown(USHORT VKey) const { return IsKeyHeld(VKey); }

	// 포커스를 잃거나 창이 다시 활성화될 때 키보드 · 마우스 입력 정리 (눌려 있던 키는 Up 이벤트로 종료됨)
	void ResetKeyStates();
	void OnWindowActivated(bool bActive);

	bool IsGamepadConnected() const { return bGamepadConnected; }
	bool IsGamepadButtonDown(XBOX_GAMEPAD Key) const { return IsKeyDownThisFrame(static_cast<USHORT>(Key)); }
	bool IsGamepadButtonHeld(XBOX_GAMEPAD Key) const { return IsKeyHeld(static_cast<USHORT>(Key)); }
	bool IsGamepadButtonUp(XBOX_GAMEPAD Key) const { return IsKeyUpThisFrame(static_cast<USHORT>(Key)); }
	bool HasAnyGamepadButtonDown() const;
	FPVector2 GetGamepadLeftStick() const { return LeftStick; }
	FPVector2 GetGamepadRightStick() const { return RightStick; }
	float GetGamepadLeftTrigger() const { return GetKeyValue(static_cast<USHORT>(XBOX_GAMEPAD::GAMEPAD_LEFT_TRIGER)).X; }
	float GetGamepadRightTrigger() const { return GetKeyValue(static_cast<USHORT>(XBOX_GAMEPAD::GAMEPAD_RIGHT_TRIGER)).X; }

	// ------------------------------------------------------------------
	// InputComponent 등록 · IMC 관리 (IMC 객체의 소유권은 호출한 쪽에 있음. 여기서는 참조만 하며 delete 하지 않음)
	// ------------------------------------------------------------------
	void RegisterInputComponent(FPInputComponent* InputComponent);
	void UnregisterInputComponent(FPInputComponent* InputComponent);

	// 이미 켜진 IMC 면 Priority · Policy 만 바꿈. IMC 를 파괴하기 전에 반드시 RemoveMappingContext 나 ClearMappingContexts 를 먼저 호출할 것
	void AddMappingContext(FPInputComponent* Owner, FPInputMappingContext* Context, int Priority, EInputContextPolicy Policy);
	void RemoveMappingContext(FPInputComponent* Owner, FPInputMappingContext* Context);
	void ClearMappingContexts(FPInputComponent* Owner);
	bool HasMappingContext(FPInputComponent* Owner, FPInputMappingContext* Context) const;

	// 눌려 있던 모든 입력을 종료 (Pawn 이 바뀔 때 등). 눌린 채인 버튼은 손을 뗄 때까지 무시됨
	void CancelActiveActions(FPInputComponent* Owner);

	// 이 Object 에 걸린 모든 바인딩을 모든 InputComponent 에서 지움 (Actor 소멸 시)
	void UnbindObject(void* BindObj);

private:
	void HandleMouseInput(RAWINPUT* RawInput);
	void HandleKeyboardInput(RAWINPUT* RawInput);
	void UpdateGamepad();
	void PushEvent(USHORT VKey, EKeyState State, const FInputValue& Value);
	void UpdateGamepadKey(USHORT VKey, bool bRawHeld, const FInputValue& HeldValue);

private:
	// ---- 키 상태 (키보드 + 마우스 + Gamepad 의 커스텀 VKey 까지) ----
	static constexpr int KeyStateCount = 0x120;
	struct FKeyState
	{
		FInputValue Value;				// 마지막으로 확인한 값 (눌려 있지 않으면 0)
		bool bHeld = false;
		bool bDown = false;				// 이번 프레임에 눌림
		bool bUp = false;				// 이번 프레임에 뗌
		bool bPendingDown = false;		// 지난 Tick 이후 WM_INPUT 으로 들어온 변화 (다음 TickInputSystem 에서 bDown / bUp 으로 확정)
		bool bPendingUp = false;
		bool bGamepadIgnore = false;	// 연결 · 포커스 복귀 때 이미 눌려 있던 Gamepad 입력 : 손을 뗄 때까지 무시
	};
	FKeyState Keys[KeyStateCount];

	std::queue<FKeyInputInfo> InputQueue;

	// ---- Gamepad ----
	bool bGamepadConnected = false;
	bool bGamepadWasActive = false;		// 지난 Polling 에서 연결 + 포커스 상태였나
	bool bWindowFocused = true;
	FPVector2 LeftStick = {};
	FPVector2 RightStick = {};

	// ---- 다중 IMC ----
	struct FActiveAction
	{
		USHORT VKey = 0;
		std::string IAName;
		FModifyInfo Modify;
	};

	struct FComponentInputState
	{
		FPInputComponent* Component = nullptr;
		std::vector<FActiveMappingContext> Contexts;		// Priority 내림차순, 같은 Priority 는 ActivationOrder 내림차순
		std::vector<FActiveAction> ActiveActions;			// 지금 눌려 있고 IA 가 실행된 입력
		std::set<USHORT> SuppressedKeys;					// IMC 가 바뀌어 종료된 채 아직 눌려 있는 버튼 (손을 뗄 때까지 무시)
		unsigned long long NextActivationOrder = 0;
		bool bRevalidatePending = false;
		bool bCancelAllPending = false;
		bool bInRevalidate = false;
	};

	struct FResolvedMapping
	{
		bool bMapped = false;			// 활성 IMC 어딘가에 매핑이 있음
		std::string IAName;
		FModifyInfo Modify;
	};

	FComponentInputState* FindState(FPInputComponent* Component) const;
	FResolvedMapping Resolve(const FComponentInputState& State, USHORT VKey) const;
	void SortContexts(FComponentInputState& State) const;
	void MarkRevalidate(FComponentInputState& State);
	void Revalidate(FPInputComponent* Component);
	void FlushPending();
	void DispatchToComponent(FPInputComponent* Component);
	void ProcessEvent(FComponentInputState& State, const FKeyInputInfo& Event, const FResolvedMapping& Resolved);

	static bool IsAxisKey(USHORT VKey);			// 연속 값 (스틱) : IMC 가 바뀌면 0 으로 종료하고 새 IMC 에서 이어짐
	static bool IsImpulseKey(USHORT VKey);		// 눌림 · 뗌이 없는 한 번짜리 입력 (마우스 휠 · 이동)

	std::vector<FComponentInputState*> States;
	std::vector<FKeyInputInfo> DispatchEvents;
	std::vector<char> DispatchHandled;
	bool bDispatching = false;

	static FPInputSystem* Instance;
};
