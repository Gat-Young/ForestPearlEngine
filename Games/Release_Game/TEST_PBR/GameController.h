#pragma once
#include "ForestPearlEngine/FPAController.h"

struct FInputValue;

class GameController : public FPAController
{
	public :
		virtual void Initialize() override;
		virtual void BeginPlay() override;
		virtual void Tick() override;

		// TFGH 입력을 받아 레벨의 ASphere에 그대로 전달 (ASphere는 Pawn이 아니라 직접 BindMethod를 받지 못함)
		void RotateSphere(FInputValue Value);

		// F1 : ASphere의 모델을 일반 구 / 현재(Substance) 모델로 전환
		void ToggleSphereModel(FInputValue Value);
};
