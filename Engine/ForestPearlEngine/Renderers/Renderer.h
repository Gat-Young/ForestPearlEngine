#pragma once
#include <vector>
#include <queue>
#include <unordered_map>
#include "RenderingDevice.h"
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

		//Font
		SpriteBatch* FontBatch = nullptr;
		SpriteFont* Font = nullptr;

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

		//Device 의존 객체 생성 (Factory, Device, SwapChain, BackBuffer RTV, Font, 상수 버퍼) : 최초 초기화와 Device 복구가 공유
		HRESULT CreateDeviceResources(HWND hwnd);

		////////////////////////////////////
		// 
		//RenderList
		//
		
		//Camera Item
		std::vector<RenderingData::CameraItem> CameraList;
		std::vector<RenderingData::BloomItem> BloomList;

		//PostProcess 항목 (PostProcess Material을 가진 Camera)
		std::vector<RenderingData::PostProcessItem> PostProcessList;

		//현재 장면 색상을 담고 있는 RenderTarget. GizmoRenderPass가 여기에 그리고 출력함.
		//MeshRenderPass가 Mesh RT로 초기화하고, PostProcessRenderPass가 PostProcess RT로 바꿈.
		std::string SceneRenderTarget = FPDefaultAssetName::RenderTarget_MeshRenderPass;

		//Mesh Render Item
		std::vector<RenderingData::MeshRenderItem> OpaqueRenderList;
		std::vector<RenderingData::MeshRenderItem> MaskedRenderList;
		std::vector<RenderingData::MeshRenderItem> TranslucentRenderList;
		std::vector<RenderingData::MeshRenderItem> SkyBoxRenderList;

		//Material의 bUsePlanarForwardReflections가 true인 Mesh 항목 (위 목록들과는 상호 배타적으로 분류됨)
		std::vector<RenderingData::MeshRenderItem> PlanarReflectionOpaqueRenderList;
		std::vector<RenderingData::MeshRenderItem> PlanarReflectionMaskedRenderList;
		std::vector<RenderingData::MeshRenderItem> PlanarReflectionmTranslucentRenderList;

		//Ocean Render Item
		std::vector<RenderingData::OceanRenderItem> OceanRenderList;

		//Decal Render Item (Phase 1 : 실제 Draw는 Phase 2에서 구현)
		std::vector<RenderingData::DecalRenderItem> DecalRenderList;

		//Debug Render Item
		std::vector<RenderingData::GizmoRenderItem> GizmoRenderList;

		//Normal Render Item
		std::vector<RenderingData::NormalRenderItem> NormalRenderList;

		//UI Render Item
		std::vector<RenderingData::UIContextItem> UIRenderList;

		//Light Render Item
		std::vector<RenderingData::LightRenderItem> LightRenderList;

		//SkyLight Render Item
		std::vector<RenderingData::FPSkyLightRenderItem> FPSkyLightList;

		//SceneCapture Item
		std::vector<RenderingData::SceneCaptureItem> SceneCaptureList;

		//Planar Reflection Item
		std::vector<RenderingData::PlanarReflectionItem> PlanarReflectionList;

		//Cascade Shadow Render Item
		std::vector<RenderingData::FPCascadeShadowRenderItem> CascadeShadowList;

		//Material이 샘플링하는 RenderTarget 텍스처 이름으로 조회하는, RenderTarget별 캐싱된 ReflectionMatrix/Plane
		std::unordered_map<std::string, RenderingData::PlanarReflectionCacheData> PlanarReflectionCache;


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
		void BakeIrradianceMap(const std::string& SourceSphereMap, const std::string& OutputName);
		void BakePrefilteredMap(const std::string& SourceSphereMap, const std::string& OutputName);

		//RasterizerState name resolution (bFillSolid, bCullBack) -> RS_SOLID/RS_WIREFRM/RS_CULLBACK/RS_WIRECULLBACK
		void SetRasterizerState(FPAssetManager* AssetManager, bool bFillSolid, bool bCullBack, bool bFlipCull = false);

		//Aspect-corrected ViewPort size (Letterbox / Pillarbox)
		void CalculateViewPortSize(float Width, float Height, float& OutTopLeftX, float& OutTopLeftY, float& OutWidth, float& OutHeight);

		//MeshRenderPass 서브 패스: Opaque/Masked/Translucent가 공유하는 단일 RenderItem Draw 함수
		void DrawMeshRenderItem(const RenderingData::MeshRenderItem& RenderItem, const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager, const std::string& DepthStencilState, UINT StencilRef = 0, bool bDisablePixelShader = false, bool bFlipCull = false, bool bClipPlaneEnabled = false, const FPVector4& ClipPlane = FPVector4(), const FPMatrix& ReflectionViewProj = FPMatrix(), float ReflectionWeight = 0.0f, float FresnelBias = 0.0f, const RenderingData::CascadeShadowConstBuffer& ShadowItem = RenderingData::CascadeShadowConstBuffer(), unsigned int ShadowIndex = (unsigned int)-1);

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
		//공용 Cube(DecalCube)로 Pixel Shader 실행 영역을 제한하고, Scene Depth로부터 World Position을 복원해 투영함
		//bUseResolvedSceneDepth가 true면 SceneDepth 대신 ResolveDecalSceneDepth가 만들어 둔 1-Sample 사본을 사용함
		void DrawDecalRenderItem(const RenderingData::DecalRenderItem& RenderItem, const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager, const FPRenderTargetData& SceneColor, const FPDepthStencilData& SceneDepth, float ViewportX, float ViewportY, float ViewportWidth, float ViewportHeight, bool bFlipCull = false, const RenderingData::CascadeShadowConstBuffer& ShadowItem = RenderingData::CascadeShadowConstBuffer(), unsigned int ShadowIndex = (unsigned int)-1, bool bUseResolvedSceneDepth = false);
		//HiddenActors가 주어지면(Reflection View) 해당 Actor 소유의 Decal은 제외함
		void DecalRenderPass(const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager, const FPRenderTargetData& SceneColor, const FPDepthStencilData& SceneDepth, float ViewportX, float ViewportY, float ViewportWidth, float ViewportHeight, bool bFlipCull = false, const RenderingData::CascadeShadowConstBuffer& ShadowItem = RenderingData::CascadeShadowConstBuffer(), unsigned int ShadowIndex = (unsigned int)-1, const std::vector<std::string>* HiddenActors = nullptr, bool bUseResolvedSceneDepth = false);

		//MeshRenderPass/SceneCaptureRenderPass에서 기존 Mesh들을 모두 그린 뒤 1회만 호출 (PlanarReflectionRenderPass에서는 호출하지 않음)
		void DrawOceanRenderItem(const RenderingData::OceanRenderItem& RenderItem, const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager, const RenderingData::CascadeShadowConstBuffer& ShadowItem, unsigned int ShadowIndex);
		void OceanRenderPass(const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager, const RenderingData::CascadeShadowConstBuffer& ShadowItem, unsigned int ShadowIndex);

		//MVPConstBuffer(World/View/Proj 및 파생 행렬)를 계산하는 전용 함수. DrawMeshRenderItem이 하던 계산과 동일함(Scale*Rotation*Location)
		RenderingData::MVPConstBuffer ComputeMVPConstBuffer(const FPMatrix& Location, const FPMatrix& Rotation, const FPMatrix& Scale, const RenderingData::CameraItem& CamItem);

		//MeshRenderPass의 DrawMeshRenderItem과 동일한 구조이나, RenderItem 하나를 여러 Instance로 GPU Instancing Draw한다
		//Instance별 데이터는 CPU에서 직접 Set하지 않고, 호출하는 쪽이 미리 만들어 넘긴 StructuredBuffer들을 그대로 받아 바인딩한다
		//(FPAssetManager::MakeStructuredBuffer로 생성한 FPStructuredBufferData::ShaderResourceView)
		//VSInstanceBufferSRVs/PSInstanceBufferSRVs : StructuredBuffer마다 (ShaderResourceView, Bind Slot)을 담아 배열로 넘김 - VS와 PS에 각각 따로 바인딩됨
		//(현재 EffectRenderPass는 VS·PS 양쪽 모두에 MVPConstBuffer 배열(Slot 0)과 FXInstanceItem : Axis/Size/Color 배열(Slot 10) 2개를 넘김)
		void DrawIndexedInstancedMeshRenderItem(const RenderingData::MeshRenderItem& RenderItem, const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager, const std::vector<RenderingData::StructuredBufferBindingInfo>& VSInstanceBufferSRVs, const std::vector<RenderingData::StructuredBufferBindingInfo>& PSInstanceBufferSRVs, UINT InstanceCount, const std::string& DepthStencilState, UINT StencilRef = 0, bool bDisablePixelShader = false, bool bFlipCull = false, bool bClipPlaneEnabled = false, const FPVector4& ClipPlane = FPVector4(), const FPMatrix& ReflectionViewProj = FPMatrix(), float ReflectionWeight = 0.0f, float FresnelBias = 0.0f, const RenderingData::CascadeShadowConstBuffer& ShadowItem = RenderingData::CascadeShadowConstBuffer(), unsigned int ShadowIndex = (unsigned int)-1);

		//FPEffectRenderList로부터 현재 프레임의 Effect(빌보드) 렌더링 데이터를 받아 View 기준(Back to Front)으로 정렬한 뒤,
		//같은 Mesh/Material(EffectBatchingKey)이 연속으로 나오는 구간을 Instance Batching해서 DrawIndexedInstancedMeshRenderItem으로 한 번에 그린다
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

		//SceneCaptureRenderPass sub-pass: single RenderItem draw
		void DrawSceneCaptureMeshItem(const RenderingData::MeshRenderItem& RenderItem, const RenderingData::SceneCaptureItem& CaptureItem, FPAssetManager* AssetManager, const std::string& DepthStencilState, const FPMatrix& ReflectionViewProj = FPMatrix(), float ReflectionWeight = 0.0f, float FresnelBias = 0.0f, const RenderingData::CascadeShadowConstBuffer& ShadowItem = RenderingData::CascadeShadowConstBuffer(), unsigned int ShadowIndex = (unsigned int)-1);


		//카메라 Near/Far, Light의 CascadeCount/DynamicShadowDistance/CascadeSplitLambda로 Cascade별 Near/Far 계산
		//TODO: 각 카메라가 사용되기 전에 호출될 예정 (현재는 호출하지 않음)
		std::vector<RenderingData::FPCascadeNearFar> CalculateCascadeNearFar(float CameraNear, float CameraFar, unsigned int CascadeCount, float DynamicShadowDistance, float CascadeSplitLambda);

		//CalculateCascadeNearFar() 호출 이후 사용. 매 카메라 사용 시(카메라별로) 호출되어야 함
		std::vector<RenderingData::FPCascadeFrustum> CalculateFrustumCascade(const RenderingData::CameraItem& CamItem, std::vector<RenderingData::FPCascadeNearFar> CascadeNearFarList);

		//Near/Far, Frustum, Light Shadow 설정을 받아 하나의 Cascade에 대한 Light View/Projection(LightVP) 계산
		FPMatrix CalculateCascadeLightViewProj(const RenderingData::FPCascadeNearFar& CascadeNearFar, const RenderingData::FPCascadeFrustum& CascadeFrustum, const RenderingData::FPCascadeShadowRenderItem& CascadeShadowItem, float& OutLightDepthRange, FPVector3& OutLightPosition);

		//카메라(또는 그에 대응하는 시점) 사용 시 Cascade별 LightVP를 계산해 CascadeShadowMapRenderPass()를 호출하고, 사용이 끝난 CSM(DepthStencilArray)은 Clear
		std::vector<RenderingData::CascadeShadowConstBuffer> UpdateCascadeShadowMaps(const RenderingData::CameraItem& CamItem);

		void ClearCascadeShadowMaps();

		void CascadeShadowMapMeshRenderPass(const RenderingData::CameraItem& ShadowCamItem, const RenderingData::FPShadowCascadeConstBuffer& ShadowCascadeCB, FPAssetManager* AssetManager);

		//Cascade Shadow Map 전용 Draw 함수 (Layered Rendering). 일반 DrawMeshRenderItem과 달리
		//Position Vertex Buffer만 사용하고, Material/Light/IBL/CascadeShadowMap SRV 등은 전혀 Binding하지 않는다.
		//ShadowGeometryShaderName : CascadeCount에 맞는 Variant Asset Name(RenderPass가 CascadeCount로부터 선택해 넘김)
		//ShadowCascadeItem : 해당 Light의 Cascade별 LightViewProj(GS b0)
		void DrawShadowMeshRenderItem(const RenderingData::MeshRenderItem& RenderItem, const std::string& ShadowGeometryShaderName, const RenderingData::FPShadowCascadeConstBuffer& ShadowCascadeItem, FPAssetManager* AssetManager);

		//RenderItem의 Bounding Sphere 중심과 CamItem의 월드 위치 사이의 거리 계산
		float CalculateDistanceFromCamera(const RenderingData::MeshRenderItem& RenderItem, const RenderingData::CameraItem& CamItem);

		//PreDepth(Front to Back) / Translucent(Back to Front) : CamItem 기준 깊이로 정렬한 Index 배열
		std::vector<size_t> SortMeshIndexByDepth(const std::vector<RenderingData::MeshRenderItem>& RenderList, const RenderingData::CameraItem& CamItem, bool bFrontToBack);

		//Shadow : 광원 위치를 Cam으로 하여 깊이(Bounding Sphere 중심 기준)로 정렬한 Index 배열
		std::vector<size_t> SortMeshIndexForShadow(const std::vector<RenderingData::MeshRenderItem>& RenderList, const RenderingData::CameraItem& CamItem);

		//UI : 지정된 Priority로 정렬한 Index 배열
		std::vector<size_t> SortUIIndexByPriority(const std::vector<RenderingData::UIContextItem>& RenderList);

	public:
		Renderer(RenderingDevice& Device);

		//Render List 생성 함수
		void CreateCamList();
		void CreateMeshRenderList();
		void CreateOceanRenderList();
		void CreateDecalRenderList();
		void CreateGizmoRenderList();
		void CreateUIRenderList();
		void CreateLightRenderList();
		void CreateSkyLightRenderList();
		void CreateCascadeShadowRenderList();

		void CreateNormalRenderList();
		void CreateSceneCaptureList();
		void CreatePlanarReflectionList();
		void CreatePostProcessList();

		//RenderPass 함수
		void ClearDepthStencil();

		void RenderTargetPresent();

		//Asset Loading 중 매 Frame 호출 : FPAssetLoadingSystem 의 진행률로 Loading Screen 을 BackBuffer 에 그림 (Present 는 호출한 쪽이 수행)
		//PreLoad 가 끝나기 전에는 호출하지 않음
		void LoadingScreenRenderPass();

		HRESULT InitializeRenderer(HWND hwnd);

		//Device 소실 대응 : Device가 소유한 객체(Font, Factory, Device, SwapChain, BackBuffer RTV, 상수 버퍼)의 해제/재생성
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
		void BakeBRDFLUT();

		void IBLBakeRenderPass();

		void GizmoRenderPass();

		void NormalRenderPass();

		//UIRenderPass 내부에서 Screen Space Canvas 합성(ScreenSpaceCanvasRenderPass) 후 UI 텍스트를 그림
		void UIRenderPass();

		//World Space UI : 등록된 FPWidgetComponent들의 Widget Tree를 각자의 Canvas RenderTarget에 그린 뒤, 현재 Scene Color RT에 3D Quad로 합성 (MeshRenderPass 이후, PostProcessRenderPass 이전)
		void WorldSpaceWidgetRenderPass();

		HRESULT Finalize();

		RenderingDevice& GetRenderingDevice();

		//RenderTarget 재생성 (임시)
		void ResizeRenderTarget();

		//렌더링 속성 변경
		void SetZEnable(bool State) { ZEnable = State; };
		void SetbFill(bool State) { bFill = State; };
		void SetbCull(bool State) { bCull = State; };
		void SetbNormal(bool State) { bNormal = State; };
};