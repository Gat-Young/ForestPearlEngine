#include "FPOceanComponent.h"
#include "FPAssetManager.h"
#include "FPGameInstance.h"
#include "FPGameTimer.h"
#include "FPOceanRenderProxyList.h"
#include "FPMaterialInterface.h"
#include "Renderers/FPRenderingCommon.h"
#include <cmath>

FPOceanComponent::FPOceanComponent(FPActor* Owner) : FPPrimitiveComponent(Owner)
{
	// 생성 시점의 초기값으로 Mesh와 Material을 생성
	MakeOceanGrid();

	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
	Material = AssetManager->MakeMaterial("DefaultOceanMaterial");

	RegistOceanRenderList();
}

FPOceanComponent::~FPOceanComponent()
{
	FPOceanRenderProxyList* OceanRenderList = static_cast<FPOceanRenderProxyList*>(FPGameInstance::Get().GetOceanRenderList());
	OceanRenderList->UnregistRenderList(RenderItem);
}

void FPOceanComponent::RegistOceanRenderList()
{
	FPOceanRenderProxyList* OceanRenderList = static_cast<FPOceanRenderProxyList*>(FPGameInstance::Get().GetOceanRenderList());

	//이미 등록된 RenderItem이 있다면(Mesh/Material 재생성 시) 중복 등록을 막기 위해 먼저 해제
	if (RenderItem != nullptr)
	{
		OceanRenderList->UnregistRenderList(RenderItem);
	}

	RenderItem = OceanRenderList->RegistRenderList();

	LocalBounds = CalculateBounds();
	RenderItem->Bounds = &LocalBounds;

	SetRenderItemData();
}

void FPOceanComponent::SetRenderItemData()
{
	if (RenderItem == nullptr) { return; }

	RenderItem->Active = &(this->isActive);

	RenderItem->OwnActor = (this->Owner);
	RenderItem->MeshPath = &(this->OceanMeshName);
	RenderItem->NodeName = &(this->OceanMeshName);

	RenderItem->Location = &(this->WorldTransform.LocationMatrix);
	RenderItem->Rotation = &(this->WorldTransform.RotationMatrix);
	RenderItem->Scale = &(this->WorldTransform.ScaleMatrix);

	RenderItem->VertexShaderPath = Material->GetVertexShader();
	RenderItem->PixelShaderPath = Material->GetPixelShader();

	RenderItem->TwoSided = Material->GetTwoSided();

	RenderItem->BlendState = Material->GetBlendState();
	RenderItem->Detail = Material->GetDetail();
	RenderItem->bIsSky = Material->GetIsSky();
	RenderItem->bUsePlanarForwardReflections = Material->GetUsePlanarForwardReflections();
	RenderItem->bCastShadow = &(this->bCastShadow);

	RenderItem->VertexConstBuffer = Material->GetVertexConstantBufferRenderData();
	RenderItem->PixelConstBuffer = Material->GetPixelConstantBufferRenderData();

	RenderItem->Resources = &(Material->GetReflectionData()->Resources);
	RenderItem->Samplers = &(Material->GetReflectionData()->Samplers);

	//Ocean 전용 Wave/WaterBump/Grid 파라미터
	RenderItem->OceanBuffer = &(this->ConstructBuffer);
	RenderItem->StencilMask = &(this->StencilMask);
}

void FPOceanComponent::Tick()
{
	__super::Tick();

	FPGameTimer* GameTimer = static_cast<FPGameTimer*>(FPGameInstance::Get().GetGameTimer());
	ConstructBuffer.DeltaTime = GameTimer->DeltaTime();
	ConstructBuffer.ElapsedTime = GameTimer->TotalTime();	//Gerstner Wave의 Seconds로 쓰이는 누적 경과 시간
}

void FPOceanComponent::MakeOceanGrid()
{
	const uint32_t Cells = ConstructBuffer.Cells;
	const float OceanPlaneSize = ConstructBuffer.OceanPlaneSize;

	// 한 변의 Cell 수가 0이거나 16384를 넘거나, PlaneSize가 유한한 양수가 아니면 생성하지 않음
	if (Cells == 0 || Cells > 16384 || !std::isfinite(OceanPlaneSize) || OceanPlaneSize <= 0.0f)
	{
		return;
	}

	FPMeshData MeshData;

	const uint32_t Side = Cells + 1;	// 한 변의 정점 개수
	MeshData.Position_Vertices.reserve(size_t(Side) * Side);
	MeshData.Normal_Vertices.reserve(size_t(Side) * Side);
	MeshData.UV_Vertices.reserve(size_t(Side) * Side);
	MeshData.Index.reserve(size_t(Cells) * Cells * 2);

	for (uint32_t z = 0; z <= Cells; ++z)
	{
		for (uint32_t x = 0; x <= Cells; ++x)
		{
			MeshData.Position_Vertices.push_back({
				(float(x) / Cells - 0.5f) * OceanPlaneSize,
				0.0f,
				(float(z) / Cells - 0.5f) * OceanPlaneSize });

			MeshData.Normal_Vertices.push_back({ 0.0f, 1.0f, 0.0f });

			MeshData.UV_Vertices.push_back({ float(x) / Cells, float(z) / Cells });
		}
	}

	for (uint32_t z = 0; z < Cells; ++z)
	{
		for (uint32_t x = 0; x < Cells; ++x)
		{
			const uint32_t a = z * Side + x, b = a + 1, c = a + Side, d = c + 1;

			// D3D는 좌손(LH) 좌표계라 월드 공간 외적(RH 기준)이 아니라 화면 공간 Winding으로 앞면이 결정됨
			// FrontCounterClockwise=true(RS_SOLID/RS_CULLBACK) 기준, 카메라가 위에서 내려다볼 때
			// 수면 위쪽(+Y)을 바라보는 면이 앞면(IsFrontFace=true)이 되도록 Index 순서를 뒤집음
			MeshData.Index.push_back({ a, b, c });
			MeshData.Index.push_back({ b, d, c });
		}
	}

	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	// Cells, OceanPlaneSize가 변경되면 기존 Mesh 데이터를 삭제하고 새로 생성
	if (!OceanMeshName.empty())
	{
		AssetManager->RemoveOceanMeshData(OceanMeshName);
	}

	OceanMeshName = AssetManager->MakeOceanMeshBuffer(MeshData);
}

const WaveParameter& FPOceanComponent::GetWave(uint32_t Index) const
{
	return ConstructBuffer.Waves[Index];
}

void FPOceanComponent::SetWave(uint32_t Index, const WaveParameter& InWave)
{
	ConstructBuffer.Waves[Index] = InWave;
}

uint32_t FPOceanComponent::GetWaveCount() const
{
	return ConstructBuffer.WaveCount;
}

void FPOceanComponent::SetWaveCount(uint32_t InWaveCount)
{
	ConstructBuffer.WaveCount = InWaveCount;
}

const WaterBumpParameter& FPOceanComponent::GetWaterBumpParam(uint32_t Index) const
{
	return ConstructBuffer.WaterBumpParamP[Index];
}

void FPOceanComponent::SetWaterBumpParam(uint32_t Index, const WaterBumpParameter& InWaterBumpParam)
{
	ConstructBuffer.WaterBumpParamP[Index] = InWaterBumpParam;
}

uint32_t FPOceanComponent::GetCells() const
{
	return ConstructBuffer.Cells;
}

void FPOceanComponent::SetCells(uint32_t InCells)
{
	if (ConstructBuffer.Cells == InCells) return;
	ConstructBuffer.Cells = InCells;
	MakeOceanGrid();
}

float FPOceanComponent::GetOceanPlaneSize() const
{
	return ConstructBuffer.OceanPlaneSize;
}

void FPOceanComponent::SetOceanPlaneSize(float InOceanPlaneSize)
{
	if (ConstructBuffer.OceanPlaneSize == InOceanPlaneSize) return;
	ConstructBuffer.OceanPlaneSize = InOceanPlaneSize;
	MakeOceanGrid();
}

float FPOceanComponent::GetDeltaTime() const
{
	return ConstructBuffer.DeltaTime;
}

void FPOceanComponent::SetDeltaTime(float InDeltaTime)
{
	ConstructBuffer.DeltaTime = InDeltaTime;
}

const std::string& FPOceanComponent::GetOceanMeshName() const
{
	return OceanMeshName;
}

FPMaterialInterface* FPOceanComponent::GetMaterial() const
{
	return Material;
}

void FPOceanComponent::SetMaterial(FPMaterialInterface* InMaterial)
{
	Material = InMaterial;
	SetRenderItemData();
}

bool FPOceanComponent::GetIsActive() const
{
	return isActive;
}

void FPOceanComponent::SetIsActive(bool bInActive)
{
	isActive = bInActive;
}

bool FPOceanComponent::GetCastShadow() const
{
	return bCastShadow;
}

uint8_t FPOceanComponent::GetStencilMask() const
{
	return StencilMask;
}

void FPOceanComponent::SetStencilMask(uint8_t InStencilMask)
{
	StencilMask = InStencilMask;
}

void FPOceanComponent::SetCastShadow(bool bInCastShadow)
{
	bCastShadow = bInCastShadow;
}

const std::string& FPOceanComponent::GetWaterBumpTex(uint32_t Index) const
{
	return WaterBumpTex[Index];
}

void FPOceanComponent::SetWaterBumpTex(uint32_t Index, const std::string& InTexturePath)
{
	WaterBumpTex[Index] = InTexturePath;
}
