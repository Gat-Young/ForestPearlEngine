#pragma once
#include "ForestPearlEngine/Object/Actor.h"

class FPStaticMeshComponent;
class FPPlanarReflectionComponent;

// CubeField 바닥에 깔아 169개 Cube 전체를 비추는 Planar Reflection Floor (F3로 On/Off)
class AReflectionFloor : public FPActor
{
private:
	FPStaticMeshComponent* FloorMesh;
	FPPlanarReflectionComponent* ReflectionComponent;

public:
	AReflectionFloor() = default;
	virtual void Initialize() override;
	virtual void BeginPlay() override;
	virtual void Tick() override;

	// F3 Toggle : FloorMesh(시각적 바닥)와 ReflectionComponent(반사 Capture)를 함께 켜고 끔
	void SetReflectionActive(bool Active);
};
