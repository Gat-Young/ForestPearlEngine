#pragma once
#include "ForestPearlEngine/Object/Actor.h"

class FPStaticMeshComponent;
class ADirectionalLight;

// DirectionalLight의 현재 방향/색을 매 Tick마다 따라가는 마커 Sphere
// 빛 방향의 반대쪽으로 10배 거리에 위치하고, 빛의 색을 그대로 띤다
class ALightColorSphere : public FPActor
{
private:
	FPStaticMeshComponent* SphereMesh;
	ADirectionalLight* TargetLight = nullptr;

	static constexpr float DistanceMultiplier = 50.0f;

	void SyncWithLight();

public:
	ALightColorSphere() = default;
	virtual void Initialize() override;
	virtual void BeginPlay() override;
	virtual void Tick() override;
};
