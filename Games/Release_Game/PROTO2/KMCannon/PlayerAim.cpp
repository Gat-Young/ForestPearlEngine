#include "PlayerAim.h"
#include <Windows.h>

namespace
{
	//키 (키 JSON 없이 여기 한 곳에 모음)
	const int KEY_MODE_MOD = VK_RSHIFT;	//오른Shift + T : 발사 모드 순환
	const int KEY_MODE_CYCLE = 'T';
	const int KEY_SCREEN_HOLD = 'Q';	//누르는 동안 화면 중심 모드 (왼Ctrl + Q = 카메라 피벗 조정이라 그때는 무시)

	bool IsKeyHeld(int VKey)
	{
		return (GetAsyncKeyState(VKey) & 0x8000) != 0;
	}
}

void PlayerAim::Update()
{
	bool bHeld = IsKeyHeld(KEY_MODE_MOD) && IsKeyHeld(KEY_MODE_CYCLE);
	if (bHeld && !bCycleHeld)
	{
		Mode = (EFireMode)(((int)Mode + 1) % (int)EFireMode::COUNT);
	}
	bCycleHeld = bHeld;
}

EFireMode PlayerAim::GetMode() const
{
	if (IsKeyHeld(KEY_SCREEN_HOLD) && !IsKeyHeld(VK_LCONTROL))
	{
		return EFireMode::Screen;
	}
	return Mode;
}

const wchar_t* PlayerAim::GetModeName(EFireMode M)
{
	static const wchar_t* NAME[] = { L"기본", L"타겟", L"자동", L"화면" };
	static_assert(sizeof(NAME) / sizeof(NAME[0]) == (int)EFireMode::COUNT, "NAME 줄 수 = EFireMode 개수");
	return NAME[(int)M];
}
