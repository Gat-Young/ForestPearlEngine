#pragma once
#include "FPPrimitiveComponent.h"
#include "Renderers/FPRenderingCommon.h"
#include <array>
#include <cstdint>
#include <functional>
#include <string>

class FPOceanMaterial;

//Ocean 의 Geometry(공용 Grid Mesh) 와 Rendering 을 담당하는 Component
//Wave · WaterBump · Material 은 FPOceanMaterial 이 가지고 있고, 이 Component 가 그 런타임 Instance 를 소유하며 Tick 에서 갱신함
//부력 계산(FPBuoyancyComponent)은 GetOceanMaterial() 로 같은 Instance 를 받아 쓰므로 Wave 데이터가 한 곳에만 있음 (갱신 시점과 약간 어긋나도 괜찮음)
//
//Ocean Tile Pooling : 플레이어 중심 3 x 3 = 9개의 Tile 이 같은 Grid Mesh · Material · RenderProxy 를 공유하며, Tile 은 World 변환 정보만 다름
//Tile 은 Actor · Component · Material · Buffer 가 아니므로 이 Component 가 고정 크기 배열로만 가지고 있고, 플레이어가 Grid 경계를 넘으면 재배치(재사용)함
//Tile 의 위치 · Active 상태는 렌더링에만 영향을 주며 부력(FPBuoyancyComponent) · Material 갱신과는 독립적임
class FPOceanComponent : public FPPrimitiveComponent
{
	public:
		static constexpr unsigned int OceanTileCount = MaxOceanTiles;

	private:
		//Shader 상수 버퍼(b4) 에 전달할 값 : Wave / WaterBump / SurfaceReference 는 매 프레임 FPOceanMaterial 에서 복사하고, Cells / OceanPlaneSize 는 이 Component 가 가짐
		OceanConstructBuffer ConstructBuffer;

		//수면 Material 의 런타임 Instance (이 Component 가 소유). nullptr 이면 RenderItem 을 등록하지 않아 렌더링하지 않음
		FPOceanMaterial* OceanMaterial = nullptr;

		bool isActive = true;
		bool bCastShadow = true;

		//Ocean 이 Depth Test 를 통과한 Pixel 에 Stencil 로 기록할 Bit (0 이면 Stencil 을 기록하지 않음). Stencil Test 를 쓰는 Decal(FPDecalComponent::SetStencilMask)이 이 영역에만 투영됨
		uint8_t StencilMask = 0;

		// MakeOceanGrid로 생성된 Ocean Mesh가 AssetManager에 저장된 이름 (모든 Tile 이 공용)
		std::string OceanMeshName;

		//Cells / OceanPlaneSize 가 바뀌었지만 아직 Mesh 에 반영하지 않았음 (Grid 설정을 모두 끝낸 뒤 한 번만 Mesh 를 다시 만들기 위함)
		bool bGridMeshDirty = false;

		//Tile 하나(공용 Grid Mesh)의 Local Bounds : XZ 는 PlaneSize / 2, Y 는 Wave 최대 변위 + BoundsPadding
		FPBoxSphereBounds LocalBounds;

		OceanRenderProxy* RenderItem = nullptr;

		//////////////////////////////////////////
		//
		// Ocean Tile Pool
		//

		std::array<FPOceanTile, OceanTileCount> OceanTiles;

		//플레이어가 위치한 논리적인 중심 Grid 좌표 (WaveOrigin 기준 절대 Grid 좌표)
		int64_t CenterGridX = 0;
		int64_t CenterGridZ = 0;

		//Tile Pool 이 기준으로 삼는 위치 (보통 플레이어 위치, GameProject 가 전달)
		FPVector3 TrackingLocation{ 0.0f, 0.0f, 0.0f };
		bool bHasTrackingLocation = false;		//false 면 WaveOrigin(Ocean 의 초기 위치)을 기준으로 사용

		//Tile 갱신 직전에 최신 기준 위치를 가져오는 선택적 함수 (true 를 반환하면 그 위치를 사용). Actor Tick 순서와 무관하게 이동이 끝난 위치를 쓰기 위함
		std::function<bool(FPVector3&)> TrackingLocationSource;

		bool bTilePoolInitialized = false;

		//거리 기반 Active : Activation 안으로 들어오면 켜고, Deactivation 밖으로 나가면 끔 (Deactivation 이 더 커서 경계에서 깜빡이지 않음)
		//직접 지정하지 않으면 OceanPlaneSize 에 비례한 기본값(0.75 · 1.0 배)을 사용함
		float ActivationRadius = 0.0f;
		float DeactivationRadius = 0.0f;
		bool bCustomActivationRadius = false;
		bool bCustomDeactivationRadius = false;

		//Tile Bounds 의 Y 방향 여유 (Wave 최대 변위에 더함)
		float BoundsPadding = 0.1f;

		//Tile 을 마지막으로 배치할 때의 수면 기준 · Plane 크기 (바뀌면 모든 Tile 을 다시 배치)
		float PlacedSurfaceLevel = 0.0f;
		float PlacedWaveOriginX = 0.0f;
		float PlacedWaveOriginZ = 0.0f;
		float PlacedPlaneSize = 0.0f;

		//Wave 최대 변위 + BoundsPadding (모든 Tile 이 공용으로 쓰는 Bounds 의 Y Extent)
		float TileBoundsExtentY = 0.0f;

		unsigned int ActiveTileCount = 0;			//현재 Active Tile 수
		unsigned int LastRecycledTileCount = 0;		//가장 최근 갱신에서 재배치한 Tile 수 (갱신마다 초기화)
		unsigned long long TotalRecycledTileCount = 0;

		//FPOceanRenderProxyList 에 RenderItem을 등록/재등록하고 SetRenderItemData로 채움
		void RegistOceanRenderList();

		//RenderItem의 각 포인터 필드를 현재 멤버로 채움 (FPStaticMeshComponent::SetRenderItemData와 동일한 패턴)
		void SetRenderItemData();

		//Tile Pool : 초기 배치 / 플레이어 기준 재배치 / 거리 Active / Bounds 갱신
		void InitializeOceanTilePool();
		void UpdateOceanTilePool();
		void UpdateOceanTileActive();
		void UpdateOceanTileBounds();

		//Tile 하나를 Grid 좌표 기준 절대 위치에 배치 (World 위치 = WaveOrigin + Grid * PlaneSize, 이동량을 누적하지 않음)
		void PlaceOceanTile(FPOceanTile& Tile, int64_t GridX, int64_t GridZ);

		//Tile 하나의 WorldBounds 를 현재 위치 · 수면 높이 · Wave 변위 범위로 갱신
		void RefreshOceanTileBounds(FPOceanTile& Tile) const;

		//Wave 진폭 합 (모든 Wave 가 같은 방향으로 최대일 때의 수면 최대 변위)
		float CalculateMaxWaveHeight() const;

		//Tile 갱신 직전 Frame 당 1회 : 최신 기준 위치 반영 → Grid Mesh 반영 → Tile 재배치 → Bounds → Active (FPOceanRenderProxyList::UpdateTilePools 가 호출)
		void PrepareForRender();

		//Cells / OceanPlaneSize 변경분이 있으면 공용 Grid Mesh 를 한 번 다시 만듦
		void EnsureOceanGrid();

		//Active 반경의 기본값을 OceanPlaneSize 에 맞춰 갱신 (직접 지정한 값은 유지)
		void RefreshDefaultActivationRadius();

	public:
		FPOceanComponent(FPActor* Owner);
		~FPOceanComponent();

		void Tick() override;

		// Ocean Grid
		uint32_t GetCells() const;
		void SetCells(uint32_t InCells);

		float GetOceanPlaneSize() const;
		void SetOceanPlaneSize(float InOceanPlaneSize);

		//Cells 와 OceanPlaneSize 를 함께 설정하고 바뀐 경우에만 공용 Grid Mesh 를 한 번 만듦 (Mesh 는 바로 만들어지므로 GetOceanMeshName 이 바로 유효함)
		//SetCells / SetOceanPlaneSize 를 따로 호출하면 Mesh 는 다음 Frame 의 렌더링 직전에 한 번만 다시 만들어짐
		void SetOceanGrid(uint32_t InCells, float InOceanPlaneSize);

		float GetDeltaTime() const;
		void SetDeltaTime(float InDeltaTime);

		const std::string& GetOceanMeshName() const;

		// FPGizmoComponent::MakeVertexBuffer와 동일한 패턴: Grid Mesh를 만들어 AssetManager에 등록 (Tile 배치 · 재배치 과정에서는 호출하지 않음)
		void MakeOceanGrid();

		// 수면 Material : 소유권을 넘겨받음 (이전 Material 은 해제되므로, 부력 등에서 받아 둔 포인터는 매번 GetOceanMaterial 로 다시 받을 것). 바꿔도 Ocean Mesh 는 다시 만들지 않음
		FPOceanMaterial* GetOceanMaterial() const;
		void SetOceanMaterial(FPOceanMaterial* InOceanMaterial);

		// Active / Shadow
		bool GetIsActive() const;
		void SetIsActive(bool bInActive);

		bool GetCastShadow() const;
		void SetCastShadow(bool bInCastShadow);

		// Stencil 기록 Bit (0 이면 기록하지 않음)
		uint8_t GetStencilMask() const;
		void SetStencilMask(uint8_t InStencilMask);

		//////////////////////////////////////////
		//
		// Ocean Tile Pooling 제어
		//

		//Tile Pool 의 기준 위치 (보통 플레이어 위치). 설정하지 않으면 WaveOrigin(Ocean 의 초기 위치)을 기준으로 함
		//Engine 은 GameProject 의 클래스(Ship 등)를 알지 못하므로 위치만 전달받음
		void SetTrackingLocation(const FPVector3& Location);
		const FPVector3& GetTrackingLocation() const { return TrackingLocation; }

		//Tile 갱신 직전에 최신 기준 위치를 가져오는 함수 설정 (Actor Tick 순서에 따라 위치가 한 Frame 늦어지는 것을 막음). nullptr 이면 해제
		void SetTrackingLocationSource(std::function<bool(FPVector3&)> InSource) { TrackingLocationSource = std::move(InSource); }

		//거리 기반 Active 반경 (0 이하의 값을 넣으면 OceanPlaneSize 비례 기본값으로 되돌림)
		void SetActivationRadius(float Radius);
		void SetDeactivationRadius(float Radius);
		float GetActivationRadius() const { return ActivationRadius; }
		float GetDeactivationRadius() const { return DeactivationRadius; }

		//Tile Bounds 의 Y 방향 여유
		void SetBoundsPadding(float Padding) { BoundsPadding = (Padding > 0.0f) ? Padding : 0.0f; }
		float GetBoundsPadding() const { return BoundsPadding; }

		//Debug / 통계
		const std::array<FPOceanTile, OceanTileCount>& GetOceanTiles() const { return OceanTiles; }
		bool IsTilePoolInitialized() const { return bTilePoolInitialized; }
		int64_t GetCenterGridX() const { return CenterGridX; }
		int64_t GetCenterGridZ() const { return CenterGridZ; }
		unsigned int GetActiveTileCount() const { return ActiveTileCount; }
		unsigned int GetLastRecycledTileCount() const { return LastRecycledTileCount; }
		unsigned long long GetTotalRecycledTileCount() const { return TotalRecycledTileCount; }
};
