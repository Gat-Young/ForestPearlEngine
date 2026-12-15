#include "AOcean.h"
#include "ForestPearlEngine/FPOceanComponent.h"
#include "ForestPearlEngine/FPPlanarReflectionComponent.h"
#include "ForestPearlEngine/Renderers/FPRenderingCommon.h"
#include "ForestPearlEngine/FPAssetManager.h"
#include "ForestPearlEngine/FPGameInstance.h"
#include "ForestPearlEngine/FPMaterialInterface.h"

//"Material.BaseColor": [0.02, 0.22, 0.30, 1.0] ,
void AOcean::Initialize()
{
	OceanComponent = new FPOceanComponent(this);
	OceanComponent->SetupAttachment(RootComponent);

	// Bump 텍스처를 쓰는 BumpWaterMaterial로 교체 (기본값은 DefaultOceanMaterial)
	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
	OceanComponent->SetMaterial(AssetManager->MakeMaterial("BumpWaterMaterial"));

	// Cells/OceanPlaneSize를 설정해야 MakeOceanGrid가 실제로 Mesh를 생성함 (기본값 0이면 비어있는 Mesh)
	OceanComponent->SetCells(200);				//
	OceanComponent->SetOceanPlaneSize(1000.0f); // m단위 한변

	// F10(GameController::ToggleOceanFlat)로 토글되는 Bump 텍스처/Wave 설정 적용. 시작 상태는 Bump 사용(true)
	SetBumpEnabled(true);

	// 반사 평면/행렬 계산용 컴포넌트. Forward(로컬 +Z)가 평면의 법선이 되므로,
	// 수면(위 방향, 로컬 +Y)과 일치하도록 90도 회전해서 사용 (AWater와 동일한 패턴)
	ReflectionComponent = new FPPlanarReflectionComponent(this);
	ReflectionComponent->SetupAttachment(RootComponent);
	ReflectionComponent->SetRelativeRotation({ -90.0f, 0.0f, 0.0f });

	std::string OceanReflectionRenderTarget = "Ocean_RenderTarget";
	std::string OceanReflectionDepthStencil = "Ocean_DepthStencil";
	ReflectionComponent->SetRenderTarget(OceanReflectionRenderTarget);
	ReflectionComponent->SetDepthStencil(OceanReflectionDepthStencil);
	ReflectionComponent->SetReflectionWeight(0.8f);
	ReflectionComponent->SetFresnelBias(0.0f);

	// Ocean 자신은 반사 대상(RenderList)에서 제외
	ReflectionComponent->AddHiddenActor(this);
}

void AOcean::SetBumpEnabled(bool bEnabled)
{
	bBumpEnabled = bEnabled;

	// Bump 텍스처 On/Off
	SetBumpTextureEnabled(bEnabled);

	if (bEnabled)
	{
		// Bump UV 타일링(RepeatCount) + 흐르는 속도(ScrollSpeedU/V) : BumpWaterPixelShader에서 사용
		WaterBumpParameter BumpParam;
		BumpParam.RepeatCount = 30.0f;
		BumpParam.ScrollSpeedU = 0.06f;
		BumpParam.ScrollSpeedV = 0.04f;
		OceanComponent->SetWaterBumpParam(0, BumpParam);

		// Gerstner Wave 3개 설정 (dx/dz는 미리 정규화해 둔 방향 벡터)
		OceanComponent->SetWaveCount(3);

		WaveParameter Wave0;
		Wave0.dx = 1.0f;
		Wave0.dz = 0.2f;
		Wave0.Amplitude = 1.0f;
		Wave0.Wavelength = 30.0f;
		Wave0.Steepness = 0.4f;
		Wave0.Phase = 2.0f;
		OceanComponent->SetWave(0, Wave0);

		WaveParameter Wave1;
		Wave1.dx = 0.1f;
		Wave1.dz = -1.0f;
		Wave1.Amplitude = 0.5f;
		Wave1.Wavelength = 28.0f;
		Wave1.Steepness = 0.2f;
		Wave1.Phase = 4.0f;
		OceanComponent->SetWave(1, Wave1);

		WaveParameter Wave2;
		Wave2.dx = 0.0f;
		Wave2.dz = 0.1f;
		Wave2.Amplitude = 0.3f;
		Wave2.Wavelength = 45.0f;
		Wave2.Steepness = 0.1f;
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
	//bBumpTextureEnabled = bEnabled;

	// Wave/WaterBumpParam은 그대로 두고, BumpTex만 실제 OceanBump 텍스처 <-> 범프 영향이 없는 Default_Texture512로 교체
	//OceanComponent->GetMaterial()->SetNamedTexture(FPShaderType::PS, "BumpTex", bEnabled ? "OceanBump" : "Default_Texture512", FPTextureType::Texture2D, 0);
}

void AOcean::SetCastShadow(bool bEnabled)
{
	OceanComponent->SetCastShadow(bEnabled);
}

bool AOcean::GetCastShadow() const
{
	return OceanComponent->GetCastShadow();
}

void AOcean::SetOceanVisible(bool bVisible)
{
	bOceanVisible = bVisible;

	// Ocean 메쉬 자체는 FPOceanComponent만의 Active 플래그(SetIsActive)로 표시 여부를 제어
	OceanComponent->SetIsActive(bVisible);

	// 숨겨진 동안은 반사 캡처도 멈춰서 불필요한 Scene Capture 비용을 줄임
	ReflectionComponent->SetActive(bVisible);
}

void AOcean::BeginPlay()
{
}

void AOcean::Tick()
{
	__super::Tick();
}