#include "ASkySphere.h"
#include "ForestPearlEngine/FPStaticMeshComponent.h"
#include "ForestPearlEngine/FPMaterialInterface.h"

void ASkySphere::Initialize()
{
	// Engine이 제공하는 Sky Quad Mesh를 그대로 재사용 : 하늘 배경 Mesh
	SkyMesh = new FPStaticMeshComponent(this, "SkyBoxQuad_StaticMesh");
	SkyMesh->SetupAttachment(RootComponent);

	// UI 데모는 배경 자체가 목적이 아니므로 Engine 기본 SphereMap만 사용 (ASkyLight와 동일한 텍스처)
	SkyMesh->GetMaterial().SetNamedTexture(FPShaderType::PS, "EnvTex", "DefaultSphereMap", FPTextureType::Texture2D, 0);
}

void ASkySphere::BeginPlay()
{
}

void ASkySphere::Tick()
{
	__super::Tick();
}
