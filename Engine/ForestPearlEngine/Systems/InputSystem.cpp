#include "InputSystem.h"
#include "../MCLOG.h"
#include "../FPGameInstance.h"
#include "../FPGameProjectSetting.h"
#include "../Object/Components/InputMappingContext.h"
#include "../Object/Components/InputComponent.h"
#include <algorithm>
#include <cmath>

FPInputSystem* FPInputSystem::Instance = nullptr;

namespace
{
    // 게임 패드 버튼 : XInput 마스크 <-> 커스텀 VKey
    struct GamepadButton { WORD Mask; USHORT VKey; };
    constexpr GamepadButton Buttons[] = {
        { XINPUT_GAMEPAD_A,              0x0102 },
        { XINPUT_GAMEPAD_B,              0x0103 },
        { XINPUT_GAMEPAD_X,              0x0104 },
        { XINPUT_GAMEPAD_Y,              0x0105 },

        { XINPUT_GAMEPAD_LEFT_SHOULDER,  0x0106 },
        { XINPUT_GAMEPAD_RIGHT_SHOULDER, 0x0107 },

        { XINPUT_GAMEPAD_START,          0x0108 },
        { XINPUT_GAMEPAD_BACK,           0x0109 },

        { XINPUT_GAMEPAD_DPAD_UP,        0x010A },
        { XINPUT_GAMEPAD_DPAD_DOWN,      0x010B },
        { XINPUT_GAMEPAD_DPAD_LEFT,      0x010C },
        { XINPUT_GAMEPAD_DPAD_RIGHT,     0x010D },

        { XINPUT_GAMEPAD_LEFT_THUMB,     0x010E },
        { XINPUT_GAMEPAD_RIGHT_THUMB,    0x010F }
    };

    constexpr USHORT LStickKey = static_cast<USHORT>(XBOX_GAMEPAD::GAMEPAD_LSTICK);
    constexpr USHORT RStickKey = static_cast<USHORT>(XBOX_GAMEPAD::GAMEPAD_RSTICK);
    constexpr USHORT LTriggerKey = static_cast<USHORT>(XBOX_GAMEPAD::GAMEPAD_LEFT_TRIGER);
    constexpr USHORT RTriggerKey = static_cast<USHORT>(XBOX_GAMEPAD::GAMEPAD_RIGHT_TRIGER);

    // 트리거는 누름 기준과 해제 기준을 나눠, 기준값 근처에서 Down / Up 이 반복되지 않게 함
    constexpr float TriggerPressThreshold = 0.20f;
    constexpr float TriggerReleaseThreshold = 0.15f;

    // 원형 Dead Zone : 스틱 벡터의 길이가 DeadZone 이하면 0, 그 위는 0 ~ 1 로 다시 늘려서 돌려줌
    FPVector2 ApplyCircularDeadZone(float X, float Y, float DeadZone, float& OutMagnitude)
    {
        const float Magnitude = sqrtf(X * X + Y * Y);
        if (Magnitude <= DeadZone)
        {
            OutMagnitude = 0.0f;
            return { 0.0f, 0.0f };
        }

        const float Scaled = (std::min)((Magnitude - DeadZone) / (1.0f - DeadZone), 1.0f);
        OutMagnitude = Scaled;
        return { X / Magnitude * Scaled, Y / Magnitude * Scaled };
    }

    float NormalizeThumb(SHORT Value)
    {
        return (std::max)(static_cast<float>(Value) / 32767.0f, -1.0f);
    }

    const FInputValue ZeroValue = { 0.0f, 0.0f, 0.0f, true, 0.0f };
}

FPInputSystem::FPInputSystem()
{
    Instance = this;
}

FPInputSystem::~FPInputSystem()
{
    if (Instance == this) Instance = nullptr;

    for (FComponentInputState* State : States) delete State;
    States.clear();
}

void FPInputSystem::HandleRawInput(LPARAM LParam)
{
    //MCLOG(LogMC,"");

    // 1. 버퍼 크기 조회
    UINT size = 0;
    GetRawInputData(
        (HRAWINPUT)LParam,
        RID_INPUT,
        nullptr,
        &size,
        sizeof(RAWINPUTHEADER)
    );
    if (size == 0)
    {
        MCLOG(ErrorMC, "LParam Size is 0!");
        return;
    }

    // 2. 버퍼 할당 & 데이터 획득
    std::vector<BYTE> buffer(size);
    UINT result = GetRawInputData((HRAWINPUT)LParam, RID_INPUT, buffer.data(), &size, sizeof(RAWINPUTHEADER));
    if (result != size)
    {
        MCLOG(ErrorMC, "GetRawInputData is diffrent size!");
        return; // 크기 불일치 — 오류
    }

    RAWINPUT* raw = reinterpret_cast<RAWINPUT*>(buffer.data());

    switch (raw->header.dwType)
    {
        //마우스
    case RIM_TYPEMOUSE:
        HandleMouseInput(raw);
        break;
        //키보드
    case RIM_TYPEKEYBOARD:
        //MCLOG(LogMC, "RIM_TYPEKEYBOARD Begin");
        HandleKeyboardInput(raw);
        break;
    default:
        MCLOG(ErrorMC, "지원하지 않는 입력!");
        break;
    }
}

void FPInputSystem::PushEvent(USHORT VKey, EKeyState State, const FInputValue& Value)
{
    FKeyInputInfo Event = { VKey, State, Value };
    InputQueue.push(Event);
}

void FPInputSystem::TickInputSystem()
{
    // 1. 지난 Tick 이후 WM_INPUT 으로 들어온 키보드 · 마우스 변화를 이번 프레임의 Down / Up 으로 확정 (지난 프레임 값은 버림)
    //    Gamepad 는 아래에서 직접 채움. 이 값들은 다음 TickInputSystem 까지 유지되므로 World Tick 안에서 읽어도 같은 값임
    for (FKeyState& Key : Keys)
    {
        Key.bDown = Key.bPendingDown;
        Key.bUp = Key.bPendingUp;
        Key.bPendingDown = false;
        Key.bPendingUp = false;
    }

    // 2. Gamepad Polling (프레임당 한 번. 게임 쪽에서 XInputGetState 를 따로 부르지 않음)
    UpdateGamepad();

    // 3. 눌려 있는 키보드 키는 매 프레임 Pressed. 어떤 키가 Pressed 바인딩을 갖는지는 IMC 마다 다르므로 여기서는 모든 키에 대해 만들고
    //    DispatchInput 이 활성 IMC 에서 찾아 실행함 (마우스 버튼은 기존대로 Down / Up 만)
    for (int VKey = 0; VKey < 256; ++VKey)
    {
        if (!Keys[VKey].bHeld) continue;
        if (VKey == VK_LBUTTON || VKey == VK_RBUTTON || VKey == VK_MBUTTON) continue;

        PushEvent(static_cast<USHORT>(VKey), EKeyState::Pressed, Keys[VKey].Value);
    }
}

bool FPInputSystem::IsKeyHeld(USHORT VKey) const
{
    return VKey < KeyStateCount && Keys[VKey].bHeld;
}

bool FPInputSystem::IsKeyDownThisFrame(USHORT VKey) const
{
    return VKey < KeyStateCount && Keys[VKey].bDown;
}

bool FPInputSystem::IsKeyUpThisFrame(USHORT VKey) const
{
    return VKey < KeyStateCount && Keys[VKey].bUp;
}

FInputValue FPInputSystem::GetKeyValue(USHORT VKey) const
{
    return (VKey < KeyStateCount) ? Keys[VKey].Value : FInputValue{};
}

bool FPInputSystem::HasAnyGamepadButtonDown() const
{
    for (USHORT VKey = static_cast<USHORT>(XBOX_GAMEPAD::GAMEPAD_A); VKey <= RTriggerKey; ++VKey)
    {
        if (Keys[VKey].bDown) return true;
    }
    return false;
}

void FPInputSystem::ResetKeyStates()
{
    // 눌려 있던 키보드 · 마우스 입력은 Up 이벤트로 종료해서, 눌린 채 남는 Action 이 없게 함 (Gamepad 는 UpdateGamepad 가 중립으로 처리)
    for (int VKey = 0; VKey < 256; ++VKey)
    {
        FKeyState& Key = Keys[VKey];
        if (!Key.bHeld) continue;

        Key.bHeld = false;
        Key.Value = FInputValue{};
        Key.bPendingUp = true;
        PushEvent(static_cast<USHORT>(VKey), EKeyState::Up, ZeroValue);
    }
}

void FPInputSystem::OnWindowActivated(bool bActive)
{
    bWindowFocused = bActive;
    ResetKeyStates();
}

void FPInputSystem::HandleMouseInput(RAWINPUT* RawInput)
{
    //MCLOG(LogMC, "");

    RAWMOUSE& m = RawInput->data.mouse;

    // 마우스 휠 입력 처리 (세로/가로). usButtonData는 휠 플래그가 설정된 경우에만 유효하며, 부호 있는 델타값이다.
    if (m.usButtonFlags & RI_MOUSE_WHEEL)
    {
        std::cout << "Mouse Wheel" << "\n";
        float WheelValue = static_cast<float>(static_cast<SHORT>(m.usButtonData)) / WHEEL_DELTA;

        FInputValue WheelInputValue = { 0.0f, WheelValue, 0.0f, true, WheelValue };
        PushEvent(static_cast<USHORT>(CUSTOM_MOUSE_INPUT::MOUSE_WHEEL), EKeyState::Pressed, WheelInputValue);
        return;
    }
    else if (m.usButtonFlags & RI_MOUSE_HWHEEL)
    {
        float WheelValue = static_cast<float>(static_cast<SHORT>(m.usButtonData)) / WHEEL_DELTA;

        FInputValue WheelInputValue = { WheelValue, 0.0f, 0.0f, true, WheelValue };
        PushEvent(static_cast<USHORT>(CUSTOM_MOUSE_INPUT::MOUSE_HWHEEL), EKeyState::Pressed, WheelInputValue);
        return;
    }

    bool isAbsolute = (m.usFlags & MOUSE_MOVE_ABSOLUTE) != 0;
    static int  rawDeltaX = 0, rawDeltaY = 0;
    static int  mouseX = 0, mouseY = 0;

    // 마우스 이동 처리. 버튼 상태와 같은 RAWINPUT 메시지에 함께 올 수 있으므로 버튼 분기와 독립적으로 처리한다.
    if (m.lLastX != 0 || m.lLastY != 0)
    {
        if (isAbsolute)
        {
            // 절대좌표 디바이스(터치/RDP 등)는 직전 절대좌표와의 차이를 델타로 사용한다.
            rawDeltaX = static_cast<int>(m.lLastX) - mouseX;
            rawDeltaY = static_cast<int>(m.lLastY) - mouseY;
            mouseX = static_cast<int>(m.lLastX);
            mouseY = static_cast<int>(m.lLastY);
        }
        else
        {
            // 일반 마우스는 lLastX/lLastY 자체가 해당 틱의 상대 이동 델타이다.
            rawDeltaX = static_cast<int>(m.lLastX);
            rawDeltaY = static_cast<int>(m.lLastY);
        }

        FInputValue MoveInputValue = { static_cast<float>(rawDeltaX), static_cast<float>(rawDeltaY), 0.0f, true, 0.0f };
        PushEvent(static_cast<USHORT>(CUSTOM_MOUSE_INPUT::MOUSE_MOVE), EKeyState::Pressed, MoveInputValue);
    }

    USHORT VKey;
    EKeyState ChangedKeyState = EKeyState::None;

    if (m.usButtonFlags & RI_MOUSE_LEFT_BUTTON_DOWN)
    {
        VKey = VK_LBUTTON;
        ChangedKeyState = EKeyState::Down;
    }
    else if (m.usButtonFlags & RI_MOUSE_LEFT_BUTTON_UP)
    {
        VKey = VK_LBUTTON;
        ChangedKeyState = EKeyState::Up;
    }
    else if (m.usButtonFlags & RI_MOUSE_RIGHT_BUTTON_DOWN)
    {
        VKey = VK_RBUTTON;
        ChangedKeyState = EKeyState::Down;
    }
    else if (m.usButtonFlags & RI_MOUSE_RIGHT_BUTTON_UP)
    {
        VKey = VK_RBUTTON;
        ChangedKeyState = EKeyState::Up;
    }
    else if (m.usButtonFlags & RI_MOUSE_MIDDLE_BUTTON_DOWN)
    {
        VKey = VK_MBUTTON;
        ChangedKeyState = EKeyState::Down;
    }
    else if (m.usButtonFlags & RI_MOUSE_MIDDLE_BUTTON_UP)
    {
        VKey = VK_MBUTTON;
        ChangedKeyState = EKeyState::Up;
    }
    else
    {
        return;
    }

    // 클릭 좌표를 현재 클라이언트 영역(해상도) 기준 -1 ~ 1 범위로 정규화한다. (중앙이 0, Y는 위쪽이 +)
    FPGameProjectSetting* GameProjectSetting = static_cast<FPGameProjectSetting*>(FPGameInstance::Get().GetGameProjectSetting());
    HWND hwnd = GameProjectSetting->GetHWND();

    POINT pt;
    GetCursorPos(&pt);
    ScreenToClient(hwnd, &pt);

    // 창 크기 변경(WM_SIZE) 때마다 갱신되는 현재 클라이언트 크기를 사용한다.
    const float HalfWidth = GameProjectSetting->GetDisplayWidth() * 0.5f;
    const float HalfHeight = GameProjectSetting->GetDeisplayHeight() * 0.5f;

    float ValueX = (HalfWidth > 0.0f) ? (pt.x - HalfWidth) / HalfWidth : 0.0f;
    float ValueY = (HalfHeight > 0.0f) ? (pt.y - HalfHeight) / HalfHeight : 0.0f;
    ValueY *= -1;

    FInputValue InputValue = { ValueX, ValueY, 0.0f, true, 0.0f };

    // 마우스 버튼도 키 상태 조회(IsKeyHeld 등)에 반영
    FKeyState& ButtonState = Keys[VKey];
    if (ChangedKeyState == EKeyState::Down)
    {
        ButtonState.bHeld = true;
        ButtonState.bPendingDown = true;
        ButtonState.Value = InputValue;
    }
    else
    {
        ButtonState.bHeld = false;
        ButtonState.bPendingUp = true;
        ButtonState.Value = FInputValue{};
    }

    PushEvent(VKey, ChangedKeyState, InputValue);
}

void FPInputSystem::HandleKeyboardInput(RAWINPUT* RawInput)
{
    //std::cout << "HandleKeyboardInput Begin\n";

    RAWKEYBOARD& KeyBoard = RawInput->data.keyboard;
    USHORT VKey = KeyBoard.VKey;
    USHORT Flags = KeyBoard.Flags;

    bool bIsDown = !(Flags & RI_KEY_BREAK);  // BREAK = keyup

    if (VKey >= 256) return;

    FKeyState& Key = Keys[VKey];
    const FInputValue KeyValue = { 1.0f, 0.0f, 0.0f, true, 1.0f };

    if (Key.bHeld && bIsDown)
    {
        return;     // 키 반복 입력 : 이미 눌려 있음
    }
    else if (!Key.bHeld && bIsDown)
    {
        Key.bHeld = true;
        Key.bPendingDown = true;
        Key.Value = KeyValue;
        PushEvent(VKey, EKeyState::Down, KeyValue);
    }
    else if (Key.bHeld && !bIsDown)
    {
        Key.bHeld = false;
        Key.bPendingUp = true;
        Key.Value = FInputValue{};
        PushEvent(VKey, EKeyState::Up, KeyValue);
    }
    // 눌려 있지 않은데 떼는 입력 (포커스를 잃은 사이에 눌렀던 키) : 무시
}

// Gamepad 한 입력의 상태를 갱신하고 Down / Pressed / Up 이벤트를 만든다.
//  - 디지털 버튼 · 트리거 : 눌린 순간 Down, 눌려 있는 동안 Pressed(값), 뗀 순간 Up
//  - 스틱(축)            : 위와 같고, 중립으로 돌아오면 값 0 인 Pressed 를 한 번 더 보내 이전 이동값이 남지 않게 함
void FPInputSystem::UpdateGamepadKey(USHORT VKey, bool bNowHeld, const FInputValue& HeldValue)
{
    FKeyState& Key = Keys[VKey];
    const bool bWasHeld = Key.bHeld;

    if (bNowHeld)
    {
        Key.bHeld = true;
        Key.Value = HeldValue;

        if (!bWasHeld)
        {
            Key.bDown = true;
            PushEvent(VKey, EKeyState::Down, HeldValue);
        }
        PushEvent(VKey, EKeyState::Pressed, HeldValue);
    }
    else if (bWasHeld)
    {
        Key.bHeld = false;
        Key.Value = FInputValue{};
        Key.bUp = true;

        if (IsAxisKey(VKey)) PushEvent(VKey, EKeyState::Pressed, ZeroValue);
        PushEvent(VKey, EKeyState::Up, ZeroValue);
    }
}

void FPInputSystem::UpdateGamepad()
{
    XINPUT_STATE Raw = {};
    bGamepadConnected = XInputGetState(0, &Raw) == ERROR_SUCCESS;

    // 연결 해제 · 포커스 상실 = 모든 입력이 중립 (눌려 있던 입력은 아래에서 Up 으로 종료됨)
    const bool bActive = bGamepadConnected && bWindowFocused;
    if (!bActive) Raw = {};
    const XINPUT_GAMEPAD& Pad = Raw.Gamepad;

    // 1. Raw 값 -> 입력별 눌림 / 값
    bool bRawHeld[KeyStateCount] = {};
    FInputValue RawValue[KeyStateCount] = {};

    for (const GamepadButton& Button : Buttons)
    {
        bRawHeld[Button.VKey] = (Pad.wButtons & Button.Mask) != 0;
        RawValue[Button.VKey] = { 1.0f, 0.0f, 0.0f, true, 1.0f };
    }

    // 트리거 : 이미 눌려 있으면(무시 중인 입력 포함) 해제 기준, 아니면 누름 기준으로 판단
    {
        const float LT = Pad.bLeftTrigger / 255.0f;
        const float RT = Pad.bRightTrigger / 255.0f;
        const bool bLTActive = Keys[LTriggerKey].bHeld || Keys[LTriggerKey].bGamepadIgnore;
        const bool bRTActive = Keys[RTriggerKey].bHeld || Keys[RTriggerKey].bGamepadIgnore;
        bRawHeld[LTriggerKey] = LT > (bLTActive ? TriggerReleaseThreshold : TriggerPressThreshold);
        bRawHeld[RTriggerKey] = RT > (bRTActive ? TriggerReleaseThreshold : TriggerPressThreshold);
        RawValue[LTriggerKey] = { LT, 0.0f, 0.0f, true, 1.0f };
        RawValue[RTriggerKey] = { RT, 0.0f, 0.0f, true, 1.0f };
    }

    // 스틱 : 원형 Dead Zone, -1 ~ 1
    {
        float LeftMagnitude = 0.0f;
        float RightMagnitude = 0.0f;
        LeftStick = ApplyCircularDeadZone(NormalizeThumb(Pad.sThumbLX), NormalizeThumb(Pad.sThumbLY), XINPUT_GAMEPAD_LEFT_THUMB_DEADZONE / 32767.0f, LeftMagnitude);
        RightStick = ApplyCircularDeadZone(NormalizeThumb(Pad.sThumbRX), NormalizeThumb(Pad.sThumbRY), XINPUT_GAMEPAD_RIGHT_THUMB_DEADZONE / 32767.0f, RightMagnitude);
        bRawHeld[LStickKey] = LeftMagnitude > 0.0f;
        bRawHeld[RStickKey] = RightMagnitude > 0.0f;
        RawValue[LStickKey] = { LeftStick.x, LeftStick.y, 0.0f, true, LeftMagnitude };
        RawValue[RStickKey] = { RightStick.x, RightStick.y, 0.0f, true, RightMagnitude };
    }

    // 2. 연결 · 포커스 복귀 (첫 Polling 포함) : 그 순간 이미 눌려 있던 버튼 · 트리거는 새 입력으로 보지 않고 손을 뗄 때까지 무시
    //    (스틱은 기울여 둔 채 복귀해도 바로 쓸 수 있게 무시하지 않음)
    if (bActive && !bGamepadWasActive)
    {
        for (USHORT VKey = static_cast<USHORT>(XBOX_GAMEPAD::GAMEPAD_A); VKey <= RTriggerKey; ++VKey)
        {
            Keys[VKey].bGamepadIgnore = bRawHeld[VKey];
        }
    }
    bGamepadWasActive = bActive;

    // 3. 상태 갱신 + 이벤트
    for (USHORT VKey = LStickKey; VKey <= RTriggerKey; ++VKey)
    {
        bool bHeld = bRawHeld[VKey];

        FKeyState& Key = Keys[VKey];
        if (Key.bGamepadIgnore)
        {
            if (!bHeld) Key.bGamepadIgnore = false;
            bHeld = false;
        }

        UpdateGamepadKey(VKey, bHeld, RawValue[VKey]);
    }
}

bool FPInputSystem::IsAxisKey(USHORT VKey)
{
    return VKey == LStickKey || VKey == RStickKey;
}

bool FPInputSystem::IsImpulseKey(USHORT VKey)
{
    return VKey == static_cast<USHORT>(CUSTOM_MOUSE_INPUT::MOUSE_WHEEL)
        || VKey == static_cast<USHORT>(CUSTOM_MOUSE_INPUT::MOUSE_HWHEEL)
        || VKey == static_cast<USHORT>(CUSTOM_MOUSE_INPUT::MOUSE_MOVE);
}

// ----------------------------------------------------------------------
// InputComponent 등록 · IMC 관리
// ----------------------------------------------------------------------

FPInputSystem::FComponentInputState* FPInputSystem::FindState(FPInputComponent* Component) const
{
    for (FComponentInputState* State : States)
    {
        if (State->Component == Component) return State;
    }
    return nullptr;
}

void FPInputSystem::RegisterInputComponent(FPInputComponent* InputComponent)
{
    if (InputComponent == nullptr || FindState(InputComponent) != nullptr) return;

    FComponentInputState* State = new FComponentInputState();
    State->Component = InputComponent;
    States.push_back(State);
}

void FPInputSystem::UnregisterInputComponent(FPInputComponent* InputComponent)
{
    for (auto Iter = States.begin(); Iter != States.end(); ++Iter)
    {
        if ((*Iter)->Component == InputComponent)
        {
            delete *Iter;
            States.erase(Iter);
            return;
        }
    }
}

void FPInputSystem::SortContexts(FComponentInputState& State) const
{
    std::stable_sort(State.Contexts.begin(), State.Contexts.end(), [](const FActiveMappingContext& A, const FActiveMappingContext& B)
        {
            if (A.Priority != B.Priority) return A.Priority > B.Priority;
            return A.ActivationOrder > B.ActivationOrder;
        });
}

void FPInputSystem::AddMappingContext(FPInputComponent* Owner, FPInputMappingContext* Context, int Priority, EInputContextPolicy Policy)
{
    FComponentInputState* State = FindState(Owner);
    if (State == nullptr || Context == nullptr) return;

    // 중복 활성화 금지 : 이미 켜져 있으면 Priority · Policy 만 갱신
    for (FActiveMappingContext& Active : State->Contexts)
    {
        if (Active.Context != Context) continue;

        if (Active.Priority != Priority || Active.Policy != Policy)
        {
            Active.Priority = Priority;
            Active.Policy = Policy;
            SortContexts(*State);
            MarkRevalidate(*State);
        }
        return;
    }

    FActiveMappingContext NewContext;
    NewContext.Context = Context;
    NewContext.Priority = Priority;
    NewContext.Policy = Policy;
    NewContext.ActivationOrder = ++State->NextActivationOrder;
    State->Contexts.push_back(NewContext);
    SortContexts(*State);
    MarkRevalidate(*State);
}

void FPInputSystem::RemoveMappingContext(FPInputComponent* Owner, FPInputMappingContext* Context)
{
    FComponentInputState* State = FindState(Owner);
    if (State == nullptr) return;

    for (auto Iter = State->Contexts.begin(); Iter != State->Contexts.end(); ++Iter)
    {
        if (Iter->Context == Context)
        {
            State->Contexts.erase(Iter);
            MarkRevalidate(*State);
            return;
        }
    }
}

void FPInputSystem::ClearMappingContexts(FPInputComponent* Owner)
{
    FComponentInputState* State = FindState(Owner);
    if (State == nullptr || State->Contexts.empty()) return;

    State->Contexts.clear();
    MarkRevalidate(*State);
}

bool FPInputSystem::HasMappingContext(FPInputComponent* Owner, FPInputMappingContext* Context) const
{
    const FComponentInputState* State = FindState(Owner);
    if (State == nullptr) return false;

    for (const FActiveMappingContext& Active : State->Contexts)
    {
        if (Active.Context == Context) return true;
    }
    return false;
}

void FPInputSystem::CancelActiveActions(FPInputComponent* Owner)
{
    FComponentInputState* State = FindState(Owner);
    if (State == nullptr || State->ActiveActions.empty()) return;

    State->bCancelAllPending = true;
    if (!bDispatching) Revalidate(Owner);
}

void FPInputSystem::UnbindObject(void* BindObj)
{
    for (FComponentInputState* State : States)
    {
        State->Component->UnbindObject(BindObj);
    }
}

// ----------------------------------------------------------------------
// IA 검색 · 실행
// ----------------------------------------------------------------------

// Priority 가 높은 IMC 부터 검색. 매핑이 있으면 거기서 소비하고, Exclusive 면 매핑이 없어도 하위로 넘기지 않음
FPInputSystem::FResolvedMapping FPInputSystem::Resolve(const FComponentInputState& State, USHORT VKey) const
{
    FResolvedMapping Result;

    for (const FActiveMappingContext& Active : State.Contexts)
    {
        if (Active.Context->SearchMappingInfo(VKey, Result.IAName, Result.Modify))
        {
            Result.bMapped = true;
            return Result;
        }

        if (Active.Policy == EInputContextPolicy::Exclusive)
        {
            break;
        }
    }

    return Result;
}

// IMC 가 바뀐 뒤 눌려 있던 입력을 다시 검증해 더 이상 같은 IA 로 이어지지 않는 입력을 종료
//  - 디지털 입력 : 이전 IA 에 Up(0). 손을 뗄 때까지 이 입력은 어떤 IA 에도 전달되지 않음 (Down 이 새로 들어와야 다시 처리)
//  - 스틱(축)    : 이전 IA 에 0 (Pressed + Up). 새 IMC 의 매핑으로는 다음 프레임 Pressed 부터 이어짐
void FPInputSystem::MarkRevalidate(FComponentInputState& State)
{
    State.bRevalidatePending = true;

    // 이벤트 처리 중에는 콜백 실행 중일 수 있으므로 안전한 경계(이벤트 하나를 다 처리한 뒤)에서 FlushPending 이 처리함
    if (!bDispatching) Revalidate(State.Component);
}

void FPInputSystem::Revalidate(FPInputComponent* Component)
{
    FComponentInputState* State = FindState(Component);
    if (State == nullptr || State->bInRevalidate) return;

    State->bInRevalidate = true;

    while (true)
    {
        State = FindState(Component);
        if (State == nullptr) return;		// 콜백 중 해제됨 (상태도 함께 사라짐)
        if (!State->bRevalidatePending && !State->bCancelAllPending) break;

        const bool bCancelAll = State->bCancelAllPending;
        State->bRevalidatePending = false;
        State->bCancelAllPending = false;

        // 상태를 먼저 정리한 뒤 콜백을 실행 (콜백이 IMC 를 바꿔도 안전하도록)
        std::vector<FActiveAction> Canceled;
        for (auto Iter = State->ActiveActions.begin(); Iter != State->ActiveActions.end();)
        {
            bool bKeep = !bCancelAll;
            if (bKeep)
            {
                const FResolvedMapping Resolved = Resolve(*State, Iter->VKey);
                bKeep = Resolved.bMapped && Resolved.IAName == Iter->IAName;
                if (bKeep) Iter->Modify = Resolved.Modify;
            }

            if (bKeep)
            {
                ++Iter;
            }
            else
            {
                Canceled.push_back(*Iter);
                Iter = State->ActiveActions.erase(Iter);
            }
        }

        for (const FActiveAction& Action : Canceled)
        {
            if (FindState(Component) == nullptr) return;

            if (IsAxisKey(Action.VKey)) Component->ExecuteAction(Action.IAName, EKeyState::Pressed, ZeroValue);
            Component->ExecuteAction(Action.IAName, EKeyState::Up, ZeroValue);
        }
    }

    State->bInRevalidate = false;
}

void FPInputSystem::FlushPending()
{
    std::vector<FPInputComponent*> Pending;
    for (const FComponentInputState* State : States)
    {
        if (State->bRevalidatePending || State->bCancelAllPending) Pending.push_back(State->Component);
    }

    for (FPInputComponent* Component : Pending)
    {
        Revalidate(Component);
    }
}

void FPInputSystem::DispatchInput()
{
    if (bDispatching) return;
    bDispatching = true;

    DispatchEvents.clear();
    while (!InputQueue.empty())
    {
        DispatchEvents.push_back(InputQueue.front());
        InputQueue.pop();
    }

    if (!DispatchEvents.empty())
    {
        // 콜백이 Controller 를 지우거나 만들 수 있으므로 목록을 복사해 두고, 하나 처리할 때마다 아직 등록돼 있는지 확인함
        std::vector<FPInputComponent*> Components;
        Components.reserve(States.size());
        for (const FComponentInputState* State : States) Components.push_back(State->Component);

        for (FPInputComponent* Component : Components)
        {
            if (FindState(Component) == nullptr) continue;
            DispatchToComponent(Component);
        }
    }

    FlushPending();
    bDispatching = false;
}

// 한 InputComponent 에 이번 프레임의 이벤트를 전달
//  ModeTransition -> ModifierTransition -> NormalAction 순서로 세 번 훑으며, 각 이벤트는 "그 시점의 활성 IMC" 로 검색함
//  (LT Down 으로 조준 IMC 가 켜지면, 같은 프레임의 RT 는 NormalAction 단계에서 조준 IMC 로 다시 검색됨.
//   Start 로 Menu IMC 가 켜지면 같은 프레임의 RT 는 Menu 에서 차단됨)
void FPInputSystem::DispatchToComponent(FPInputComponent* Component)
{
    DispatchHandled.assign(DispatchEvents.size(), 0);

    for (int Group = static_cast<int>(EInputProcessGroup::ModeTransition); Group <= static_cast<int>(EInputProcessGroup::NormalAction); ++Group)
    {
        for (size_t i = 0; i < DispatchEvents.size(); ++i)
        {
            if (DispatchHandled[i]) continue;

            FComponentInputState* State = FindState(Component);
            if (State == nullptr) return;		// 콜백 중 해제됨

            const FKeyInputInfo Event = DispatchEvents[i];
            const FResolvedMapping Resolved = Resolve(*State, Event.VKey);

            // 매핑이 없거나 하위로 차단된 입력은 NormalAction 단계에서 소비함
            const int EventGroup = Resolved.bMapped ? static_cast<int>(Resolved.Modify.Group) : static_cast<int>(EInputProcessGroup::NormalAction);
            if (EventGroup != Group) continue;

            DispatchHandled[i] = 1;
            ProcessEvent(*State, Event, Resolved);		// 이 호출 뒤에는 State 를 다시 쓰지 않음 (콜백이 지울 수 있음)

            FlushPending();								// 이벤트 하나를 다 처리한 안전한 경계 : 콜백이 바꾼 IMC 를 반영해 눌려 있던 입력을 종료
        }
    }
}

void FPInputSystem::ProcessEvent(FComponentInputState& State, const FKeyInputInfo& Event, const FResolvedMapping& Resolved)
{
    if (!Resolved.bMapped || Event.KeyState == EKeyState::None) return;

    FPInputComponent* Component = State.Component;
    const USHORT VKey = Event.VKey;

    if (!IsImpulseKey(VKey))
    {
        // 활성 입력 추적 : IMC 가 바뀔 때 종료해야 할 입력을 알기 위해 (Component 가 지워져도 안전하게 상태를 먼저 갱신)
        auto Entry = std::find_if(State.ActiveActions.begin(), State.ActiveActions.end(), [VKey](const FActiveAction& Action) { return Action.VKey == VKey; });
        const bool bHasEntry = Entry != State.ActiveActions.end();

        switch (Event.KeyState)
        {
        case EKeyState::Down:
            if (bHasEntry)
            {
                Entry->IAName = Resolved.IAName;
                Entry->Modify = Resolved.Modify;
            }
            else
            {
                State.ActiveActions.push_back({ VKey, Resolved.IAName, Resolved.Modify });
            }
            break;

        case EKeyState::Pressed:
            if (bHasEntry)
            {
                Entry->IAName = Resolved.IAName;
                Entry->Modify = Resolved.Modify;
            }
            else if (IsAxisKey(VKey))
            {
                State.ActiveActions.push_back({ VKey, Resolved.IAName, Resolved.Modify });	// 스틱은 IMC 가 바뀐 뒤에도 Pressed 로 이어짐
            }
            else
            {
                return;		// Down 을 받은 적 없는 버튼 (IMC 전환 때 종료됐거나 막힌 채 눌린 버튼) : 다시 누를 때까지 무시
            }
            break;

        case EKeyState::Up:
            if (!bHasEntry) return;		// 위와 같은 이유로 Up 도 무시
            State.ActiveActions.erase(Entry);
            break;

        default:
            return;
        }
    }

    const FInputValue Value = FPInputMappingContext::ApplyModify(Event.InputValue, Resolved.Modify);
    Component->ExecuteAction(Resolved.IAName, Event.KeyState, Value);
}
