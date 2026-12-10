#pragma once
#include "ForestPearlEngine/FPAController.h"

struct FInputValue;

class GameController : public FPAController
{
	public :
			virtual void Initialize() override;
			virtual void BeginPlay() override;
			virtual void Tick() override;

			// 좌우 방향키 : Cannon의 x축 이동
			void MoveCannon(FInputValue Value);

			// Space : Cannon 발사
			void FireCannon(FInputValue Value);
};
