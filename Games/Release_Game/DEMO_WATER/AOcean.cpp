#include "AOcean.h"
#include "ForestPearlEngine/FPOceanComponent.h"
#include "ForestPearlEngine/Renderers/FPRenderingCommon.h"
#include "ForestPearlEngine/FPAssetManager.h"
#include "ForestPearlEngine/FPGameInstance.h"

void AOcean::Initialize()
{
	OceanComponent = new FPOceanComponent(this);
	OceanComponent->SetupAttachment(RootComponent);

	// Bump 텍스처를 쓰는 BumpWaterMaterial로 교체 (기본값은 DefaultOceanMaterial)
	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
	OceanComponent->SetMaterial(AssetManager->MakeMaterial("BumpWaterMaterial"));


	// Bump UV 타일링(RepeatCount) + 흐르는 속도(ScrollSpeedU/V) : BumpWaterPixelShader에서 사용
	WaterBumpParameter BumpParam;
	BumpParam.RepeatCount = 1.0f;
	BumpParam.ScrollSpeedU = 0.0f;
	BumpParam.ScrollSpeedV = 0.0f;
	OceanComponent->SetWaterBumpParam(0, BumpParam);

	// Cells/OceanPlaneSize를 설정해야 MakeOceanGrid가 실제로 Mesh를 생성함 (기본값 0이면 비어있는 Mesh)
	OceanComponent->SetCells(100);
	OceanComponent->SetOceanPlaneSize(1000.0f);

	// Gerstner Wave 3개 설정 (dx/dz는 미리 정규화해 둔 방향 벡터)
	OceanComponent->SetWaveCount(1);

	//WaveParameter Wave0;
	//Wave0.dx = 0.958f;
	//Wave0.dz = 0.287f;
	//Wave0.Amplitude = 0.6f;
	//Wave0.Wavelength = 25.0f;
	//Wave0.Steepness = 0.6f;
	//Wave0.Phase = 0.0f;
	//OceanComponent->SetWave(0, Wave0);

	//WaveParameter Wave1;
	//Wave1.dx = 0.371f;
	//Wave1.dz = -0.928f;
	//Wave1.Amplitude = 0.35f;
	//Wave1.Wavelength = 14.0f;
	//Wave1.Steepness = 0.5f;
	//Wave1.Phase = 1.0f;
	//OceanComponent->SetWave(1, Wave1);

	//WaveParameter Wave2;
	//Wave2.dx = -0.651f;
	//Wave2.dz = 0.759f;
	//Wave2.Amplitude = 0.2f;
	//Wave2.Wavelength = 7.0f;
	//Wave2.Steepness = 0.4f;
	//Wave2.Phase = 2.0f;
	//OceanComponent->SetWave(2, Wave2);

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

void AOcean::BeginPlay()
{
}

void AOcean::Tick()
{
	__super::Tick();
}
