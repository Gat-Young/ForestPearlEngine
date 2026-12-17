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

	// Cells/OceanPlaneSize를 함께 설정해 공용 Grid Mesh 를 한 번만 생성 (기본값 0이면 비어있는 Mesh). Plane 크기는 Ocean Tile 하나의 한 변(m)이며 3 x 3 Tile 이 이 Mesh 를 공유함
	constexpr float TileSize = 1000.0f;
	constexpr float CellSize = 1.0f;
	OceanComponent->SetOceanGrid(static_cast<uint32_t>(TileSize / CellSize), TileSize);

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

	// 플레이어 중심 Ocean Tile Pooling : Engine 은 Ship 을 알지 못하므로 위치만 전달함
	// Actor Tick 순서에 따라 이 Actor 가 Ship 보다 먼저 Tick 될 수 있으므로, Tile 갱신 직전(모든 Tick 이 끝난 뒤)에 Ship 의 최신 위치를 읽도록 함수로 등록
	// Ship 이 없으면 false 를 반환해 마지막 위치(없으면 Ocean 의 초기 위치)를 유지함
	OceanComponent->SetTrackingLocationSource([this](FPVector3& OutLocation) -> bool
	{
		FPActor* Player = FPGameplayStatics::GetActorOfClass(GetWorld(), "Ship");
		if (Player == nullptr) { return false; }

		OutLocation = Player->GetActorLocation();
		return true;
	});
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

	// 수면 기준은 Ocean 의 월드 위치 : Wave 좌표는 월드 XZ - WaveOrigin(Ocean 위치 XZ)이고, 높이는 SurfaceLevel(Ocean 위치 Y)에 더해짐
	// WaveOrigin 은 최초 Ocean 의 기준점이므로 플레이어 이동 · Tile 재배치 · 카메라 변경으로는 바뀌지 않으며, 초기화(BeginPlay)나 수면 기준을 직접 바꿀 때만 호출함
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
	__super::Tick();
}
