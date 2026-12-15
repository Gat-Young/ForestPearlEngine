#include "ACube.h"
#include "ForestPearlEngine/FPStaticMeshComponent.h"

void ACube::Initialize()
{
	CubeMesh = new FPStaticMeshComponent(this, "Cube_StaticMesh");
	CubeMesh->SetupAttachment(RootComponent);
}

void ACube::BeginPlay()
{
}

void ACube::Tick()
{
	__super::Tick();
}

void ACube::SetMeshActive(bool Active)
{
	CubeMesh->SetActive(Active);
}
