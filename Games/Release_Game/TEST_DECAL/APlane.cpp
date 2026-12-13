#include "APlane.h"
#include "ForestPearlEngine/FPStaticMeshComponent.h"

void APlane::Initialize()
{
	// Plane_StaticMesh는 회전 없이 이미 +Y를 향한 채로 평평하게 누워있음
	PlaneMesh = new FPStaticMeshComponent(this, "Plane_StaticMesh");
	PlaneMesh->SetupAttachment(RootComponent);
}

void APlane::BeginPlay()
{
}

void APlane::Tick()
{
	__super::Tick();
}
