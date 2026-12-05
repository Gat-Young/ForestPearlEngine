#pragma once
#include "ForestPearlEngine/Object/Actor.h"

class FPStaticMeshComponent;
struct FInputValue;

// 기본 PBR 머티리얼이 적용된 구 Actor
class ASphere : public FPActor
{
private:
	FPStaticMeshComponent* SphereMesh;
	bool bUsingSubstanceModel = true;

public:
	ASphere() = default;
	virtual void Initialize() override;
	virtual void BeginPlay() override;
	virtual void Tick() override;

	// TFGH로 제자리 회전 (GameController가 키 입력을 받아 호출해줌)
	void Rotate(FInputValue Value);

	// F1로 일반 구(엔진 기본 Sphere_StaticMesh)와 현재 모델(SubstanceSphere) 전환
	void ToggleModel(FInputValue Value);
};
