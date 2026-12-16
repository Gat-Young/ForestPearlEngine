#pragma once
#include "ForestPearlEngine/FPAController.h"

struct FInputValue;

class GameController : public FPAController
{
	private :
		// F3로 토글 : true면 배 아래 PlanarReflection(AReflectionFloor) On
		bool bReflectionOn = false;

	public :
		virtual void Initialize() override;
		virtual void BeginPlay() override;
		virtual void Tick() override;

		// F3 : 배 아래 PlanarReflection On/Off 토글
		void ToggleReflection(FInputValue Value);
};
