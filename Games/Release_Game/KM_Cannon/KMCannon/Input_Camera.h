#pragma once

class FPInputComponent;
class Ship;

//////////////////////////////////////////////////////////////////////////////
//
// 카메라 키 입력 창구 (Input_KMCannon 과 같은 방식, 대포 키는 그쪽)
//
//  키 등록 + Ship 함수 연결을 한 번에. Ship::Initialize 에서 한 줄
//    Input_Camera::Setup(Controller->GetInputComponent(), this);
//    W A S D · 오른쪽 스틱 : 카메라 회전      (IA_SetMoveCamera    → Ship::CameraMove)
//    마우스 휠              : 카메라 거리      (IA_ZoomCamera       → Ship::CameraZoom)
//    Tab                    : 3인칭 ↔ 1인칭   (IA_ToggleCameraMode → Ship::ToggleCameraMode)
//    F9                     : 배·카메라 처음 상태 (IA_ResetView    → Ship::ResetView)
//
//  ※ 왼Shift 조정 키(↑↓ · QWEASD)는 매핑 없이 Ship 이 GetAsyncKeyState 로 직접 읽음
//
namespace Input_Camera
{
	void Setup(FPInputComponent& Input, Ship* Pawn);
}
