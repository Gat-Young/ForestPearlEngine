#include "ACubeFieldMesh.h"
#include "ForestPearlEngine/FPStaticMeshComponent.h"

void ACubeFieldMesh::Initialize()
{
	FieldMesh = new FPStaticMeshComponent(this, "CubeField169_StaticMesh");
	FieldMesh->SetupAttachment(RootComponent);

	// 처음에는 꺼진 상태(169개의 개별 Cube가 먼저 보임), F1을 누르면 켜짐
	FieldMesh->SetActive(false);
}

void ACubeFieldMesh::BeginPlay()
{
}

void ACubeFieldMesh::Tick()
{
	__super::Tick();
}

void ACubeFieldMesh::SetMeshActive(bool Active)
{
	FieldMesh->SetActive(Active);
}
