#pragma once
#include "ForestPearlEngine/FPAController.h"

struct FInputValue;

class GameController : public FPAController
{
	public :
		virtual void Initialize() override;
		virtual void BeginPlay() override;
		virtual void Tick() override;

		// 방향키 입력을 받아 레벨의 ADecal에 그대로 전달 (ADecal은 Pawn이 아니라 직접 BindMethod를 받지 못함)
		void MoveDecal(FInputValue Value);
};
