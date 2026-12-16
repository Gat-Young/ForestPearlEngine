#include "Input_Camera.h"
#include "../Ship.h"
#include "ForestPearlEngine/Object/Components/InputComponent.h"

void Input_Camera::Setup(FPInputComponent& Input, Ship* Pawn)
{
	FModifyInfo ModifyInfoA = { ESwizzle::XYZ , ENegative::Negative };
	FModifyInfo ModifyInfoD = { ESwizzle::XYZ , ENegative::Positive };
	FModifyInfo ModifyInfoW = { ESwizzle::YZX , ENegative::Positive };
	FModifyInfo ModifyInfoS = { ESwizzle::YZX , ENegative::Negative };
	FModifyInfo Trigger = { ESwizzle::XYZ , ENegative::Positive };

	// 1) 키 등록 : Pressed 바인딩은 "연결하는 순간" 등록된 키를 모아 두므로 반드시 먼저
	//회전 : ← → = YAW / ↑ ↓ = PITCH
	Input.AddMappingKey("IA_SetMoveCamera", VK_UP, ModifyInfoW);
	Input.AddMappingKey("IA_SetMoveCamera", VK_LEFT, ModifyInfoA);
	Input.AddMappingKey("IA_SetMoveCamera", VK_DOWN, ModifyInfoS);
	Input.AddMappingKey("IA_SetMoveCamera", VK_RIGHT, ModifyInfoD);
	Input.AddMappingKey("IA_SetMoveCamera", static_cast<USHORT>(XBOX_GAMEPAD::GAMEPAD_RSTICK), ModifyInfoD);

	//회전 : 마우스 이동 (기본 = 항상, ; 로 오른쪽 버튼 누른 채만 ↔ 항상)
	Input.AddMappingKey("IA_MouseLook", static_cast<USHORT>(CUSTOM_MOUSE_INPUT::MOUSE_MOVE), Trigger);
	Input.AddMappingKey("IA_ToggleMouseLookButton", VK_OEM_1, Trigger);	// ; 키

	//거리 : 마우스 휠
	Input.AddMappingKey("IA_ZoomCamera", static_cast<USHORT>(CUSTOM_MOUSE_INPUT::MOUSE_WHEEL), ModifyInfoA);

	//모드 · 리셋
	Input.AddMappingKey("IA_ToggleCameraMode", 'T', Trigger);	//오른Shift + T (Shift 는 Ship::ToggleCameraMode 에서 확인). Tab = 누르는 동안 화면 중심 모드 (PlayerAim)
	Input.AddMappingKey("IA_ResetView", VK_F9, Trigger);

	// 2) Ship 함수 연결
	Input.BindMethod("IA_SetMoveCamera", Pawn, EKeyState::Pressed, &Ship::CameraMove);
	Input.BindMethod("IA_MouseLook", Pawn, EKeyState::Pressed, &Ship::CameraMouseLook);
	Input.BindMethod("IA_ToggleMouseLookButton", Pawn, EKeyState::Down, &Ship::ToggleMouseLookButton);
	Input.BindMethod("IA_ZoomCamera",Pawn, EKeyState::Pressed, &Ship::CameraZoom);
	Input.BindMethod("IA_ToggleCameraMode", Pawn, EKeyState::Down, &Ship::ToggleCameraMode);
	Input.BindMethod("IA_ResetView", Pawn, EKeyState::Down, &Ship::ResetView);
}
