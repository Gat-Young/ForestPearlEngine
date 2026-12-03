#include "ASkySphere.h"
#include "ForestPearlEngine/FPStaticMeshComponent.h"

void ASkySphere::Initialize()
{
	// Engine이 제공하는 Sky Quad Mesh를 그대로 재사용 (ASkyBox와 동일한 방식) : 하늘 배경 Mesh
	SkyMesh = new FPStaticMeshComponent(this, "SkyBoxQuad_StaticMesh");
	SkyMesh->SetupAttachment(RootComponent);
}

void ASkySphere::BeginPlay()
{
}

void ASkySphere::Tick()
{
	__super::Tick();
}
