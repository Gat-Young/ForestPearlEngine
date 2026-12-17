#pragma once
#include "ForestPearlEngine/Object/FPPawn.h"
#include "ForestPearlEngine/Define/FPMath.h"

class FPCameraComponent;

class FreeCamPawn : public FPPawn
{
public:
	void Initialize() override;
	void BeginPlay() override {}
	void ActivateFrom(FPCameraComponent* Source);
	void Deactivate();
	void MoveCamera(const FPVector2& Left, const FPVector2& Right, float RealDelta);

private:
	FPCameraComponent* Camera = nullptr;
};
