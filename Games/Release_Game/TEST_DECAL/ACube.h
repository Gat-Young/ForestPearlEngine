#pragma once
#include "ForestPearlEngine/Object/Actor.h"

class FPStaticMeshComponent;

// 바닥 위에 세워 둘 장애물용 큐브 Actor
class ACube : public FPActor
{
	private:
		FPStaticMeshComponent* CubeMesh;

	public:
		ACube() = default;
		virtual void Initialize() override;
		virtual void BeginPlay() override;
		virtual void Tick() override;
};
