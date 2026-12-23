#pragma once
#include <vector>
#include <memory>
#include <queue>
#include <unordered_map>
#include "RenderingDevice.h"
#include "FPShaderSlot.h"
#include "FPReusableRenderList.h"
#include "../Shader/ShaderFactory.h"

class FPAssetManager;
class FPCanvasPanel;
class FPWidget;
class FPWidgetComponent;

namespace RenderingData
{
	struct MeshRenderItem;
	struct GizmoRenderItem;
	struct NormalRenderItem;
	struct CameraItem;
	struct BloomItem;
	struct UIContextItem;
	struct WidgetDrawItem;
	struct GizmoRenderItemCompare;
	struct LightRenderItem;
	struct FPSkyLightRenderItem;
	struct DecalRenderItem;
}

struct FPEffectRenderData;
class FPEffectRenderList;

class Renderer
{
	private:
		RenderingDevice& Device;

		//Font : SpriteBatch 하나를 모든 Text 가 공용으로 씀. SpriteFont 는 FPAssetManager 가 소유하고 FontName 으로 조회해서 씀 (Renderer 는 SpriteFont 를 만들거나 지우지 않음)
		SpriteBatch* FontBatch = nullptr;

		//셰이더 팩토리
		ShaderFactory* shaderFactory = nullptr;

		//깊이 연산 모드 전환 값
		bool ZEnable = true;

		//Fill
		bool bFill = true;

		//Cull
		bool bCull = true;

		//Normal Line Draw
		bool bNormal = false;

		//폰트 해제
		void FontRelease();

		//SpriteBatch 출력이 예외로 실패했을 때 : Device 소실 여부를 확인하고 SpriteBatch 를 다시 만듦
		void HandleSpriteBatchFailure(const char* FunctionName);

		//Device 의존 객체 생성 (Factory, Device, SwapChain, BackBuffer RTV, FontBatch, 상수 버퍼) : 최초 초기화와 Device 복구가 공유
		HRESULT CreateDeviceResources(HWND hwnd);

		////////////////////////////////////
		// 
		//RenderList
		//
		
		//Camera Item
		FPReusableRenderList<RenderingData::CameraItem> CameraList;
		FPReusableRenderList<RenderingData::BloomItem> BloomList;

		//Frustum Culling : CameraList 와 같은 순서의 View 별 Visible Mesh 목록 (프레임마다 CreateCameraVisibleMeshLists 가 다시 만듦)
		//Depth PrePass · CustomDepthStencil · Opaque · Masked · Translucent · Planar Reflection Mesh Pass 가 같은 결과를 재사용
		FPReusableRenderList<RenderingData::FPVisibleMeshLists> CameraVisibleMeshLists;
		RenderingData::FPFrustumCullingStats FrustumCullingStats;		//이번 프레임의 Culling 통계 (CreateCameraVisibleMeshLists 에서 초기화)
		bool bLogFrustumCullingStats = false;							//true 면 MeshRenderPass 끝에서 통계를 일정 Frame 마다 Log 로 남김
		unsigned int FrustumCullingStatsLogFrame = 0;

		//PostProcess 항목 (PostProcess Material을 가진 Camera)
		FPReusableRenderList<RenderingData::PostProcessItem> PostProcessList;

		//현재 장면 색상을 담고 있는 RenderTarget. GizmoRenderPass가 여기에 그리고 출력함.
		//MeshRenderPass가 Mesh RT로 초기화하고, PostProcessRenderPass가 PostProcess RT로 바꿈.
		std::string SceneRenderTarget = FPDefaultAssetName::RenderTarget_MeshRenderPass;

		//Mesh Render Item
		FPReusableRenderList<RenderingData::MeshRenderItem> OpaqueRenderList;
		FPReusableRenderList<RenderingData::MeshRenderItem> MaskedRenderList;
		FPReusableRenderList<RenderingData::MeshRenderItem> TranslucentRenderList;
		FPReusableRenderList<RenderingData::MeshRenderItem> SkyBoxRenderList;

		//Material의 bUsePlanarForwardReflections가 true인 Mesh 항목 (위 목록들과는 상호 배타적으로 분류됨)
		FPReusableRenderList<RenderingData::MeshRenderItem> PlanarReflectionOpaqueRenderList;
		FPReusableRenderList<RenderingData::MeshRenderItem> PlanarReflectionMaskedRenderList;
		FPReusableRenderList<RenderingData::MeshRenderItem> PlanarReflectionmTranslucentRenderList;

		//Ocean Render Item
		FPReusableRenderList<RenderingData::OceanRenderItem> OceanRenderList;

		//Decal Render Item (Phase 1 : 실제 Draw는 Phase 2에서 구현)
		FPReusableRenderList<RenderingData::DecalRenderItem> DecalRenderList;

		//Debug Render Item
		FPReusableRenderList<RenderingData::GizmoRenderItem> GizmoRenderList;

		//Normal Render Item
		FPReusableRenderList<RenderingData::NormalRenderItem> NormalRenderList;

		//UI Render Item
		FPReusableRenderList<RenderingData::UIContextItem> UIRenderList;

		//Light Render Item
		FPReusableRenderList<RenderingData::LightRenderItem> LightRenderList;

		//SkyLight Render Item
		FPReusableRenderList<RenderingData::FPSkyLightRenderItem> FPSkyLightList;

		//SceneCapture Item
		FPReusableRenderList<RenderingData::SceneCaptureItem> SceneCaptureList;

		//Planar Reflection Item
		FPReusableRenderList<RenderingData::PlanarReflectionItem> PlanarReflectionList;

		//Cascade Shadow Render Item
		FPReusableRenderList<RenderingData::FPCascadeShadowRenderItem> CascadeShadowList;

		//Material이 샘플링하는 RenderTarget 텍스처 이름으로 조회하는, RenderTarget별 캐싱된 ReflectionMatrix/Plane
		std::unordered_map<std::string, RenderingData::PlanarReflectionCacheData> PlanarReflectionCache;

		////////////////////////////////////
		//Scratch Buffer : Pass 마다 만들던 임시 목록을 재사용. 하나의 Buffer 는 한 용도로만 씀

		//Index 목록 : 가시성 -> 숨김 Actor 제외 -> 깊이 정렬 순서로 채우고, 바로 이어지는 Draw 가 소비함
		std::vector<size_t> VisibleIndexScratch;
		std::vector<size_t> FilteredIndexScratch;
		std::vector<size_t> SortedIndexScratch;
		std::vector<float> DistanceScratch;
		std::vector<size_t> ShadowIndexScratch;

		//Planar Reflection 은 Shadow 반복과 Decal Pass 동안 세 목록을 함께 유지하므로 전용 Buffer 를 씀
		std::vector<size_t> ReflectionOpaqueIndexScratch;
		std::vector<size_t> ReflectionMaskedIndexScratch;
		std::vector<size_t> ReflectionTranslucentIndexScratch;

		//Cascade Shadow : 호출하는 View 종류별로 결과 목록을 분리 (Reflection 이 Main View 의 목록을 덮어쓰지 않게 함)
		std::vector<RenderingData::CascadeShadowConstBuffer> MainShadowListScratch;
		std::vector<RenderingData::CascadeShadowConstBuffer> ReflectionShadowListScratch;
		std::vector<RenderingData::CascadeShadowConstBuffer> CaptureShadowListScratch;
		std::vector<RenderingData::FPCascadeNearFar> CascadeNearFarScratch;
		FPReusableRenderList<RenderingData::FPCascadeFrustum> CascadeFrustumScratch;
		std::vector<const std::string*> UsedDepthStencilScratch;

		std::vector<const RenderingData::DecalRenderItem*> DecalRunScratch;
		std::vector<size_t> UISortedIndexScratch;



		//Quad2D Render
		//Quad Mesh에 지정된 InRenderTarget을 BackBuffer로 Draw 
		void Quad2DRenderPass(std::string& InRenderTarget);

		//Loading Screen (World · Camera · Actor · 일반 Mesh RenderProxyList 에 의존하지 않음 : PreLoad 로 만들어 둔 Quad2D · Shader · State · Material 만 사용)
		FPMaterialInterface* LoadingScreenMaterial = nullptr;	//배경 Material (프로젝트 지정 또는 엔진 기본)
		FPMaterialInterface* LoadingBarMaterial = nullptr;		//진행률 Bar Material (엔진 기본)
		bool bLoadingScreenMaterialMissing = false;				//Material 을 만들지 못했을 때 (한 번만 Log)

		//Loading Screen Material 을 처음 쓸 때 만듦 (실패하면 Material 없이 Clear 색만 출력)
		void CreateLoadingScreenMaterials();

		//Material 의 Pixel Shader · 상수 버퍼 · 텍스처 · 샘플러 · BlendState 를 바인딩하고 Quad 를 Viewport(X, Y, W, H) 영역에 그림
		void DrawLoadingQuad(FPMaterialInterface* Material, float X, float Y, float W, float H);

		//Loading 문구 (진행률 · 단계 · 현재 Asset) 출력 : FontBatch 사용
		void DrawLoadingText(float Width, float Height);

		//Canvas RenderTarget에 그려둔 UI(WidgetDrawItem)를 BackBuffer에 Alpha Blend로 합성 (Quad2DRenderPass는 Opaque 합성이라 재사용하지 않음)
		void CompositeCanvasToBackBuffer(const std::string& InRenderTarget);

		//Canvas RenderTarget에 WidgetDrawItem 하나를 그린다 (MeshRenderPass의 DrawMeshRenderItem과 동일한 구조, Camera 없이 Canvas 크기 기준 Ortho 사용)
		void DrawWidgetItem(const RenderingData::WidgetDrawItem& Item, FPAssetManager* AssetManager, float CanvasWidth, float CanvasHeight);

		//Canvas RenderTarget에 그 Canvas의 DrawItems를 그리기 전에, 중첩(Nested)된 하위 Canvas를 먼저 자신의 RenderTarget에 재귀적으로 그린다 (Depth-First)
		void RenderCanvasToRenderTarget(FPCanvasPanel* Canvas);

		//World Space Widget 하나를 CamItem 기준 3D Quad로 그린다 (MeshRenderPass->WorldSpaceWidgetRenderPass 사이에서 호출, Scene Depth Test 적용)
		void DrawWidgetComponentItem(FPWidgetComponent* Component, const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager);

		//Screen Space UI(Canvas) 서브 RenderPass : FPCanvasRenderProxyList에 등록된 Root Canvas들을 각자의 RenderTarget에 그린 뒤 BackBuffer에 합성 (UIRenderPass에서 호출)
		void ScreenSpaceCanvasRenderPass();

		//IBL 굽기용 Quad2D 패스 (BackBuffer가 아닌, 자체적으로 만든 RenderTarget/MipChain RenderTarget에 그림)
		bool BakeIrradianceMap(const std::string& SourceSphereMap, const std::string& OutputName);
		bool BakePrefilteredMap(const std::string& SourceSphereMap, const std::string& OutputName);

		//RasterizerState name resolution (bFillSolid, bCullBack) -> RS_SOLID/RS_WIREFRM/RS_CULLBACK/RS_WIRECULLBACK
		void SetRasterizerState(FPAssetManager* AssetManager, bool bFillSolid, bool bCullBack, bool bFlipCull = false);

		//Aspect-corrected ViewPort size (Letterbox / Pillarbox)
		void CalculateViewPortSize(float Width, float Height, float& OutTopLeftX, float& OutTopLeftY, float& OutWidth, float& OutHeight);

		//RenderItem이 샘플링하는 RenderTarget을 찾아 ReflectionMatrix * CamItem.View * (RT 화면비 보정) Projection을 반환. 없으면 Identity 반환
		FPMatrix ComputePlanarReflectionViewProj(const std::vector<FPReflectionResourceInfo>& Resources, const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager, float& OutReflectionWeight, float& OutFresnelBias);

		void PreDepthStencilPass(const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager);
		void CustomDepthStencilPass(const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager);
		void SkyBoxRenderPass(const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager);
		void OpaqueRenderPass(const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager, const RenderingData::CascadeShadowConstBuffer& ShadowItem, unsigned int ShadowIndex);
		void MaskedRenderPass(const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager, const RenderingData::CascadeShadowConstBuffer& ShadowItem, unsigned int ShadowIndex);
		void TranslucentRenderPass(const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager, const RenderingData::CascadeShadowConstBuffer& ShadowItem, unsigned int ShadowIndex);

		//MSAA가 켜진 프로젝트에서 Decal이 BackBuffer Depth(Texture2DMS)를 Texture2D로 잘못 읽는 것을 막기 위해,
		//Decal을 그리기 직전 Scene Depth의 Sample 0번 값을 1-Sample Render Target(R32F)에 미리 Resolve해 둔다
		void ResolveDecalSceneDepth();

		//MeshRenderPass/PlanarReflectionRenderPass에서 Masked 이후, Translucent 이전에 View(또는 Reflection View)당 1회만 호출
		//Decal 도 Mesh 와 같은 GPU Instancing : 리스트 순서(Alpha Blending 순서)를 유지한 채 연속된 같은 Material 의 Decal 을 한 번의 DrawIndexedInstanced 로 그림
		//공용 Cube(DecalCube)로 Pixel Shader 실행 영역을 제한하고, Scene Depth로부터 World Position을 복원해 투영함
		//bUseResolvedSceneDepth가 true면 SceneDepth 대신 ResolveDecalSceneDepth가 만들어 둔 1-Sample 사본을 사용함
		void DrawDecalBatch(const std::vector<const RenderingData::DecalRenderItem*>& Items, const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager, const FPRenderTargetData& SceneColor, const FPDepthStencilData& SceneDepth, float ViewportX, float ViewportY, float ViewportWidth, float ViewportHeight, bool bFlipCull = false, const RenderingData::CascadeShadowConstBuffer& ShadowItem = RenderingData::CascadeShadowConstBuffer(), unsigned int ShadowIndex = (unsigned int)-1, bool bUseResolvedSceneDepth = false);
		//HiddenActors가 주어지면(Reflection View) 해당 Actor 소유의 Decal은 제외함
		void DecalRenderPass(const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager, const FPRenderTargetData& SceneColor, const FPDepthStencilData& SceneDepth, float ViewportX, float ViewportY, float ViewportWidth, float ViewportHeight, bool bFlipCull = false, const RenderingData::CascadeShadowConstBuffer& ShadowItem = RenderingData::CascadeShadowConstBuffer(), unsigned int ShadowIndex = (unsigned int)-1, const std::vector<std::string>* HiddenActors = nullptr, bool bUseResolvedSceneDepth = false);

		//Ocean RenderItem 하나를 GPU Instancing 으로 그림 : 현재 View 의 Frustum 을 통과한 Tile 만 Instance 로 만들어 DrawIndexedInstanced 1회로 제출 (Tile 0개면 DrawCall 없음)
		//Tile 이 1개만 보이는 경우에도 같은 Instancing 경로를 사용함
		void DrawOceanInstancedRenderItem(const RenderingData::OceanRenderItem& RenderItem, const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager, const RenderingData::CascadeShadowConstBuffer& ShadowItem, unsigned int ShadowIndex, RenderingData::FPOceanTileStats& Stats);

		//현재 View 에서 그릴 Ocean Tile Index 수집 : Culling 이 켜져 있고 Frustum 이 유효하면 IsBoundsVisible 로 검사, 아니면 Pool 의 Tile 9개 전체
		//bActive 는 렌더링 제외 조건으로 쓰지 않음 (플레이어 기준 Active 범위가 이 View 의 표시 범위를 보장하지 못하므로 View 의 가시성을 우선). Frustum 은 CameraItem 이 가진 것을 재사용하고 새로 계산하지 않음
		void MakeVisibleOceanTileIndices(const RenderingData::OceanRenderItem& RenderItem, const RenderingData::CameraItem& CamItem, std::array<unsigned int, MaxOceanTiles>& OutIndices, unsigned int& OutCount);

		//MeshRenderPass/SceneCaptureRenderPass에서 기존 Mesh들을 모두 그린 뒤 1회만 호출 (PlanarReflectionRenderPass에서는 호출하지 않음)
		void OceanRenderPass(const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager, const RenderingData::CascadeShadowConstBuffer& ShadowItem, unsigned int ShadowIndex);

		//MVPConstBuffer(World/View/Proj 및 파생 행렬)를 계산하는 전용 함수. DrawMeshRenderItem이 하던 계산과 동일함(Scale*Rotation*Location)
		RenderingData::MVPConstBuffer ComputeMVPConstBuffer(const FPMatrix& Location, const FPMatrix& Rotation, const FPMatrix& Scale, const RenderingData::CameraItem& CamItem);

		//World Matrix 를 바로 받는 Overload (Ocean Tile 처럼 Scale · Rotation 이 따로 없는 항목용). 위 함수도 이 함수로 계산함
		RenderingData::MVPConstBuffer ComputeMVPConstBuffer(const FPMatrix& WorldMatrix, const RenderingData::CameraItem& CamItem);

		//MeshRenderPass의 DrawMeshRenderItem과 동일한 구조이나, RenderItem 하나를 여러 Instance로 GPU Instancing Draw한다
		//Instance별 데이터는 CPU에서 직접 Set하지 않고, 호출하는 쪽이 미리 만들어 넘긴 StructuredBuffer들을 그대로 받아 바인딩한다
		//(FPAssetManager::MakeStructuredBuffer로 생성한 FPStructuredBufferData::ShaderResourceView)
		//VSInstanceBufferSRVs/PSInstanceBufferSRVs : StructuredBuffer마다 (ShaderResourceView, Bind Slot)을 담아 배열로 넘김 - VS와 PS에 각각 따로 바인딩됨
		//(현재 EffectRenderPass는 VS·PS 양쪽 모두에 MVPConstBuffer 배열(Slot 0)과 FXInstanceItem : Axis/Size/Color 배열(Slot 10) 2개를 넘김)
		void DrawIndexedInstancedMeshRenderItem(const RenderingData::MeshRenderItem& RenderItem, const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager, const std::vector<RenderingData::StructuredBufferBindingInfo>& VSInstanceBufferSRVs, const std::vector<RenderingData::StructuredBufferBindingInfo>& PSInstanceBufferSRVs, UINT InstanceCount, const std::string& DepthStencilState, UINT StencilRef = 0, bool bDisablePixelShader = false, bool bFlipCull = false, bool bClipPlaneEnabled = false, const FPVector4& ClipPlane = FPVector4(), const FPMatrix& ReflectionViewProj = FPMatrix(), float ReflectionWeight = 0.0f, float FresnelBias = 0.0f, const RenderingData::CascadeShadowConstBuffer& ShadowItem = RenderingData::CascadeShadowConstBuffer(), unsigned int ShadowIndex = (unsigned int)-1, bool bFillSolid = true);

		////////////////////////////////////////
		// 일반 Mesh GPU Instancing
		//
		// Renderer 안에서 자동으로 처리된다 : 같은 Mesh · Shader · Material 상태(MeshBatchingKey)인 MeshRenderItem 을 한 번의 DrawIndexedInstanced 로 그리고,
		// Instancing 을 지원하지 않는 Shader 이거나 Batch 로 구성할 수 없으면 기존 DrawMeshRenderItem 으로 그린다
		// (같은 Shader 가 InstancingConstBuffer 의 UseInstancing 값으로 두 방식을 모두 지원하므로 Shader Variant 는 없음)
		//

		//Batch 를 구성하는 방식
		enum class EMeshBatchMode
		{
			Grouped,		//Opaque 계열 : 같은 Key 의 항목을 (떨어져 있어도) 모아 그리고, Group 의 가장 가까운 항목 거리로 Group 을 Front to Back 정렬
			Consecutive		//Masked / Translucent : 호출한 쪽이 정렬해 준 순서를 유지한 채 연속으로 같은 Key 가 나오는 구간만 묶음 (Alpha Blending 순서 보존)
		};

		//Mesh Draw 에 쓰는 렌더링 상태 (DrawIndexedInstancedMeshRenderItem 의 인자 묶음)
		struct MeshDrawParams
		{
			std::string DepthStencilState;
			UINT StencilRef = 0;
			bool bPerItemStencil = false;				//true : bCustomDepthStencil 항목은 DepthStencilState_DepthOnStencilOn + 항목의 StencilRefValue 사용
			bool bDisablePixelShader = false;
			bool bFlipCull = false;
			bool bClipPlaneEnabled = false;
			FPVector4 ClipPlane;
			bool bComputePlanarReflection = false;		//true : 항목(Batch 의 대표 항목)의 Resources 로 ReflectionViewProj / Weight / FresnelBias 를 계산
			bool bFillSolid = true;						//false : Wireframe 디버그 (Scene Capture 의 bFill)
			const RenderingData::CascadeShadowConstBuffer* ShadowItem = nullptr;	//nullptr 이면 Shadow 없음(기본값)
			unsigned int ShadowIndex = (unsigned int)-1;
		};

		//Batch 한 번에 담을 수 있는 최대 Instance 수 (이를 넘으면 여러 Batch 로 나눔)
		static constexpr size_t MaxMeshInstanceCount = 2048;

		//RenderList 의 Indices 항목을 Mode 방식으로 Batching 해서 그린다
		void DrawMeshRenderItemBatches(const FPReusableRenderList<RenderingData::MeshRenderItem>& RenderList, const std::vector<size_t>& Indices, EMeshBatchMode Mode, const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager, const MeshDrawParams& Params);

		//같은 MeshBatchingKey 인 항목들(Items[0..Count)) 을 한 번의 DrawIndexedInstanced 로 그린다 (항목이 1개여도 동일)
		void DrawMeshBatch(const FPReusableRenderList<RenderingData::MeshRenderItem>& RenderList, const size_t* Items, size_t Count, const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager, const MeshDrawParams& Params);

		//Mesh Shader(VS · PS)가 GPU Instancing 을 지원하는지(변환이 끝났는지). Shader 이름별로 판정해 캐싱하며, 미지원이면 Log 를 한 번 남기고 그 Mesh 는 그리지 않음
		bool IsInstancedMeshShader(const RenderingData::MeshRenderItem& RenderItem, bool bDepthOnly, FPAssetManager* AssetManager);
		//VS · PS 를 따로 두어 조회할 때 임시 문자열(접두어 + 이름)을 만들지 않음
		std::unordered_map<std::string, bool> InstancedVertexShaderCache;
		std::unordered_map<std::string, bool> InstancedPixelShaderCache;

		//Batching Group : Group 객체와 내부 Index 목록을 재사용
		struct MeshBatchGroup
		{
			std::vector<size_t> Items;
			float MinDepth = 0.0f;
			size_t Hash = 0;
		};
		FPReusableRenderList<MeshBatchGroup> BatchGroupScratch;
		std::vector<size_t> BatchGroupTableScratch;		//Hash 조회표 (0 : 빈 칸, 그 외 : Group Index + 1)
		std::vector<size_t> BatchGroupOrderScratch;
		std::vector<size_t> BatchRunScratch;
		void ResetBatchGroups(size_t ItemCount);

		//Batch 하나를 그리는 동안 쓰는 Binding 목록
		std::vector<RenderingData::StructuredBufferBindingInfo> BatchVSBufferScratch;
		std::vector<RenderingData::StructuredBufferBindingInfo> BatchPSBufferScratch;
		std::vector<std::pair<FPShaderType, unsigned int>> BatchBoundSlotScratch;
		std::string GPUBufferNameScratch;

		//Effect Pass : 정렬 Index · Instance 데이터 · Batch 대표 항목 (Renderer.h 는 MeshRenderItem 을 전방 선언만 하므로 Pointer 로 보관)
		std::vector<size_t> EffectSortedIndexScratch;
		std::vector<RenderingData::MVPConstBuffer> EffectMVPScratch;
		std::vector<RenderingData::FXInstanceItem> EffectInstanceScratch;
		std::unique_ptr<RenderingData::MeshRenderItem> EffectBatchItemScratch;

		//RenderList 통계 Log
		bool bLogRenderListStats = false;
		unsigned int RenderListStatsLogFrame = 0;

		//Batch 안의 항목들이 가진 Instance StructuredBuffer(Engine Material · 사용자 정의 Buffer)를 같은 Instance 순서로 모아 GPU Buffer 를 만들고 VS/PS Binding 목록을 채운다
		//GetBuffers(i) : i 번째 Instance 의 StructuredBuffer 데이터. bDepthOnly 이면 Pixel Shader 용 Buffer 는 만들지 않음. NamePrefix 는 GPU Buffer 이름 구분용
		void GatherInstanceBuffers(size_t Count, const std::function<const std::vector<FPInstanceBufferData>&(size_t)>& GetBuffers, bool bDepthOnly, const std::string& NamePrefix, FPAssetManager* AssetManager, std::vector<RenderingData::StructuredBufferBindingInfo>& OutVSBuffers, std::vector<RenderingData::StructuredBufferBindingInfo>& OutPSBuffers, std::vector<std::pair<FPShaderType, unsigned int>>& OutBoundSlots);
		std::vector<RenderingData::FPDecalInstanceData> DecalInstanceScratch;

		//Frame 공용 Lighting Resource : Mesh · Ocean · Decal 이 RenderItem 마다 복사하던 Light / SkyLight 를 한 번만 만들어 바인딩
		RenderingData::LightItem GlobalLightData;
		RenderingData::FPSkyLightDataItem GlobalSkyLightData;
		void BindGlobalLightingResources();							//Light(b2) · SkyLight(b1) ConstantBuffer 바인딩
		void BindGlobalIBLResources(FPAssetManager* AssetManager);	//EnvironmentMap · IrradianceMap · PrefilteredMap · BRDF LUT · IBL Sampler 바인딩

		//Batch 구성에 쓰는 임시 배열 (매 Batch 마다 할당하지 않도록 재사용)
		std::vector<RenderingData::MVPConstBuffer> MeshInstanceMVPScratch;

		//Ocean Tile Instance MVP (Tile 은 최대 9개이므로 고정 크기 배열 : 매 Frame 동적 할당 없음)
		std::array<RenderingData::MVPConstBuffer, MaxOceanTiles> OceanInstanceMVPScratch;

		//Ocean Tile 통계 (이번 Frame) : Main Camera View 와 SceneCapture View 를 구분해 집계 (CreateOceanRenderList 에서 초기화)
		RenderingData::FPOceanTileStats OceanTileStatsMain;
		RenderingData::FPOceanTileStats OceanTileStatsCapture;
		std::vector<std::vector<uint8_t>> MeshInstanceBufferScratch;
		std::vector<DirectX::XMMATRIX> ShadowInstanceWorldScratch;

		//Shadow Draw : 같은 Mesh(ShadowBatchingKey) 를 Instance 별 World Matrix StructuredBuffer 로 한 번에 그린다 (Count == 1 이면 일반 Draw)
		void DrawShadowMeshBatch(const FPReusableRenderList<RenderingData::MeshRenderItem>& RenderList, const size_t* Items, size_t Count, const std::string& ShadowGeometryShaderName, const RenderingData::FPShadowCascadeConstBuffer& ShadowCascadeItem, FPAssetManager* AssetManager);

		//FPEffectRenderList로부터 현재 프레임의 Effect(빌보드) 렌더링 데이터를 받아 View 기준(Back to Front)으로 정렬한 뒤,
		//같은 Mesh/Material(MeshBatchingKey)이 연속으로 나오는 구간을 Instance Batching해서 DrawIndexedInstancedMeshRenderItem으로 한 번에 그린다
		//Renderer는 EffectSystem의 내부 시뮬레이션 상태에 접근하지 않으며, FPEffectRenderData(값 복사본)만 처리한다.
		void EffectRenderPass(const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager);

		//CamItem 기준으로 Planar Reflection RT를 렌더링. SceneCaptureItem도 CameraItem으로 변환해 전달 가능
		void PlanarReflectionRenderPass(const RenderingData::CameraItem& CamItem);
		void PlanarReflectionOpaqueRenderPass(const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager, const RenderingData::CascadeShadowConstBuffer& ShadowItem, unsigned int ShadowIndex);
		void PlanarReflectionMaskedRenderPass(const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager, const RenderingData::CascadeShadowConstBuffer& ShadowItem, unsigned int ShadowIndex);
		void PlanarReflectionmTranslucentRenderPass(const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager, const RenderingData::CascadeShadowConstBuffer& ShadowItem, unsigned int ShadowIndex);

		//SceneCaptureRenderPass에서 사용하는 Planar Reflection Mesh Pass (MeshRenderPass와 동일한 구조)
		void PlanarReflectionOpaqueSceneCaptureRenderPass(const RenderingData::SceneCaptureItem& CaptureItem, const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager);
		void PlanarReflectionMaskedSceneCaptureRenderPass(const RenderingData::SceneCaptureItem& CaptureItem, const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager);
		void PlanarReflectionmTranslucentSceneCaptureRenderPass(const RenderingData::SceneCaptureItem& CaptureItem, const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager);

		//Quad2D 모델/뷰/투영 행렬 (Quad2DRenderPass와 PostProcessRenderPass가 공유)
		void MakeQuad2DMVP(RenderingData::MVPConstBuffer& MVPCB, float DisplayWidth, float DisplayHeight);




		//카메라 Near/Far, Light의 CascadeCount/DynamicShadowDistance/CascadeSplitLambda로 Cascade별 Near/Far 계산
		//TODO: 각 카메라가 사용되기 전에 호출될 예정 (현재는 호출하지 않음)
		void CalculateCascadeNearFar(float CameraNear, float CameraFar, unsigned int CascadeCount, float DynamicShadowDistance, float CascadeSplitLambda, std::vector<RenderingData::FPCascadeNearFar>& OutList);

		//CalculateCascadeNearFar() 호출 이후 사용. 매 카메라 사용 시(카메라별로) 호출되어야 함
		void CalculateFrustumCascade(const RenderingData::CameraItem& CamItem, const std::vector<RenderingData::FPCascadeNearFar>& CascadeNearFarList, FPReusableRenderList<RenderingData::FPCascadeFrustum>& OutList);

		//Near/Far, Frustum, Light Shadow 설정을 받아 하나의 Cascade에 대한 Light View/Projection(LightVP) 계산
		FPMatrix CalculateCascadeLightViewProj(const RenderingData::FPCascadeNearFar& CascadeNearFar, const RenderingData::FPCascadeFrustum& CascadeFrustum, const RenderingData::FPCascadeShadowRenderItem& CascadeShadowItem, float& OutLightDepthRange, FPVector3& OutLightPosition);

		//카메라(또는 그에 대응하는 시점) 사용 시 Cascade별 LightVP를 계산해 CascadeShadowMapRenderPass()를 호출하고, 사용이 끝난 CSM(DepthStencilArray)은 Clear
		void UpdateCascadeShadowMaps(const RenderingData::CameraItem& CamItem, std::vector<RenderingData::CascadeShadowConstBuffer>& OutList);

		void ClearCascadeShadowMaps();

		void CascadeShadowMapMeshRenderPass(const RenderingData::CameraItem& ShadowCamItem, const RenderingData::FPShadowCascadeConstBuffer& ShadowCascadeCB, FPAssetManager* AssetManager);

		//Cascade Shadow Map 전용 Draw 함수 (Layered Rendering). 일반 DrawMeshRenderItem과 달리
		//Position Vertex Buffer만 사용하고, Material/Light/IBL/CascadeShadowMap SRV 등은 전혀 Binding하지 않는다.
		//ShadowGeometryShaderName : CascadeCount에 맞는 Variant Asset Name(RenderPass가 CascadeCount로부터 선택해 넘김)
		//ShadowCascadeItem : 해당 Light의 Cascade별 LightViewProj(GS b0)
		void DrawShadowMeshRenderItem(const RenderingData::MeshRenderItem& RenderItem, const std::string& ShadowGeometryShaderName, const RenderingData::FPShadowCascadeConstBuffer& ShadowCascadeItem, FPAssetManager* AssetManager, const std::vector<DirectX::XMMATRIX>* InstanceWorlds = nullptr);

		//RenderItem의 Bounding Sphere 중심과 CamItem의 월드 위치 사이의 거리 계산
		float CalculateDistanceFromCamera(const RenderingData::MeshRenderItem& RenderItem, const RenderingData::CameraItem& CamItem);

		//PreDepth(Front to Back) / Translucent(Back to Front) : Indices 항목만 CamItem 기준 깊이로 정렬한 Index 배열 (Frustum Culling 을 통과한 항목만 넘겨서 제외된 Mesh 의 거리 계산을 하지 않음)
		void SortMeshIndexByDepth(const FPReusableRenderList<RenderingData::MeshRenderItem>& RenderList, const std::vector<size_t>& Indices, const RenderingData::CameraItem& CamItem, bool bFrontToBack, std::vector<size_t>& OutIndices);

		//Frustum Culling : CamItem.FrustumCullingSettings 로 Culling Frustum 을 계산해 CamItem.Frustum 에 저장 (Culling 이 꺼져 있으면 유효하지 않은 Frustum = 검사 생략)
		//CamItem 의 View · Projection · Culling 설정이 모두 정해진 뒤에 호출해야 함 (Planar Reflection 의 ReflectedCamera · SceneCapture 의 Capture Camera 포함)
		void UpdateCameraFrustum(RenderingData::CameraItem& CamItem);

		//RenderList 에서 CamItem 의 Frustum 안에 있는 (또는 Culling 대상이 아닌) 항목의 Index 를 RenderList 순서대로 반환. 원본 RenderList 는 바꾸지 않음
		//Culling 이 꺼져 있거나 Frustum 이 유효하지 않으면 RenderList 전체. 통계(FrustumCullingStats)에 누적
		void MakeVisibleMeshIndices(const FPReusableRenderList<RenderingData::MeshRenderItem>& RenderList, const RenderingData::CameraItem& CamItem, std::vector<size_t>& OutIndices);

		//CamItem 하나에 대해 Opaque · Masked · Translucent · Planar Reflection 용 Visible Mesh 목록을 모두 만듦
		void MakeVisibleMeshLists(const RenderingData::CameraItem& CamItem, RenderingData::FPVisibleMeshLists& OutLists);

		//Mesh Pass 가 쓰는 Visible Index : CameraList 에 있는 CamItem 이면 CreateCameraVisibleMeshLists 가 만든 결과를 재사용하고, 아니면 (ReflectedCamera 등) 바로 계산
		enum class EVisibleMeshList { Opaque, Masked, Translucent, PlanarOpaque, PlanarMasked, PlanarTranslucent };
		//반환 참조는 CameraVisibleMeshLists 또는 VisibleIndexScratch : 다음 호출 전까지만 유효
		const std::vector<size_t>& GetVisibleMeshIndices(const RenderingData::CameraItem& CamItem, EVisibleMeshList ListType);

		//Shadow : 광원 위치를 Cam으로 하여 깊이(Bounding Sphere 중심 기준)로 정렬한 Index 배열
		void SortMeshIndexForShadow(const FPReusableRenderList<RenderingData::MeshRenderItem>& RenderList, const RenderingData::CameraItem& CamItem, std::vector<size_t>& OutIndices);

		//UI : 지정된 Priority로 정렬한 Index 배열
		void SortUIIndexByPriority(const FPReusableRenderList<RenderingData::UIContextItem>& RenderList, std::vector<size_t>& OutIndices);

	public:
		Renderer(RenderingDevice& Device);
		~Renderer();

		//Level 전환 · Device 복구 : 모든 Frame RenderData 를 무효화하고 외부 참조를 끊음 (저장 공간은 유지)
		void InvalidateRenderLists();

		//모든 RenderList · Scratch Buffer 의 메모리를 해제. 종료 시점이나, 일시적으로 커진 용량을 정리할 때 Frame 사이에서 호출
		void ReleaseRenderLists();

		//true 면 RenderList 사용량을 약 1초(60 Frame)마다 Log 로 남김 (기본 false)
		void SetRenderListStatsLog(bool bEnable) { bLogRenderListStats = bEnable; }
		void LogRenderListStats();

		//Render List 생성 함수
		void CreateCamList();
		void CreateMeshRenderList();
		void CreateOceanRenderList();
		void CreateDecalRenderList();
		void CreateGizmoRenderList();
		void CreateUIRenderList();
		void CreateLightRenderList();
		void CreateSkyLightRenderList();

		//Frame 공용 Light(b2) · SkyLight(b1) 데이터를 만든다. CreateLightRenderList / CreateSkyLightRenderList 가 끝난 뒤 Frame 당 1회 호출
		void UpdateGlobalLightingData();
		void CreateCascadeShadowRenderList();

		void CreateNormalRenderList();
		void CreateSceneCaptureList();
		void CreatePlanarReflectionList();
		void CreatePostProcessList();

		//Frustum Culling : CreateCamList · CreateMeshRenderList 가 끝난 뒤 Frame 당 1회 호출. CameraList 의 View 마다 Visible Mesh 목록을 만들고 통계를 초기화
		void CreateCameraVisibleMeshLists();

		//Frustum Culling 통계 (이번 프레임). SceneCapture · Planar Reflection View 는 렌더링하는 동안 누적됨
		const RenderingData::FPFrustumCullingStats& GetFrustumCullingStats() const { return FrustumCullingStats; }

		//Ocean Tile 통계 (이번 Frame) : Main Camera / SceneCapture View 구분
		const RenderingData::FPOceanTileStats& GetOceanTileStatsMain() const { return OceanTileStatsMain; }
		const RenderingData::FPOceanTileStats& GetOceanTileStatsCapture() const { return OceanTileStatsCapture; }

		//true 면 통계를 약 1초(60 Frame)마다 Log 로 남김 (기본 false)
		void SetFrustumCullingStatsLog(bool bEnable) { bLogFrustumCullingStats = bEnable; }

		//RenderPass 함수
		void ClearDepthStencil();

		void RenderTargetPresent();

		//Asset Loading 중 매 Frame 호출 : FPAssetLoadingSystem 의 진행률로 Loading Screen 을 BackBuffer 에 그림 (Present 는 호출한 쪽이 수행)
		//PreLoad 가 끝나기 전에는 호출하지 않음
		void LoadingScreenRenderPass();

		HRESULT InitializeRenderer(HWND hwnd);

		//Device 소실 대응 : Device가 소유한 객체(FontBatch, Factory, Device, SwapChain, BackBuffer RTV, 상수 버퍼)의 해제/재생성
		//Asset(GPU 리소스)은 FPAssetManager가 담당하며, 두 계층의 복구 순서는 ForestPearlEngine::RecoverDevice가 관리한다.
		void ReleaseDeviceResources();
		HRESULT RecreateDeviceResources(HWND hwnd);

		void PreDepthStencilRenderPass();

		void SceneCaptureRenderPass();

		void MeshRenderPass();
		void BloomRenderPass();

		//Light 하나당 1회 호출 (Layered Rendering: 모든 Cascade Slice를 한 번에 Depth-only 렌더링)
		void CascadeShadowMapRenderPass(const RenderingData::FPCascadeShadowRenderItem& CascadeShadowItem, const RenderingData::FPShadowCascadeConstBuffer& ShadowCascadeCB, const FPVector3& RepresentativeLightPosition);

		void PostProcessRenderPass();

		//IBL : AssetManager의 굽기 대기 큐를 소비해서 IrradianceMap/PrefilteredMap을 굽는다 (대기 큐가 비어있으면 즉시 반환)
		//BRDF_LUT는 SkyLight와 무관한 엔진 전역 자원이라 엔진 초기화 시점(ForestPearlEngine.cpp)에서 1회 직접 호출하므로 public
		bool BakeBRDFLUT();

		void IBLBakeRenderPass();

		void GizmoRenderPass();

		void NormalRenderPass();

		//UIRenderPass 내부에서 Screen Space Canvas 합성(ScreenSpaceCanvasRenderPass) 후 UI 텍스트를 그림
		void UIRenderPass();

		//World Space UI : 등록된 FPWidgetComponent들의 Widget Tree를 각자의 Canvas RenderTarget에 그린 뒤, 현재 Scene Color RT에 3D Quad로 합성 (MeshRenderPass 이후, PostProcessRenderPass 이전)
		void WorldSpaceWidgetRenderPass();

		HRESULT Finalize();

		RenderingDevice& GetRenderingDevice();

		//RenderTarget 재생성 (임시) : Device 가 Ready 일 때 Main Loop 에서만 호출. 성공하면 true
		bool ResizeRenderTarget();

		//Device 복구 뒤에 GPU 결과물에 의존하는 Cache 를 무효화 (Scene Capture · Planar Reflection 은 최소 한 번 다시 Capture)
		void InvalidateRenderCaches();

		//렌더링 속성 변경
		void SetZEnable(bool State) { ZEnable = State; };
		void SetbFill(bool State) { bFill = State; };

		void SetbCull(bool State) { bCull = State; };
		void SetbNormal(bool State) { bNormal = State; };
};