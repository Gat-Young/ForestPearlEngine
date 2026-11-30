#include "ASkyBox.h"
#include "ForestPearlEngine/FPStaticMeshComponent.h"
#include "ForestPearlEngine/FPMaterialInterface.h"

void ASkyBox::Initialize()
{
	SkyBoxMesh = new FPStaticMeshComponent(this, "SkyBoxQuad_StaticMesh");
	SkyBoxMesh->SetupAttachment(RootComponent);
}

void ASkyBox::BeginPlay()
{

}

void ASkyBox::Tick()
{
	__super::Tick();
}

//배경 환경맵 교체. SkyBox PS의 EnvTex가 Texture2D(SphereMap)이므로 "CubeMap": false로 로드한 2:1 이미지 이름을 넘겨야 함
void ASkyBox::SetEnvironmentMap(std::string TextureName)
{
	SkyBoxMesh->GetMaterial().SetNamedTexture(FPShaderType::PS, "EnvTex", TextureName, FPTextureType::Texture2D, 0);
}
