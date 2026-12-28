#include "FPOceanComponent.h"
#include "FPAssetManager.h"
#include "FPGameInstance.h"
#include "FPGameTimer.h"
#include "FPOceanRenderProxyList.h"
#include "FPOceanMaterial.h"
#include "Renderers/FPRenderingCommon.h"
#include <algorithm>
#include <cmath>
#include <iostream>

FPOceanComponent::FPOceanComponent(FPActor* Owner) : FPPrimitiveComponent(Owner)
{
	//Grid Mesh 는 Cells / OceanPlaneSize 가 설정된 뒤(SetOceanGrid 등) 만들어짐. Material 은 SetOceanMaterial 로 받으며, 받기 전에는 RenderItem 을 등록하지 않음
}

FPOceanComponent::~FPOceanComponent()
{
	delete OceanMaterial;

	if (RenderItem != nullptr)
	{
		FPOceanRenderProxyList* OceanRenderList = static_cast<FPOceanRenderProxyList*>(FPGameInstance::Get().GetOceanRenderList());
		OceanRenderList->UnregistRenderList(RenderItem);
	}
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

	//Tile 9개는 Proxy 를 따로 등록하지 않고 이 Proxy 하나가 Tile 배열을 참조함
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

	//Tile Pool : Tile 의 World 변환은 이 Component 의 Transform 이 아니라 Tile 배열이 가짐
	RenderItem->Tiles = &(this->OceanTiles);
	RenderItem->bTilePoolInitialized = &(this->bTilePoolInitialized);
	RenderItem->PreRenderUpdate = [this]() { this->PrepareForRender(); };

	RenderItem->VertexShaderPath = OceanMaterial->GetVertexShader();
	RenderItem->PixelShaderPath = OceanMaterial->GetPixelShader();

	RenderItem->TwoSided = OceanMaterial->GetTwoSided();

	RenderItem->BlendState = OceanMaterial->GetBlendState();
	RenderItem->Detail = OceanMaterial->GetDetail();
	RenderItem->bIsSky = OceanMaterial->GetIsSky();
	RenderItem->bUsePlanarForwardReflections = OceanMaterial->GetUsePlanarForwardReflections();
	RenderItem->bCastShadow = &(this->bCastShadow);

	RenderItem->VertexConstBuffer = OceanMaterial->GetVertexConstantBufferRenderData();
	RenderItem->PixelConstBuffer = OceanMaterial->GetPixelConstantBufferRenderData();

	RenderItem->Resources = &(OceanMaterial->GetReflectionData()->Resources);
	RenderItem->Samplers = &(OceanMaterial->GetReflectionData()->Samplers);

	//Ocean 전용 Wave/WaterBump/Grid 파라미터 (Wave / WaterBump / SurfaceReference 는 Tick 에서 FPOceanMaterial 의 값으로 갱신)
	RenderItem->OceanBuffer = &(this->ConstructBuffer);
	RenderItem->StencilMask = &(this->StencilMask);
}

void FPOceanComponent::Tick()
{
	FPGameTimer* GameTimer = static_cast<FPGameTimer*>(FPGameInstance::Get().GetGameTimer());

	//Wave 진폭 변화를 갱신한 뒤, Wave / WaterBump / SurfaceReference 를 Shader 상수 버퍼용 구조체로 복사함 (FPOceanMaterial 이 단일 원천)
	//Material 갱신은 Ocean 당 Frame 에 한 번만 하며 Tile 과는 무관함 (9개 Tile 이 같은 Wave 데이터 · 시간을 공유)
	if (OceanMaterial != nullptr)
	{
		OceanMaterial->UpdateMaterial(GameTimer->DeltaTime());
		OceanMaterial->WriteConstructBuffer(ConstructBuffer);
	}

	ConstructBuffer.DeltaTime = GameTimer->DeltaTime();
	ConstructBuffer.ElapsedTime = GameTimer->TotalTime();	//Gerstner Wave의 Seconds로 쓰이는 누적 경과 시간

	__super::Tick();
}

void FPOceanComponent::MakeOceanGrid()
{
	bGridMeshDirty = false;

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

	//중심점 기준 Grid : X, Z = -OceanPlaneSize / 2 ~ +OceanPlaneSize / 2, Y = 0 (Tile 마다 WorldMatrix 만 다르게 써서 이 Mesh 를 공용으로 사용)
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

void FPOceanComponent::EnsureOceanGrid()
{
	if (bGridMeshDirty) { MakeOceanGrid(); }
}

void FPOceanComponent::RefreshDefaultActivationRadius()
{
	const float PlaneSize = ConstructBuffer.OceanPlaneSize;
	if (!std::isfinite(PlaneSize) || PlaneSize <= 0.0f) { return; }

	if (!bCustomActivationRadius) { ActivationRadius = PlaneSize * 0.75f; }
	if (!bCustomDeactivationRadius) { DeactivationRadius = PlaneSize * 1.0f; }
}

uint32_t FPOceanComponent::GetCells() const
{
	return ConstructBuffer.Cells;
}

void FPOceanComponent::SetCells(uint32_t InCells)
{
	if (ConstructBuffer.Cells == InCells) return;
	ConstructBuffer.Cells = InCells;

	//Grid 설정이 모두 끝난 뒤 한 번만 Mesh 를 만들도록 표시만 함 (렌더링 직전 EnsureOceanGrid)
	bGridMeshDirty = true;
}

float FPOceanComponent::GetOceanPlaneSize() const
{
	return ConstructBuffer.OceanPlaneSize;
}

void FPOceanComponent::SetOceanPlaneSize(float InOceanPlaneSize)
{
	if (ConstructBuffer.OceanPlaneSize == InOceanPlaneSize) return;
	ConstructBuffer.OceanPlaneSize = InOceanPlaneSize;
	RefreshDefaultActivationRadius();

	//Tile 배치 · Bounds 는 다음 갱신에서 PlacedPlaneSize 와 비교해 다시 계산됨
	bGridMeshDirty = true;
}

void FPOceanComponent::SetOceanGrid(uint32_t InCells, float InOceanPlaneSize)
{
	if (ConstructBuffer.Cells == InCells && ConstructBuffer.OceanPlaneSize == InOceanPlaneSize && !bGridMeshDirty) return;

	ConstructBuffer.Cells = InCells;
	ConstructBuffer.OceanPlaneSize = InOceanPlaneSize;
	RefreshDefaultActivationRadius();

	//바뀐 Grid 설정을 반영해 Mesh 를 한 번만 만듦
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

FPOceanMaterial* FPOceanComponent::GetOceanMaterial() const
{
	return OceanMaterial;
}

void FPOceanComponent::SetOceanMaterial(FPOceanMaterial* InOceanMaterial)
{
	//같은 Instance 를 다시 넘기면 아래에서 스스로를 지우게 되므로 무시 (둘 다 nullptr 인 경우는 Material 생성 실패이므로 아래에서 알림)
	if (InOceanMaterial != nullptr && InOceanMaterial == OceanMaterial) { return; }

	delete OceanMaterial;
	OceanMaterial = InOceanMaterial;

	if (OceanMaterial != nullptr)
	{
		//첫 Tick 전에 그려져도 Wave 가 비어 있지 않도록 바로 한 번 복사
		OceanMaterial->WriteConstructBuffer(ConstructBuffer);
		RegistOceanRenderList();
		return;
	}

	//Material 이 없으면 렌더링하지 않도록 RenderItem 을 해제함
	std::cout << "[Ocean] OceanMaterial 이 없어 Ocean 을 렌더링하지 않습니다.\n";
	bTilePoolInitialized = false;
	if (RenderItem != nullptr)
	{
		FPOceanRenderProxyList* OceanRenderList = static_cast<FPOceanRenderProxyList*>(FPGameInstance::Get().GetOceanRenderList());
		OceanRenderList->UnregistRenderList(RenderItem);
		RenderItem = nullptr;
	}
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

//////////////////////////////////////////
//
// Ocean Tile Pooling
//

void FPOceanComponent::SetTrackingLocation(const FPVector3& Location)
{
	if (!std::isfinite(Location.x) || !std::isfinite(Location.y) || !std::isfinite(Location.z)) { return; }

	TrackingLocation = Location;
	bHasTrackingLocation = true;
}

void FPOceanComponent::SetActivationRadius(float Radius)
{
	bCustomActivationRadius = (std::isfinite(Radius) && Radius > 0.0f);
	if (bCustomActivationRadius) { ActivationRadius = Radius; }
	else { RefreshDefaultActivationRadius(); }
}

void FPOceanComponent::SetDeactivationRadius(float Radius)
{
	bCustomDeactivationRadius = (std::isfinite(Radius) && Radius > 0.0f);
	if (bCustomDeactivationRadius) { DeactivationRadius = Radius; }
	else { RefreshDefaultActivationRadius(); }
}

float FPOceanComponent::CalculateMaxWaveHeight() const
{
	if (OceanMaterial == nullptr) { return 0.0f; }

	//OceanWave.hlsli 의 Height 는 Amplitude 의 [-1, 1] 배 범위이므로 모든 Wave 가 겹쳤을 때의 최대 변위는 진폭 절댓값의 합
	//렌더링에 쓰는 OceanConstructBuffer 와 같은 Wave 데이터(FPOceanMaterial)를 기준으로 계산
	const uint32_t WaveCount = std::min(OceanMaterial->GetWaveCount(), MaxOceanWaves);

	float MaxHeight = 0.0f;
	for (uint32_t i = 0; i < WaveCount; ++i)
	{
		MaxHeight += std::fabs(OceanMaterial->GetWave(i).Amplitude);
	}

	return MaxHeight;
}

void FPOceanComponent::RefreshOceanTileBounds(FPOceanTile& Tile) const
{
	const float HalfSize = PlacedPlaneSize * 0.5f;

	//XZ 위치는 Tile 재배치 때 정해지고, 여기서는 수면 높이(Y 중심)와 Wave 변위 범위(Y Extent)만 갱신
	Tile.WorldBounds.Origin.y = PlacedSurfaceLevel;
	Tile.WorldBounds.BoxExtent = FPVector3(HalfSize, TileBoundsExtentY, HalfSize);
	Tile.WorldBounds.SphereRadius = Tile.WorldBounds.BoxExtent.Length();
}

void FPOceanComponent::PlaceOceanTile(FPOceanTile& Tile, int64_t GridX, int64_t GridZ)
{
	Tile.GridX = GridX;
	Tile.GridZ = GridZ;

	//이전 위치에 이동량을 더하지 않고 항상 Grid 좌표로 절대 위치를 계산 (반복 재배치에도 오차가 쌓이지 않음). 큰 Grid 좌표에서도 정밀도를 잃지 않도록 double 로 계산
	const double PlaneSize = static_cast<double>(PlacedPlaneSize);
	const float WorldX = static_cast<float>(static_cast<double>(PlacedWaveOriginX) + static_cast<double>(GridX) * PlaneSize);
	const float WorldZ = static_cast<float>(static_cast<double>(PlacedWaveOriginZ) + static_cast<double>(GridZ) * PlaneSize);

	//Rotation = Identity, Scale = 1 : 이동만 있는 변환. Tile 의 Y 는 SurfaceLevel (Wave 변위는 Vertex Shader 가 정점에만 더함)
	Tile.WorldMatrix = MatrtixTranslation(FPVector3(WorldX, PlacedSurfaceLevel, WorldZ));

	Tile.WorldBounds.Origin = FPVector3(WorldX, PlacedSurfaceLevel, WorldZ);
	RefreshOceanTileBounds(Tile);
}

//Tile 9개를 중심 Grid 주변 3 x 3 으로 처음 배치함 (수면 기준 · Plane 크기가 바뀐 경우의 전체 재배치에도 사용)
void FPOceanComponent::InitializeOceanTilePool()
{
	for (unsigned int i = 0; i < OceanTileCount; ++i)
	{
		const int64_t OffsetX = static_cast<int64_t>(i % 3) - 1;
		const int64_t OffsetZ = static_cast<int64_t>(i / 3) - 1;

		PlaceOceanTile(OceanTiles[i], CenterGridX + OffsetX, CenterGridZ + OffsetZ);

		//Active 는 배치된 위치 기준으로 UpdateOceanTileActive 가 다시 계산
		OceanTiles[i].bActive = false;
	}

	bTilePoolInitialized = true;
}

void FPOceanComponent::UpdateOceanTilePool()
{
	const float PlaneSize = ConstructBuffer.OceanPlaneSize;
	if (OceanMaterial == nullptr || !std::isfinite(PlaneSize) || PlaneSize <= 0.0f)
	{
		//Plane 크기가 유효하지 않으면 Tile 을 배치할 수 없으므로 렌더링하지 않음
		bTilePoolInitialized = false;
		return;
	}

	const FPOceanSurfaceReference& Surface = OceanMaterial->GetSurfaceReference();

	//기준 위치 : 설정된 TrackingLocation, 없으면 WaveOrigin(Ocean 의 초기 위치)
	const float TrackX = bHasTrackingLocation ? TrackingLocation.x : Surface.WaveOriginX;
	const float TrackZ = bHasTrackingLocation ? TrackingLocation.z : Surface.WaveOriginZ;

	//플레이어가 속한 Grid : Grid Mesh 가 중심점 기준이므로 PlaneSize / 2 를 더한 뒤 floor (음수 좌표에서도 정수 변환 없이 정확하게 내림). 큰 좌표에서도 double 로 계산
	const double HalfSize = static_cast<double>(PlaneSize) * 0.5;
	const double GridXValue = std::floor((static_cast<double>(TrackX) - static_cast<double>(Surface.WaveOriginX) + HalfSize) / static_cast<double>(PlaneSize));
	const double GridZValue = std::floor((static_cast<double>(TrackZ) - static_cast<double>(Surface.WaveOriginZ) + HalfSize) / static_cast<double>(PlaneSize));

	//int64_t 범위를 넘는 비정상 값은 무시 (이전 배치 유지)
	constexpr double GridLimit = 4.0e18;
	if (!std::isfinite(GridXValue) || !std::isfinite(GridZValue) || std::fabs(GridXValue) > GridLimit || std::fabs(GridZValue) > GridLimit) { return; }

	const int64_t NewCenterX = static_cast<int64_t>(GridXValue);
	const int64_t NewCenterZ = static_cast<int64_t>(GridZValue);

	//수면 기준(SurfaceLevel · WaveOrigin) 이나 Plane 크기가 바뀌었으면 Tile 의 World 위치가 모두 달라지므로 전체를 다시 배치
	const bool bLayoutChanged = !bTilePoolInitialized
		|| PlacedPlaneSize != PlaneSize
		|| PlacedSurfaceLevel != Surface.SurfaceLevel
		|| PlacedWaveOriginX != Surface.WaveOriginX
		|| PlacedWaveOriginZ != Surface.WaveOriginZ;

	if (bLayoutChanged)
	{
		PlacedPlaneSize = PlaneSize;
		PlacedSurfaceLevel = Surface.SurfaceLevel;
		PlacedWaveOriginX = Surface.WaveOriginX;
		PlacedWaveOriginZ = Surface.WaveOriginZ;

		CenterGridX = NewCenterX;
		CenterGridZ = NewCenterZ;
		InitializeOceanTilePool();
		return;
	}

	//같은 Grid 안에서의 이동은 재배치하지 않음
	if (NewCenterX == CenterGridX && NewCenterZ == CenterGridZ) { return; }

	CenterGridX = NewCenterX;
	CenterGridZ = NewCenterZ;

	//새 3 x 3 Grid 좌표 목록 (고정 크기 배열 : 동적 할당 없음)
	int64_t TargetX[OceanTileCount];
	int64_t TargetZ[OceanTileCount];
	bool bTargetTaken[OceanTileCount] = {};
	bool bTileKept[OceanTileCount] = {};

	for (unsigned int i = 0; i < OceanTileCount; ++i)
	{
		TargetX[i] = CenterGridX + static_cast<int64_t>(i % 3) - 1;
		TargetZ[i] = CenterGridZ + static_cast<int64_t>(i / 3) - 1;
	}

	//새 범위에도 들어 있는 Tile 은 그대로 유지 (WorldMatrix 를 바꾸지 않음). 이동 방향에 따른 별도 알고리즘 없이 기존 Grid 와 새 Grid 의 차이만 비교함
	for (unsigned int t = 0; t < OceanTileCount; ++t)
	{
		for (unsigned int k = 0; k < OceanTileCount; ++k)
		{
			if (!bTargetTaken[k] && OceanTiles[t].GridX == TargetX[k] && OceanTiles[t].GridZ == TargetZ[k])
			{
				bTargetTaken[k] = true;
				bTileKept[t] = true;
				break;
			}
		}
	}

	//새 범위를 벗어난 Tile 을 Tile 이 없는 새 Grid 에 재배치 (Grid · WorldMatrix · WorldBounds 만 갱신, Active 는 새 위치 기준으로 다시 계산)
	unsigned int NextTarget = 0;
	for (unsigned int t = 0; t < OceanTileCount; ++t)
	{
		if (bTileKept[t]) { continue; }

		while (NextTarget < OceanTileCount && bTargetTaken[NextTarget]) { ++NextTarget; }
		if (NextTarget >= OceanTileCount) { break; }

		PlaceOceanTile(OceanTiles[t], TargetX[NextTarget], TargetZ[NextTarget]);
		OceanTiles[t].bActive = false;
		bTargetTaken[NextTarget] = true;

		++LastRecycledTileCount;
		++TotalRecycledTileCount;
	}
}

void FPOceanComponent::UpdateOceanTileBounds()
{
	//Wave 높이 범위는 공용으로 한 번만 계산하고 모든 Tile 의 Y Extent 에 적용 (WaveVariation 으로 진폭이 변하면 매 Frame 달라질 수 있음)
	TileBoundsExtentY = CalculateMaxWaveHeight() + BoundsPadding;

	//공용 Grid Mesh 의 Local Bounds (Mesh 자체의 크기 : XZ 는 PlaneSize / 2)
	const float PlaneSize = ConstructBuffer.OceanPlaneSize;
	const float HalfSize = (std::isfinite(PlaneSize) && PlaneSize > 0.0f) ? PlaneSize * 0.5f : 0.0f;
	LocalBounds.Origin = FPVector3(0.0f, 0.0f, 0.0f);
	LocalBounds.BoxExtent = FPVector3(HalfSize, TileBoundsExtentY, HalfSize);
	LocalBounds.SphereRadius = LocalBounds.BoxExtent.Length();

	if (!bTilePoolInitialized) { return; }

	for (FPOceanTile& Tile : OceanTiles)
	{
		RefreshOceanTileBounds(Tile);
	}
}

void FPOceanComponent::UpdateOceanTileActive()
{
	ActiveTileCount = 0;
	if (!bTilePoolInitialized) { return; }

	const float HalfSize = PlacedPlaneSize * 0.5f;
	const float TrackX = bHasTrackingLocation ? TrackingLocation.x : PlacedWaveOriginX;
	const float TrackZ = bHasTrackingLocation ? TrackingLocation.z : PlacedWaveOriginZ;

	//Activation 보다 Deactivation 이 작으면 경계에서 깜빡이므로 최소한 같게 유지
	const float Activation = ActivationRadius;
	const float Deactivation = std::max(DeactivationRadius, ActivationRadius);
	const float ActivationSq = Activation * Activation;
	const float DeactivationSq = Deactivation * Deactivation;

	for (FPOceanTile& Tile : OceanTiles)
	{
		//플레이어가 속한 중심 Grid 의 Tile 은 항상 Active
		if (Tile.GridX == CenterGridX && Tile.GridZ == CenterGridZ)
		{
			Tile.bActive = true;
			++ActiveTileCount;
			continue;
		}

		//Tile 중심이 아니라 Tile 의 XZ Bounds 까지의 최단 거리 (제곱 거리 비교로 sqrt 를 쓰지 않음)
		const float DistanceX = std::max(std::fabs(TrackX - Tile.WorldBounds.Origin.x) - HalfSize, 0.0f);
		const float DistanceZ = std::max(std::fabs(TrackZ - Tile.WorldBounds.Origin.z) - HalfSize, 0.0f);
		const float DistanceSq = DistanceX * DistanceX + DistanceZ * DistanceZ;

		//Hysteresis : 꺼진 Tile 은 Activation 안에서 켜고, 켜진 Tile 은 Deactivation 밖에서 끔
		if (!Tile.bActive) { Tile.bActive = (DistanceSq <= ActivationSq); }
		else { Tile.bActive = !(DistanceSq > DeactivationSq); }

		if (Tile.bActive) { ++ActiveTileCount; }
	}
}

//Game 로직(Tick)이 모두 끝난 뒤 RenderList 수집 직전에 호출됨. Renderer 는 Tile 의 위치 · Active 를 바꾸지 않고 값으로 전달받기만 함
void FPOceanComponent::PrepareForRender()
{
	LastRecycledTileCount = 0;

	if (OceanMaterial == nullptr) { return; }

	//Cells / OceanPlaneSize 설정이 끝난 뒤 공용 Grid Mesh 를 한 번만 다시 만듦 (Tile 재배치 과정에서는 Mesh 를 만들지 않음)
	EnsureOceanGrid();

	//Actor Tick 순서와 무관하게 이동이 끝난 최신 기준 위치 반영
	if (TrackingLocationSource)
	{
		FPVector3 SourceLocation;
		if (TrackingLocationSource(SourceLocation)) { SetTrackingLocation(SourceLocation); }
	}

	UpdateOceanTileBounds();		//Wave 변위 범위 (재배치되는 Tile 의 Bounds 가 이 값을 사용)
	UpdateOceanTilePool();
	UpdateOceanTileActive();
}
