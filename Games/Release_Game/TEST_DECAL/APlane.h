#pragma once
#include "ForestPearlEngine/Object/Actor.h"

class FPStaticMeshComponent;

// 바닥으로 사용하는 평면 Actor (Decal을 투영받는 대상)
class APlane : public FPActor
{
	private:
		FPStaticMeshComponent* PlaneMesh;

	public:
		APlane() = default;
		virtual void Initialize() override;
		virtual void BeginPlay() override;
		virtual void Tick() override;
};
