#include "AOcean.h"
#include "ForestPearlEngine/FPOceanComponent.h"
#include "ForestPearlEngine/FPOceanMaterial.h"
#include "ForestPearlEngine/FPStaticMeshComponent.h"
#include "ForestPearlEngine/FPPlanarReflectionComponent.h"
#include "ForestPearlEngine/Renderers/FPRenderingCommon.h"
#include <iostream>
#include "ForestPearlEngine/FPAssetManager.h"
#include "ForestPearlEngine/FPGameInstance.h"
#include "ForestPearlEngine/FPMaterialInterface.h"

void AOcean::Initialize()
{
	OceanComponent = new FPOceanComponent(this);
	OceanComponent->SetupAttachment(RootComponent);

	// Cells/OceanPlaneSize를 함께 설정해 공용 Grid Mesh 를 한 번만 생성 (기본값 0이면 비어있는 Mesh). 3 x 3 Tile 이 이 Mesh 를 공유하며, 추적 위치를 주지 않으면 Ocean 의 초기 위치 중심에 고정됨
	OceanComponent->SetOceanGrid(100, 1000.0f);

	// Bump 텍스처를 쓰는 BumpWaterMaterial(OceanMaterial)로 수면 Material 을 만들어 Ocean 에 넘김 (소유는 OceanComponent)
	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
	OceanComponent->SetOceanMaterial(AssetManager->MakeOceanMaterial("BumpWaterMaterial"));

	// F2(GameController::ToggleOceanBump)로 토글되는 Bump 텍스처/Wave 설정 적용. 시작 상태는 Bump 사용(true)
	SetBumpEnabled(true);

	// 수면(Y=0, 1000x1000) 위에 더 작은 Plane 하나 배치. Plane_StaticMesh는 회전 없이 이미 +Y를 향하므로 회전은 적용하지 않음
	FloatingPlane = new FPStaticMeshComponent(this, "Plane_StaticMesh");
	FloatingPlane->SetupAttachment(RootComponent);
	FloatingPlane->SetRelativeLocation({ 0.0f, 2.0f, 0.0f });
	FloatingPlane->SetRelativeScale3D({ 100.0f, 100.0f, 100.0f });

	// Shader는 DefaultPBR(Bump 텍스처 없음)을 쓰되, MaterialConstBuffer 값만 Ocean(BumpWaterMaterial)과 동일하게 맞춤
	FPMaterialInterface* PlaneMaterial = AssetManager->MakeMaterial("DefaultPBRMaterial");
	PlaneMaterial->SetParameter(FPShaderType::PS, "MaterialConstBuffer", "Material.BaseColor", FPVector4(0.02f, 0.22f, 0.30f, 1.0f));
	PlaneMaterial->SetParameter(FPShaderType::PS, "MaterialConstBuffer", "Material.Metallic", 0.0f);
	PlaneMaterial->SetParameter(FPShaderType::PS, "MaterialConstBuffer", "Material.Roughness", 0.08f);
	PlaneMaterial->SetParameter(FPShaderType::PS, "MaterialConstBuffer", "Material.AmbientOcclusion", 1.0f);
	PlaneMaterial->SetParameter(FPShaderType::PS, "MaterialConstBuffer", "Material.NormalStrength", 1.0f);
	PlaneMaterial->SetParameter(FPShaderType::PS, "MaterialConstBuffer", "Material.Emissive", FPVector3(0.0f, 0.0f, 0.0f));
	PlaneMaterial->SetParameter(FPShaderType::PS, "MaterialConstBuffer", "Material.EmissiveIntensity", 1.0f);
	PlaneMaterial->SetParameter(FPShaderType::PS, "MaterialConstBuffer", "Material.Specular", 1.0f);
	FloatingPlane->SetMaterial(PlaneMaterial);

	// 반사 평면/행렬 계산용 컴포넌트. Forward(로컬 +Z)가 평면의 법선이 되므로,
	// 수면(위 방향, 로컬 +Y)과 일치하도록 90도 회전해서 사용 (ALake와 동일한 패턴)
	ReflectionComponent = new FPPlanarReflectionComponent(this);
	ReflectionComponent->SetupAttachment(RootComponent);
	ReflectionComponent->SetRelativeRotation({ -90.0f, 0.0f, 0.0f });

	std::string OceanReflectionRenderTarget = "Ocean_RenderTarget";
	std::string OceanReflectionDepthStencil = "Ocean_DepthStencil";
	ReflectionComponent->SetRenderTarget(OceanReflectionRenderTarget);
	ReflectionComponent->SetDepthStencil(OceanReflectionDepthStencil);

	// Ocean 자신과 FloatingPlane은 반사 대상(RenderList)에서 제외
	ReflectionComponent->AddHiddenActor(this);
}

void AOcean::SetBumpEnabled(bool bEnabled)
{
	bBumpEnabled = bEnabled;

	// Bump 텍스처 On/Off (F3과 상태를 공유)
	SetBumpTextureEnabled(bEnabled);

	// Wave / WaterBump 값은 OceanMaterial JSON 에서 가져와 공용 OceanMaterial 에 적용 (Bump On : BumpWaterMaterial, Off : Wave 변위가 없는 FlatWaterMaterial)
	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
	const char* OceanMaterialName = bEnabled ? "BumpWaterMaterial" : "FlatWaterMaterial";
	if (!AssetManager->HasOceanMaterialData(OceanMaterialName))
	{
		std::cout << "[Ocean] 등록되지 않은 OceanMaterial : " << OceanMaterialName << "\n";
		return;
	}

	OceanComponent->GetOceanMaterial()->ApplyOceanMaterialData(AssetManager->GetOceanMaterialData(OceanMaterialName));
}

void AOcean::SetBumpTextureEnabled(bool bEnabled)
{
	bBumpTextureEnabled = bEnabled;

	// Wave/WaterBumpParam은 그대로 두고, BumpTex만 실제 OceanBump 텍스처 <-> 범프 영향이 없는 Default_Texture512로 교체
	OceanComponent->GetOceanMaterial()->SetNamedTexture(FPShaderType::PS, "BumpTex", bEnabled ? "OceanBump" : "Default_Texture512", FPTextureType::Texture2D, 0);
}

void AOcean::SetCastShadow(bool bEnabled)
{
	OceanComponent->SetCastShadow(bEnabled);
}

bool AOcean::GetCastShadow() const
{
	return OceanComponent->GetCastShadow();
}

void AOcean::BeginPlay()
{
}

void AOcean::Tick()
{
	__super::Tick();
}
