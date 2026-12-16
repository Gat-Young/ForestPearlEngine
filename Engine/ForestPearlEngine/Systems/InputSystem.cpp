#include "InputSystem.h"
#include "../MCLOG.h"
#include "../FPGameInstance.h"
#include "../FPGameProjectSetting.h"
#include "../Object/Components/InputMappingContext.h"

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

void FPInputSystem::TickInputSystem()
{
    //HWND hwnd = GetActiveWindow();
    //bool bIsActive = (hwnd == GetForegroundWindow());
    //if (!bIsActive)
    //{
    //    for (bool& AllKeys : KeyStates)
    //    {
    //        AllKeys = false;
    //    }
    //    return;
    //}

    for (USHORT Key : CheckPressedKeys)
    {
        if (bIsKeyDown(Key))
        {
            FInputValue InputValue = { 1.0f, 0.0f, 0.0f, true, 1.0f };
            FKeyInputInfo PressedKeyEvent = { Key, EKeyState::Pressed, InputValue };
            InputQueue.push(PressedKeyEvent);
        }
    }

    HandleGamepadInput();
}

bool FPInputSystem::bIsKeyDown(USHORT VKey)
{
    if (VKey < 256)
    {
        return KeyStates[VKey];
    }
    else
    {
        return false;
    }
}

void FPInputSystem::ResetKeyStates()
{
    for (bool& AllKeys : KeyStates)
    {
        AllKeys = false;
    }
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
        FKeyInputInfo WheelKeyInputInfo = { static_cast<USHORT>(CUSTOM_MOUSE_INPUT::MOUSE_WHEEL), EKeyState::Pressed, WheelInputValue };
        InputQueue.push(WheelKeyInputInfo);
        return;
    }
    else if (m.usButtonFlags & RI_MOUSE_HWHEEL)
    {
        float WheelValue = static_cast<float>(static_cast<SHORT>(m.usButtonData)) / WHEEL_DELTA;

        FInputValue WheelInputValue = { WheelValue, 0.0f, 0.0f, true, WheelValue };
        FKeyInputInfo WheelKeyInputInfo = { static_cast<USHORT>(CUSTOM_MOUSE_INPUT::MOUSE_HWHEEL), EKeyState::Pressed, WheelInputValue };
        InputQueue.push(WheelKeyInputInfo);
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
        FKeyInputInfo MoveKeyInputInfo = { static_cast<USHORT>(CUSTOM_MOUSE_INPUT::MOUSE_MOVE), EKeyState::Pressed, MoveInputValue };
        InputQueue.push(MoveKeyInputInfo);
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

    FKeyInputInfo KeyInputInfo = { VKey, ChangedKeyState, InputValue };
    InputQueue.push(KeyInputInfo);
}

void FPInputSystem::HandleKeyboardInput(RAWINPUT* RawInput)
{
    //std::cout << "HandleKeyboardInput Begin\n";

    RAWKEYBOARD& KeyBoard = RawInput->data.keyboard;
    USHORT VKey = KeyBoard.VKey;
    USHORT Flags = KeyBoard.Flags;

    bool bIsDown = !(Flags & RI_KEY_BREAK);  // BREAK = keyup

    if (VKey < 256)
    {
        EKeyState ChangedKeyState = EKeyState::None;

        if (KeyStates[VKey] == true && bIsDown == true)
        {
            //ChangedKeyState = EKeyState::Pressed;
            return;
        }
        else if (KeyStates[VKey] == false && bIsDown == true)
        {
            ChangedKeyState = EKeyState::Down;
        }
        else if (KeyStates[VKey] == true && bIsDown == false)
        {
            ChangedKeyState = EKeyState::Up;
        }

        FInputValue InputValue = { 1.0f, 0.0f, 0.0f, true, 1.0f };
        FKeyInputInfo KeyInputInfo = { VKey, ChangedKeyState, InputValue };

        InputQueue.push(KeyInputInfo);
        KeyStates[VKey] = bIsDown;
    }
}

void FPInputSystem::HandleGamepadInput()
{
    XINPUT_STATE state = {};
    if (XInputGetState(0, &state) != ERROR_SUCCESS)
        return;

    // 버튼 처리 (8개 버튼만 우선 예시: A, B, X, Y, LB, RB, Start, Back, Dpad_UP, Dpad_DOWN, Dpad_LEFT, D_Pad_RIGHT, L-Stick_Button, R-Stick_Button)
    struct { WORD Mask; USHORT VKey; } Buttons[] = {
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
    for (auto& btn : Buttons)
    {
        bool bIsDown = (state.Gamepad.wButtons & btn.Mask) != 0;
        bool bWasDown = (PrevGamepadState.Gamepad.wButtons & btn.Mask) != 0;

        EKeyState ChangedKeyState = EKeyState::None;
        if (!bWasDown && bIsDown)
        {
            ChangedKeyState = EKeyState::Down;
        }
        else if (bWasDown && !bIsDown)
        {
            ChangedKeyState = EKeyState::Up;
        }
        else if (bWasDown && bIsDown)
        {
            ChangedKeyState = EKeyState::Pressed;
        }
        else
        {
            continue;
        }

        FInputValue InputValue = { 1.0f, 0.0f, 0.0f, true, 1.0f };
        FKeyInputInfo KeyInputInfo = { btn.VKey, ChangedKeyState, InputValue };
        //MCLOG(LogMC, "VKey : %d", btn.VKey);
        InputQueue.push(KeyInputInfo);
    }

    // 왼쪽 스틱 처리
    float LX = state.Gamepad.sThumbLX / 32767.0f;
    float LY = state.Gamepad.sThumbLY / 32767.0f;

    if (fabsf(LX) > 0.1f || fabsf(LY) > 0.1f) // 데드존
    {
        FInputValue InputValue = { LX, LY, 0.0f, true, 1.0f };
        FKeyInputInfo KeyInputInfo = { 0x100, EKeyState::Pressed, InputValue }; // 스틱용 VKey 임시값
        //MCLOG(LogMC, "");
        InputQueue.push(KeyInputInfo);
    }

    // 오른쪽 스틱 처리
    float RX = state.Gamepad.sThumbRX / 32767.0f;
    float RY = state.Gamepad.sThumbRY / 32767.0f;

    if (fabsf(RX) > 0.1f || fabsf(RY) > 0.1f) // 데드존
    {
        FInputValue InputValue = { RX, RY, 0.0f, true, 1.0f };
        FKeyInputInfo KeyInputInfo = { 0x101, EKeyState::Pressed, InputValue }; // 스틱용 VKey 임시값
        //MCLOG(LogMC, "R Stick Trigger");
        InputQueue.push(KeyInputInfo);
    }

    // 왼쪽 트리거 처리
    float LT = state.Gamepad.bLeftTrigger / 255.0f;
    if (LT > XINPUT_GAMEPAD_TRIGGER_THRESHOLD / 255.0f)
    {
        FInputValue InputValue = { LT, 0.0f, 0.0f, true, 1.0f };
        FKeyInputInfo KeyInputInfo = { 0x0110, EKeyState::Pressed, InputValue };
        InputQueue.push(KeyInputInfo);
    }

    //오른쪽 트리거 처리
    float RT = state.Gamepad.bRightTrigger / 255.0f;
    if(RT > XINPUT_GAMEPAD_TRIGGER_THRESHOLD / 255.0f)
    {
        FInputValue InputValue = { RT, 0.0f, 0.0f, true, 1.0f };
        FKeyInputInfo KeyInputInfo = { 0x0111, EKeyState::Pressed, InputValue };
        InputQueue.push(KeyInputInfo);
    }

    PrevGamepadState = state;
}
