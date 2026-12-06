#include "AOcean.h"
#include "ForestPearlEngine/FPOceanComponent.h"
#include "ForestPearlEngine/FPStaticMeshComponent.h"
#include "ForestPearlEngine/FPPlanarReflectionComponent.h"
#include "ForestPearlEngine/Renderers/FPRenderingCommon.h"
#include "ForestPearlEngine/FPAssetManager.h"
#include "ForestPearlEngine/FPGameInstance.h"
#include "ForestPearlEngine/FPMaterialInterface.h"

void AOcean::Initialize()
{
	OceanComponent = new FPOceanComponent(this);
	OceanComponent->SetupAttachment(RootComponent);

	// Bump 텍스처를 쓰는 BumpWaterMaterial로 교체 (기본값은 DefaultOceanMaterial)
	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
	OceanComponent->SetMaterial(AssetManager->MakeMaterial("BumpWaterMaterial"));

	// Cells/OceanPlaneSize를 설정해야 MakeOceanGrid가 실제로 Mesh를 생성함 (기본값 0이면 비어있는 Mesh)
	OceanComponent->SetCells(100);
	OceanComponent->SetOceanPlaneSize(1000.0f);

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

	if (bEnabled)
	{
		// Bump UV 타일링(RepeatCount) + 흐르는 속도(ScrollSpeedU/V) : BumpWaterPixelShader에서 사용
		WaterBumpParameter BumpParam;
		BumpParam.RepeatCount = 6.0f;
		BumpParam.ScrollSpeedU = 0.03f;
		BumpParam.ScrollSpeedV = 0.02f;
		OceanComponent->SetWaterBumpParam(0, BumpParam);

		// Gerstner Wave 3개 설정 (dx/dz는 미리 정규화해 둔 방향 벡터)
		OceanComponent->SetWaveCount(3);

		WaveParameter Wave0;
		Wave0.dx = 0.958f;
		Wave0.dz = 0.287f;
		Wave0.Amplitude = 0.6f;
		Wave0.Wavelength = 25.0f;
		Wave0.Steepness = 0.6f;
		Wave0.Phase = 0.0f;
		OceanComponent->SetWave(0, Wave0);

		WaveParameter Wave1;
		Wave1.dx = 0.371f;
		Wave1.dz = -0.928f;
		Wave1.Amplitude = 0.35f;
		Wave1.Wavelength = 14.0f;
		Wave1.Steepness = 0.5f;
		Wave1.Phase = 1.0f;
		OceanComponent->SetWave(1, Wave1);

		WaveParameter Wave2;
		Wave2.dx = -0.651f;
		Wave2.dz = 0.759f;
		Wave2.Amplitude = 0.2f;
		Wave2.Wavelength = 7.0f;
		Wave2.Steepness = 0.4f;
		Wave2.Phase = 2.0f;
		OceanComponent->SetWave(2, Wave2);
	}
	else
	{
		// Bump 없이 평평한 형태 : Wave 변위도 0으로 Amplitude를 꺼서 평면 그대로 둠
		WaterBumpParameter BumpParam;
		BumpParam.RepeatCount = 1.0f;
		BumpParam.ScrollSpeedU = 0.0f;
		BumpParam.ScrollSpeedV = 0.0f;
		OceanComponent->SetWaterBumpParam(0, BumpParam);

		OceanComponent->SetWaveCount(1);

		WaveParameter Wave0;
		Wave0.dx = 0.0f;
		Wave0.dz = 0.287f;
		Wave0.Amplitude = 0.0f;
		Wave0.Wavelength = 25.0f;
		Wave0.Steepness = 0.6f;
		Wave0.Phase = 0.0f;
		OceanComponent->SetWave(0, Wave0);
	}
}

void AOcean::SetBumpTextureEnabled(bool bEnabled)
{
	bBumpTextureEnabled = bEnabled;

	// Wave/WaterBumpParam은 그대로 두고, BumpTex만 실제 OceanBump 텍스처 <-> 범프 영향이 없는 Default_Texture512로 교체
	OceanComponent->GetMaterial()->SetNamedTexture(FPShaderType::PS, "BumpTex", bEnabled ? "OceanBump" : "Default_Texture512", FPTextureType::Texture2D, 0);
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
