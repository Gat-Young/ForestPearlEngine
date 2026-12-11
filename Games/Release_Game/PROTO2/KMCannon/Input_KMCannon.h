#pragma once
#include "ForestPearlEngine/Object/Components/InputComponent.h"

class ShipWeapons;
struct FPVector3;

//////////////////////////////////////////////////////////////////////////////
//
// KMCannon 키 입력 창구 (Loader_KMCannon · API_KMCannon 과 같은 방식)
//
//  키 배치 · 연결 · 키 조합 해석은 여기서 정함. 무엇을 쏠지는 ShipWeapons. Ship 은 아래 두 줄만 가짐
//    1) Initialize : Input_KMCannon::Setup(Controller->GetInputComponent(), this, &Ship::CannonInput);
//    2) 멤버 함수  : void CannonInput(FInputValue) { Input_KMCannon::OnKeyDown(Weapons); }
//
//  ※ 엔진 입력은 "컨트롤러(또는 빙의한 폰) 의 멤버 함수" 에만 이벤트를 보냄
//     (FPInputComponent : BindObj 가 PlayerController / PossessedPawn 이 아니면 건너뜀)
//     → 빙의한 폰(Ship) 에 받는 함수 하나는 꼭 있어야 하고, 그 함수는 여기로 넘기기만 함
//
//  키 (전부 IA_NAME 하나로 묶고, 눌린 순간 어떤 키가 눌려 있는지 보고 나눔)
//    Enter 누른 채 1 / 2 / 3 : 배 전체 / 왼쪽 / 오른쪽 일제 사격 (포구마다 빛)
//    Enter 누른 채 4 / 5 / 6 : 위와 같은데 빛 없이 (섬광 · 연기 · 포탄만)
//    Space                   : 카메라가 보는 쪽 포만 발사 (빛 없이)
//    Enter 만                : 아무것도 안 함 (로비 · 결과에서는 KMGameMode::OnKey 가 먼저 가져감)
//    P 누른 채 1 ~ 7         : 게임 상태 강제 SET (KMGameMode::OnKey). 7 은 이것만 씀 (발사 표에 없음)
//
//  카메라 키 (F9 · 오른Shift + T · 휠 · W A S D) 는 Input_Camera 에서
//
//  ※ 엔진은 키 하나에 액션 하나 (먼저 등록한 것이 이김) → 다른 곳에서 Enter · 1 ~ 6 을 쓰면 안 됨
//     V + 숫자 (카메라 위치) 는 이 액션으로 들어온 걸 Ship::CannonInput 이 먼저 가로챔
//
namespace Input_KMCannon
{
	extern const char* IA_NAME;

	void AddMappings(FPInputComponent& Input);	//Enter · 1 ~ 7 · Space → IA_NAME
	int OnKeyDown(ShipWeapons& Weapons, const FPVector3& LookTarget);	//IA_NAME 의 Down 에서 부름 → 눌린 조합대로 Weapons.Fire (Space = LookTarget 쪽), 쏜 개수 반환

	//연결 + 키 등록 한 번에. 컨트롤러 타입은 몰라도 되게 템플릿 (BindMethod 가 템플릿이라 헤더에 둠)
	template<typename TController>
	void Setup(FPInputComponent& Input, TController* Controller, void(TController::* OnKey)(FInputValue))
	{
		Input.BindMethod(IA_NAME, Controller, EKeyState::Down, OnKey);
		AddMappings(Input);
	}
}
