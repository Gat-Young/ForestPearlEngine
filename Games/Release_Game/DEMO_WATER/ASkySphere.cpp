#include "ASkySphere.h"
#include "ForestPearlEngine/FPStaticMeshComponent.h"
#include "ForestPearlEngine/FPMaterialInterface.h"

void ASkySphere::Initialize()
{
	// Engine이 제공하는 Sky Quad Mesh를 그대로 재사용 (ASkyBox와 동일한 방식) : 하늘 배경 Mesh
	SkyMesh = new FPStaticMeshComponent(this, "SkyBoxQuad_StaticMesh");
	SkyMesh->SetupAttachment(RootComponent);

	// F1(GameController::ToggleSkySphere)로 토글되는 배경 텍스처 적용. 시작 상태는 커스텀 SphereMap 사용(true)
	SetUseCustomEnvironment(true);
}

void ASkySphere::SetUseCustomEnvironment(bool bUseCustom)
{
	// 기본 DefaultSphereMap <-> CFA 복도 파노라마(DemoWaterSphereMap) Toggle (ASkyLight의 SphereMap과 동일한 텍스처)
	SkyMesh->GetMaterial().SetNamedTexture(FPShaderType::PS, "EnvTex", bUseCustom ? "DemoWaterSphereMap" : "DefaultSphereMap", FPTextureType::Texture2D, 0);
}

void ASkySphere::BeginPlay()
{
}

void ASkySphere::Tick()
{
	__super::Tick();
}
