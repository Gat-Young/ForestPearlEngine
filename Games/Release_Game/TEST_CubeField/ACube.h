#pragma once
#include "ForestPearlEngine/Object/Actor.h"

class FPStaticMeshComponent;

// MainCamera의 View영역 확인용 Cube Actor (엔진 기본 Cube_StaticMesh + DefaultMaterial 사용)
class ACube : public FPActor
{
private:
	FPStaticMeshComponent* CubeMesh;

public:
	ACube() = default;
	virtual void Initialize() override;
	virtual void BeginPlay() override;
	virtual void Tick() override;

	void SetMeshActive(bool Active);
};
