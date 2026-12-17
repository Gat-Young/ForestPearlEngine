#include "AOcean.h"
#include "ForestPearlEngine/FPOceanComponent.h"
#include "ForestPearlEngine/FPOceanMaterial.h"
#include "ForestPearlEngine/FPPlanarReflectionComponent.h"
#include "ForestPearlEngine/FPAssetManager.h"
#include "ForestPearlEngine/FPGameInstance.h"
#include "ForestPearlEngine/Utility/FPGameplayStatics.h"
#include <iostream>

namespace
{
	//Wave Mode 별 OceanMaterial JSON 이름 (Assets/Material/Ocean). 각 JSON 에는 모드별로 이미 계산된 최종 Wave 값이 들어 있음
	constexpr const char* FLAT_OCEAN_MATERIAL = "FlatOceanMaterial";

	const char* GetWaveModeMaterialName(EOceanWaveMode Mode)
	{
		switch (Mode)
		{
		case EOceanWaveMode::Calm: return "CalmOceanMaterial";
		case EOceanWaveMode::Medium: return "MediumOceanMaterial";
		default: return "RoughOceanMaterial";
		}
	}
}

FPOceanMaterial* AOcean::FindOceanMaterial(FPWorld* World)
{
	AOcean* OceanActor = static_cast<AOcean*>(FPGameplayStatics::GetActorOfClass(World, "AOcean"));
	FPOceanComponent* Component = (OceanActor != nullptr) ? OceanActor->GetOceanComponent() : nullptr;
	return (Component != nullptr) ? Component->GetOceanMaterial() : nullptr;
}

void AOcean::Initialize()
{
	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	OceanComponent = new FPOceanComponent(this);
	OceanComponent->SetupAttachment(RootComponent);

	// 수면 Pixel 에 Stencil Bit 를 기록해 Stern Foam 같은 Stencil Decal 이 수면에만 투영되게 함
	OceanComponent->SetStencilMask(OCEAN_STENCIL_MASK);

	// Cells/OceanPlaneSize를 설정해야 MakeOceanGrid가 실제로 Mesh를 생성함 (기본값 0이면 비어있는 Mesh)
	OceanComponent->SetCells(500);
	OceanComponent->SetOceanPlaneSize(1000.0f); // m단위 한변

	// Mesh 가 만들어진 뒤 Wave Mode 의 JSON 으로 만든 런타임 Material 을 넘김 (소유는 OceanComponent, 없으면 Ocean 은 그려지지 않음)
	OceanComponent->SetOceanMaterial(AssetManager->MakeOceanMaterial(GetWaveModeMaterialName(WaveMode)));

	// 반사 평면/행렬 계산용 컴포넌트. Forward(로컬 +Z)가 평면의 법선이 되므로,
	// 수면(위 방향, 로컬 +Y)과 일치하도록 90도 회전해서 사용 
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

void AOcean::ApplyWaveData()
{
	FPOceanMaterial* OceanMaterial = OceanComponent->GetOceanMaterial();
	if (OceanMaterial == nullptr) { return; }

	const char* MaterialName = bBumpEnabled ? GetWaveModeMaterialName(WaveMode) : FLAT_OCEAN_MATERIAL;

	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
	if (!AssetManager->HasOceanMaterialData(MaterialName))
	{
		std::cout << "[Ocean] 등록되지 않은 OceanMaterial : " << MaterialName << "\n";
		return;
	}

	OceanMaterial->ApplyOceanMaterialData(AssetManager->GetOceanMaterialData(MaterialName));
}

void AOcean::SyncSurfaceReference()
{
	FPOceanMaterial* OceanMaterial = OceanComponent->GetOceanMaterial();
	if (OceanMaterial == nullptr) { return; }

	// 수면 기준은 Ocean 의 월드 위치 : Wave 좌표는 Ocean Mesh 의 로컬 XZ(= 월드 XZ - Ocean 위치 XZ)와 같고, 높이는 Ocean 위치 Y 에 더해짐
	const FPVector3 Location = OceanComponent->GetComponentLocation();
	OceanMaterial->SetSurfaceReference({ Location.y, Location.x, Location.z });
}

void AOcean::SetWaveMode(EOceanWaveMode Mode)
{
	WaveMode = Mode;
	SetBumpEnabled(true);
}

void AOcean::SetBumpEnabled(bool bEnabled)
{
	bBumpEnabled = bEnabled;
	ApplyWaveData();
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
	SyncSurfaceReference();
}

void AOcean::Tick()
{
	SyncSurfaceReference();
	__super::Tick();
}
