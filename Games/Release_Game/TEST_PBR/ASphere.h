#pragma once
#include "ForestPearlEngine/Object/Actor.h"

class FPStaticMeshComponent;

// 기본 PBR 머티리얼이 적용된 구 Actor
class ASphere : public FPActor
{
private:
	FPStaticMeshComponent* SphereMesh;

public:
	ASphere() = default;
	virtual void Initialize() override;
	virtual void BeginPlay() override;
	virtual void Tick() override;
};
