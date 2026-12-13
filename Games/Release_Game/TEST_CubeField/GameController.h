#pragma once
#include "ForestPearlEngine/FPAController.h"

struct FInputValue;

class GameController : public FPAController
{
	private :
		// true면 합쳐진 Mesh(ACubeFieldMesh) 표시, false면 169개의 개별 Cube 표시
		bool bCubeFieldMerged = false;

	public :
		virtual void Initialize() override;
		virtual void BeginPlay() override;
		virtual void Tick() override;

		void ToggleCubeFieldMesh(FInputValue Value);
};
