#pragma once

class FPInputComponent;
class Ship;

//////////////////////////////////////////////////////////////////////////////
//
// 카메라 키 입력 창구 (Input_KMCannon 과 같은 방식, 대포 키는 그쪽)
//
//  키 등록 + Ship 함수 연결을 한 번에. Ship::Initialize 에서 한 줄
//    Input_Camera::Setup(Controller->GetInputComponent(), this);
//    화살표 · 오른쪽 스틱  : 카메라 회전      (IA_SetMoveCamera    → Ship::CameraMove)
//    마우스 이동            : 카메라 회전      (IA_MouseLook        → Ship::CameraMouseLook)
//    ;                      : 마우스 회전 = 항상 ↔ 오른쪽 버튼 누른 채만 (IA_ToggleMouseLookButton)
//    마우스 휠              : 카메라 거리     (IA_ZoomCamera       → Ship::CameraZoom)
//    Tab                    : 3인칭 ↔ 1인칭 (모드만, 위치 그대로)   (IA_ToggleCameraMode → Ship::ToggleCameraMode)
//    V 누른 채 1 ~ 6        : 지금 모드의 카메라 위치   (숫자 키는 대포 액션에 묶여 있어 Ship::CannonInput 에서 나눔)
//    F9                     : 배·카메라 처음 상태 (IA_ResetView    → Ship::ResetView)
//
//  ※ 왼Shift + ↑↓ = 스프링암 길이 (Ship::CameraMove), 왼Shift + QWEASD = 회전 중심 (매핑 없이 GetAsyncKeyState)
//
namespace Input_Camera
{
	void Setup(FPInputComponent& Input, Ship* Pawn);
}
