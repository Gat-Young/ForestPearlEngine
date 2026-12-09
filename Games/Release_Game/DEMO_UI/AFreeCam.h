#pragma once
#include "ForestPearlEngine/Object/FPPawn.h"
#include "ForestPearlEngine/Systems/KeyStateEnum.h"
#include "ForestPearlEngine/Define/FPMath.h"

struct FInputValue;
class FPSpringArmComponent;
class FPCameraComponent;

// 자유 비행 카메라 Pawn: WASD로 보는 방향 기준 이동, IJKL로 카메라 회전
class AFreeCam : public FPPawn
{
	private:
		FPSpringArmComponent* SpringArm;
		FPCameraComponent* FreeCamCamera;

	public:
		AFreeCam() = default;
		virtual void Initialize() override;
		virtual void BeginPlay() override;
		virtual void Tick() override;

		void Move(FInputValue Value);
		void CameraMove(FInputValue Value);
};
