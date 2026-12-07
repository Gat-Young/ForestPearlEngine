#include "ASkySphere.h"
#include "ForestPearlEngine/FPStaticMeshComponent.h"

void ASkySphere::Initialize()
{
	// Engine이 제공하는 Sky Quad Mesh를 그대로 재사용 : 기본 DefaultSphereMap을 배경으로 쓰는 하늘 Mesh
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
