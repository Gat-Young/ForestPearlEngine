#pragma once
#include "ForestPearlEngine/Object/Actor.h"

class FPStaticMeshComponent;

// 169개 Cube를 1개로 합친 Mesh(CubeField169_StaticMesh)를 보여주는 Actor
class ACubeFieldMesh : public FPActor
{
private:
	FPStaticMeshComponent* FieldMesh;

public:
	ACubeFieldMesh() = default;
	virtual void Initialize() override;
	virtual void BeginPlay() override;
	virtual void Tick() override;

	void SetMeshActive(bool Active);
};
