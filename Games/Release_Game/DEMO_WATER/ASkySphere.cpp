#include "ASkySphere.h"
#include "ForestPearlEngine/FPStaticMeshComponent.h"
#include "ForestPearlEngine/FPMaterialInterface.h"

void ASkySphere::Initialize()
{
	// Engine이 제공하는 Sky Quad Mesh를 그대로 재사용 (ASkyBox와 동일한 방식) : 하늘 배경 Mesh
	SkyMesh = new FPStaticMeshComponent(this, "SkyBoxQuad_StaticMesh");
	SkyMesh->SetupAttachment(RootComponent);

	// 기본 DefaultSphereMap 대신 CFA 복도 파노라마를 배경으로 사용 (ASkyLight의 SphereMap과 동일한 텍스처)
	SkyMesh->GetMaterial().SetNamedTexture(FPShaderType::PS, "EnvTex", "DemoWaterSphereMap", FPTextureType::Texture2D, 0);
}

void ASkySphere::BeginPlay()
{
}

void ASkySphere::Tick()
{
	__super::Tick();
}
