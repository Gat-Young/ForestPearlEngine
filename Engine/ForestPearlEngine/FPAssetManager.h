#pragma once
#include <string>
#include <unordered_map>
#include "../ForestPearlEngine/Define/FPMath.h"
#include "FPGameInstanceSubSystem.h"
#include "Renderers/FPRenderingCommon.h"
#include "SoundCommon.h"
#include "Libraries/Ufbx/ufbx.h"
#include "FPAssetLoadingCommon.h"
#include <atomic>
#include <array>
#include <unordered_set>
#include <functional>

class FPStaticMesh;
class FPMaterial;
class FPMaterialInterface;
class FPOceanMaterial;

class FPAssetManager : public FPGameInstanceSubSystem
{
private:
	//GameSetting Data
	//무조건 1개만 보유
	FPGameSettingData* GameSettingData = nullptr;

	//Built-in Engine Asset
	// 엔진에서 기능상 필요한 Asset, 실제 GPU데이터는 ResourceList를 통해 동일하게 관리
	// ex) Quad2D_Mesh, 화면 해상도를 따라가는 RenderTarget, DepthStencil 등
	std::unordered_map<std::string, FPMeshData> LoadedBuiltInMesh;
	std::unordered_map<std::string, FPMaterialData> LoadedBuiltinMaterialData;
	std::unordered_map<std::string, FPVertexShaderData> LoadedBuiltInVertexShaderData;
	std::unordered_map<std::string, FPPixelShaderData> LoadedBuiltInPixelShaderData;

	std::unordered_map<std::string, FPRenderTargetTexture2DInfo> LoadedBuiltInRenderTargetTexture2DData;
	std::unordered_map<std::string, FPDepthStencilInfo> LoadedBuiltInDepthStencilData;


	//Data List
	std::unordered_map<std::string, FPTextureInfo> LoadedTextureData;
	std::unordered_map<std::string, FPTextureArrayInfo> LoadedTextureArrayData;
	std::unordered_map<std::string, FPMaterialData> LoadedMaterialData;

	//OceanMaterial JSON 원본 데이터 (실행 중에는 수정하지 않음, 일반 LoadedMaterialData 에는 등록하지 않음)
	std::unordered_map<std::string, FPOceanMaterialData> LoadedOceanMaterialData;

	//MaterialData 로 Shader / Parameter / Texture / Sampler 를 채움 (MakeMaterial · MakeOceanMaterial 공용). 실패하면 false
	//bConstantBufferMaterial : Material 값을 ConstantBuffer(b3)로 쓰는 Material (Ocean). MeshMVPBuffer 를 읽는 VS 를 쓰더라도 GPU Instancing Mesh Material 로 분류하지 않고 ConstantBuffer Reflection 을 수행함
	bool InitializeMaterial(FPMaterial* Material, const FPMaterialData& MaterialData, bool bPostProcess, bool bConstantBufferMaterial = false);
	std::unordered_map<std::string, FPStaticMeshData> LoadedStaticMeshData;
	std::unordered_map<std::string, FPVertexShaderData> LoadedVertexShaderData;
	std::unordered_map<std::string, FPPixelShaderData> LoadedPixelShaderData;
	std::unordered_map<std::string, FPGeometryShaderInfo> LoadedGeometryShaderInfo;
	std::unordered_map<std::string, FPMeshData> LoadedMeshData;
	std::unordered_map<std::string, FPMeshData> LoadedOceanMeshData;
	std::unordered_map<std::string, std::vector<FPActorData> > LevelData;
	std::unordered_map<std::string, std::string> GameModeData;
	std::string StartLevelName;

	//Resource List (실제 GPU 객체)
	std::unordered_map<std::string, FPVertexBufferData> MeshPositionVertexBuffer;
	std::unordered_map<std::string, FPVertexBufferData> MeshNormalVertexBuffer;
	std::unordered_map<std::string, FPVertexBufferData> MeshUVVertexBuffer;
	std::unordered_map<std::string, FPVertexBufferData> MeshColorVertexBuffer;
	std::unordered_map<std::string, FPIndexBufferData> MeshIndexBuffer;
	std::unordered_map<std::string, FPVertexBufferData> MeshTangentVertexBuffer;

	//Shader
	std::unordered_map<std::string, std::tuple<void*, void*, void*> > VertexShaderData;
	std::unordered_map<std::string, std::pair<void*, void*> > PixelShaderData;
	std::unordered_map<std::string, std::pair<void*, void*> > GeometryShaderData;

	//Texture
	std::unordered_map<std::string, FPTextureData> TextureData;
	std::unordered_map<std::string, FPTextureArrayData> TextureArrayData;

	//StructuredBuffer
	std::unordered_map<std::string, StructuredBufferDataInfo> LoadedStructuredBufferDataInfo;
	std::unordered_map<std::string, FPStructuredBufferData> StructuredBufferData;

	//RenderTarget
	std::unordered_map<std::string, FPRenderTargetTexture2DInfo> LoadedRenderTargetTexture2DData;
	std::unordered_map<std::string, FPRenderTargetData> RenderTargetData;

	//Sound
	std::unordered_map<std::string, FPSoundInfo> SoundInfoData;
	std::unordered_map<std::string, FPSoundData> SoundData;

	//Font : Info = JSON 설명 데이터(Device 소실 후 복구에도 유지), FontData = 실제 SpriteFont (소유권은 이 클래스에만 있음)
	std::unordered_map<std::string, FPFontInfo> LoadedFontInfoData;
	std::unordered_map<std::string, FPFontData> FontData;
	mutable std::unordered_set<std::string> ReportedMissingFontNames;	//없는 Font 이름을 매 프레임 반복 출력하지 않기 위한 기록

	//Mip Chain RenderTarget (IBL PrefilteredMap)
	//Mip Chain RenderTarget 생성 정보 저장 (일반 RenderTarget과 생성 호출이 달라 별도 map 사용, 범용 AssetManager 운용 함수로 남겨둠)
	std::unordered_map<std::string, FPMipChainRenderTargetTexture2DInfo> LoadedMipChainRenderTargetTexture2DData;
	std::unordered_map<std::string, FPMipChainRenderTargetData> MipChainRenderTargetData;

	//IBL 굽기 대기 큐 (SetSphereMap에서 쌓고 Renderer가 프레임마다 가져가서 비움)
	std::vector<FPPendingIBLBakeRequest> PendingIBLBakeRequests;

	//BRDF_LUT는 SkyLight와 무관한 엔진 전역 자원이라 별도 저장소를 쓴다 (자원 소실시 Renderer BakeBRDFLUT 함수를 다시 호출해야 함)
	std::unordered_map<std::string, std::string> LoadedBRDFLUT;

	//IBL Irradiance Prefiltered 맵을 BakeQueue에 다시 넣을 때 쓰는 저장소 (Key: 결과 텍스처 이름, Value: 원본 SphereMap 이름)
	std::unordered_map<std::string, std::string> LoadedIrradianceMap;
	std::unordered_map<std::string, std::string> LoadedPrefilteredMap;

	//DepthStencil
	std::unordered_map<std::string, FPDepthStencilInfo> LoadedDepthStencilData;
	std::unordered_map<std::string, FPDepthStencilData> DepthStencilData;

	//DepthStencil Array
	std::unordered_map<std::string, FPDepthStencilArrayInfo> LoadedDepthStencilArrayData;
	std::unordered_map<std::string, FPDepthStencilArrayData> DepthStencilArrayData;

	//Cascade Shadow Map 이름 자동 생성용 Counter
	unsigned int CascadeShadowMapCount = 0;

	//Ocean Mesh 이름 자동 생성에 사용하는 카운터
	unsigned int OceanMeshCount = 0;

	//DepthStencill State
	std::unordered_map<std::string, FPDepthStencilStateInfo> LoadedDepthStencilStateData;
	std::unordered_map<std::string, FPDepthStencilStateData> DepthStencilStateData;

	//BlendState
	std::unordered_map<std::string, FPBlendStateInfo> LoadedBlendStateData;
	std::unordered_map<std::string, FPBlendStateData> BlendStateData;

	//RasterizerState
	std::unordered_map<std::string, FPRasterizerStateInfo> LoadedRasterizerStateData;
	std::unordered_map<std::string, FPRasterizerStateData> RasterizerStateData;

	//SamplerState
	std::unordered_map<std::string, FPSamplerStateInfo> LoadedSamplerStateData;
	std::unordered_map<std::string, FPSamplerStateData> SamplerStateData;

	//FBX -> CPU Mesh 데이터 변환 함수들 : 멤버 상태를 읽거나 쓰지 않으므로 static (Worker Thread 에서 동시에 호출해도 안전)
	static bool CalculateTriangleTangent(const POSITION_VERTEX& P0, const POSITION_VERTEX& P1, const POSITION_VERTEX& P2,
									const UV_VERTEX& UV0, const UV_VERTEX& UV1, const UV_VERTEX& UV2,
										FPVector3& OutTangent, FPVector3& OutBinormal);

	static bool SameTangentAttributes(const FPMeshData& Mesh, uint32_t A, uint32_t B);
	
	static float CalculateCornerAngle(const FPMeshData& Mesh, size_t Base, size_t LocalCorner);

	static bool GenerateTangents(FPMeshData& MeshData);

	static std::string ConvertUfbxString(ufbx_string String);
	static struct FPMeshData ConvertUfbxMesh(const ufbx_mesh* Mesh, const ufbx_node* Node);

	//GPU Resource 생성 작업 (FPAssetCreateJob) 의 실행 기록
	//  CreatedAssetKeys : ExecuteAssetCreateJob 이 GPU Resource 를 만든 Asset ("<Kind>:<Name>")
	//  비동기 Loading 중 Device 소실 복구가 "이미 만들어진 Asset 만" 다시 만들고, 아직 만들지 않은 Asset 은 Loading Queue 에 맡기기 위해 사용
	std::unordered_set<std::string> CreatedAssetKeys;
	//  RecreateAssetKeys : Device 소실 전에 만들어져 있어 다시 만들어야 하는 Asset (다시 만들면 CreatedAssetKeys 로 옮김)
	std::unordered_set<std::string> RecreateAssetKeys;
	//  FailedAssetKeys : 설명 데이터는 있지만 GPU Resource 생성에 실패한 Asset
	std::unordered_set<std::string> FailedAssetKeys;
	bool bAsyncLoadingActive = false;

	//종류별 GPU Resource 생성 누적 시간 / 개수 (성능 비교용)
	std::array<double, static_cast<size_t>(FPAssetCreateKind::FPAssetCreateKind_MAX_)> CreateKindMs{};
	std::array<unsigned int, static_cast<size_t>(FPAssetCreateKind::FPAssetCreateKind_MAX_)> CreateKindCount{};

	//동기 방식 LoadFbxData 가 이미 읽은 FBX 파일 (Owner + 정규화한 경로). NodeName 이 FBX 의 실제 노드와 맞지 않는 StaticMesh 가 많아도 같은 FBX 를 반복해서 읽지 않음
	std::unordered_set<std::string> LoadedFbxFileKeys;

	//Worker Thread 가 미리 만들어 둔 GPU Texture (SRV, Key = Texture 이름). MakeTexture 가 가져가 등록하며 비움
	std::unordered_map<std::string, void*> PrecreatedTextureSRV;

	//새로 등록된 Texture 이름 (FPAssetLoadingSystem 이 Texture Task 를 만들 때 가져가며 비움)
	std::vector<std::string> PendingTextureNames;

	//새로 등록된 StaticMesh 이름 (FPAssetLoadingSystem 이 FBX Task 를 만들 때 가져가며 비움)
	std::vector<std::string> PendingStaticMeshNames;

	//Renderer 가 공용으로 쓰는 StaticMesh (Key = StaticMesh 이름). Loading 이 끝난 뒤 한 번만 만들고, 소유권은 이 클래스에만 있음
	//GPU Resource 는 갖지 않고 Mesh Buffer 를 이름으로 참조하므로 Device 소실 복구 때 다시 만들지 않음
	std::unordered_map<std::string, FPStaticMesh*> RendererSharedStaticMesh;

	static std::string MakeAssetCreateKey(FPAssetCreateKind Kind, const std::string& Name);

public:
	FPAssetManager() = default;
	~FPAssetManager() { ReleaseRendererSharedStaticMesh(); ReleaseAllFontData(); }	//공용 StaticMesh 와 SpriteFont 는 이 클래스가 소유하므로 종료할 때 소멸

	//Asset 설명 데이터로 GPU Resource 를 생성할 작업 목록을 만듦 (등록된 Loaded* 를 AllAssetDataCreate 의 기존 생성 순서대로 순회)
	//  Filter : All = 전부, NotCreated = 아직 만들지 않은 것만 (PreLoad 에서 이미 만든 Asset 중복 생성 방지), CreatedOnly = 이미 만든 것만 (비동기 Loading 중 Device 복구)
	//  bIncludeStaticMeshFbx : FBX 를 동기로 읽는 작업 포함 / bIncludeMeshBuffers : 읽어 둔 Mesh(LoadedMeshData · Ocean) 의 Buffer 작업 포함
	enum class FPAssetCreateJobFilter { All, NotCreated, CreatedOnly };
	//  ExcludeKindMask : 목록에서 뺄 종류 (비트 = 1 << FPAssetCreateKind). 비동기 Loading 은 CPU 데이터가 도착한 뒤 만드는 Texture · TextureArray 를 뺌
	static constexpr unsigned int AssetCreateKindBit(FPAssetCreateKind Kind) { return 1u << static_cast<unsigned int>(Kind); }
	void CollectAssetCreateJobs(std::vector<FPAssetCreateJob>& OutJobs, FPAssetCreateJobFilter Filter, bool bIncludeStaticMeshFbx, bool bIncludeMeshBuffers, unsigned int ExcludeKindMask = 0) const;

	//작업 하나를 실행해 GPU Resource 를 만들고 생성 기록(CreatedAssetKeys) 에 남김. 설명 데이터가 없으면 false
	bool ExecuteAssetCreateJob(const FPAssetCreateJob& Job);

	//ExecuteAssetCreateJob 이 false 를 돌려준 이유가 "설명 데이터는 있지만 생성 실패" 인지 확인
	bool IsAssetCreateFailed(const FPAssetCreateJob& Job) const { return FailedAssetKeys.count(MakeAssetCreateKey(Job.Kind, Job.Name)) > 0; }

	//Asset Create 작업 한 건의 이름을 Loading Screen 에 표시하기 위한 문자열
	static const char* GetAssetCreateKindName(FPAssetCreateKind Kind);

	//PreLoad 로 등록된 Asset 의 GPU Resource 를 동기 방식으로 모두 생성 (Loading Screen 출력 전 필요)
	void CreatePreLoadAssets();

	//모든 Asset Data를 객체 생성 (동기 방식 전체 생성 : 동기 Loading 모드 · Device 소실 복구가 사용. 비동기 Loading 에서는 일반 초기화에 호출하지 않음)
	//  KeepGoing 이 false 를 돌려주면 중단하고 false (남은 Asset 은 다음 복구에서 다시 만듦)
	bool AllAssetDataCreate(const std::function<bool()>& KeepGoing = {});

	//비동기 Loading 이 진행 중인 동안 true : Device 소실 복구가 만들어 둔 Asset 만 다시 생성함
	void SetAsyncLoadingActive(bool bActive) { bAsyncLoadingActive = bActive; }
	bool IsAsyncLoadingActive() const { return bAsyncLoadingActive; }

	//GPU Resource 생성 시간 통계 문자열 (종류별 누적 ms / 개수) 과 초기화
	std::string MakeAssetCreateStatsText() const;
	void ResetAssetCreateStats();

	//새로 등록된 StaticMesh 이름을 가져가며 비움
	std::vector<std::string> ConsumePendingStaticMeshNames();

	//새로 등록된 Texture 이름을 가져가며 비움
	std::vector<std::string> ConsumePendingTextureNames();

	//Texture 파일 경로 (Owner 에 따라 Game / Engine Asset Root)
	static std::string MakeTextureFilePath(const FPTextureInfo& TextureInfo);

	//Texture Worker : 기존 DDS FromFile 방식(Immediate Context 를 쓰지 않는 형태)으로 Worker Thread 에서 GPU Texture 까지 만듦
	// AssetManager 의 공유 데이터에는 접근하지 않으므로 Worker Thread 에서 호출 가능. Device 를 교체하는 Device 복구 중에는 호출하면 안 됨
	// 결과 Kind == None 이면 Worker 가 만들지 않은 것 : Main Thread 의 MakeTexture 가 기존처럼 파일에서 직접 만듦
	//   (WIC · CubeMap WIC · Mip 자동 생성에 Immediate Context 가 필요한 DDS · 만들기 실패)
	static void CreateTextureOnWorker(const std::string& FilePath, const std::string& Type, bool bCubeMap, FPTextureCpuData& OutData);

	//Worker Thread 가 만든 GPU Texture 를 넘겨받아 보관 (Main Thread. MakeTexture 가 사용)
	void AddPrecreatedTexture(const std::string& TextureName, void* ShaderResourceView);

	//미리 만들어 둔 GPU Texture 를 모두 해제 (Device 소실 복구 : 옛 Device 의 SRV 이므로 버리고 MakeTexture 가 파일에서 다시 만들게 함)
	void DiscardPrecreatedTextures();

	//FBX 파일 경로 (Owner 에 따라 Game / Engine Asset Root)
	static std::string MakeFbxFilePath(const FPStaticMeshData& StaticMeshData);

	//FBX 파일 하나를 읽어 CPU Mesh 데이터로 변환 (AssetManager 의 공유 데이터를 건드리지 않음 : Worker Thread 에서 호출 가능)
	// FbxFileStem : NodeName 접두어 ("<FbxFileStem>_<FBX 노드 이름>")
	// pCancel 이 true 가 되면 가능한 지점에서 중단하고 false 반환 (OutError = "Cancelled")
	static bool LoadFbxCPUData(const std::string& FilePath, const std::string& FbxFileStem, std::vector<FPMeshData>& OutMeshes, std::string& OutError, const std::atomic<bool>* pCancel = nullptr);

	////////////////////////////
	//
	// 자원 소실(Device Lost) 대응
	//
	// Asset(GPU 객체)만 다룬다. Device(Factory/Device/SwapChain/상수 버퍼)는 RenderingDevice가 담당한다.
	// Release 함수는 Resource List의 GPU 객체를 해제하고 Resource List를 비운다.
	// 설명 데이터(Loaded*)와 Sound(FMOD)는 Device와 무관하므로 건드리지 않는다.
	//

	//Mesh Buffer 해제 (BuiltIn / FBX / Gizmo / Ocean Mesh가 모두 같은 저장소를 사용)
	void ReleaseMeshBufferData();

	//Texture / Texture Array 해제
	void ReleaseTextureData();
	void ReleaseTextureArrayData();

	//Shader 해제 (Vertex / Pixel / Geometry Shader와 Shader Code, Input Layout)
	void ReleaseShaderData();

	//RenderTarget / Mip Chain RenderTarget 해제 (BRDF LUT, IBL 결과물 포함)
	void ReleaseRenderTargetData();
	void ReleaseMipChainRenderTargetData();

	//DepthStencil / DepthStencil Array 해제 (Cascade Shadow Map 포함)
	void ReleaseDepthStencilData();
	void ReleaseDepthStencilArrayData();

	//State 해제
	void ReleaseDepthStencilStateData();
	void ReleaseBlendStateData();
	void ReleaseRasterizerStateData();
	void ReleaseSamplerStateData();

	//StructuredBuffer 해제 (사용하는 쪽이 필요할 때 다시 만들기 때문에 복구 시 별도 재생성은 없음)
	void ReleaseStructuredBufferData();

	//위 Release 함수를 의존 순서대로 묶은 일괄 해제 (Device 소실 복구 및 Device 재생성 전에 호출)
	void ReleaseAllAssetData();

	//일괄 재생성 (Device 재생성이 끝난 뒤 호출)
	// 1. AllAssetDataCreate로 설명 데이터 기반 GPU 객체를 모두 다시 생성 (Ocean Mesh 포함)
	// 2. 소실 전에 구워져 있던 IBL(Irradiance / Prefiltered)을 굽기 큐에 다시 요청
	// 단, BRDF LUT는 Renderer 소관이므로 호출한 쪽이 Renderer::BakeBRDFLUT를 이어서 호출해야 함
	//  KeepGoing : Asset 사이마다 호출 (Window Message 처리용). Device 가 다시 소실되었거나 KeepGoing 이 false 면 false
	bool RecreateAllAssetData(const std::function<bool()>& KeepGoing = {});

	//복구에 필요한 Resource 가 실제로 만들어졌는지 확인. 실패하면 OutFailed 에 첫 번째 Resource 이름
	bool VerifyRecoveredResources(std::string& OutFailed);

	//실행 중에 만든 RenderTarget 하나를 해제 (없으면 아무것도 하지 않음)
	void ReleaseRenderTarget(const std::string& RenderTargetName);

	//Gizmo Vertex Buffer 생성
	void MakeGizmoVertexBuffer(std::vector<struct VERTEX>& Mesh, const std::string& GizemoMeshPath);

	//Buffer 생성
	bool MakeMeshBuffer(FPMeshData& MeshData);
	void* MakePositionVertexBuffer(std::vector<struct POSITION_VERTEX>& Mesh);
	void* MakeColorVertexBuffer(std::vector<struct COLOR_VERTEX>& Mesh);
	void* MakeNormalVertexBuffer(std::vector<struct NORMAL_VERTEX>& Mesh);
	void* MakeUVVertexBuffer(std::vector<struct UV_VERTEX>& Mesh);
	void* MakeIndex16BitBuffer(std::vector<struct INDEX_16BIT>& Mesh);
	void* MakeIndex32BitBuffer(std::vector<struct INDEX_32BIT>& Mesh);
	void* MakeTangentVertexBuffer(std::vector<struct TANGENT_VERTEX>& Mesh);

	//Shader 생성
	bool MakeVertexShader(FPVertexShaderData& VertexShaderData);
	bool MakePixelShader(FPPixelShaderData& PixelShaderData);
	bool MakeGeometryShader(FPGeometryShaderInfo& GeometryShaderInfo);

	//FBX Load
	void LoadFbxData(FPStaticMeshData& StaticMeshData);

	//BuiltIn Mesh
	void AddBuiltInMeshData(const std::string& MeshName, FPMeshData& MeshData);
	FPMeshData& GetBuiltInMeshData(const std::string& MeshName);
	bool HasBuiltInMeshData(const std::string& MeshName);

	//BuiltIn Material
	FPMaterialData& GetBuiltInMaterialData(const std::string& MaterialName);
	void AddBuiltInMaterialData(const std::string& MaterialName, FPMaterialData& MaterialData);
	bool HasBuiltInMaterialData(const std::string& MaterialName);

	//BuiltIn Vertex Shader
	FPVertexShaderData& GetBuiltInVertexShaderData(const std::string& VertexShaderName);
	void AddBuiltInVertexShaderData(const std::string& VertexShaderName, FPVertexShaderData& VertexShaderData);
	bool HasBuiltInVertexShaderData(const std::string& VertexShaderName);

	//BuiltIn Pixel Shader
	FPPixelShaderData& GetBuiltInPixelShaderData(const std::string& PixelShaderName);
	void AddBuiltInPixelShaderData(const std::string& PixelShaderName, FPPixelShaderData& PixelShaderData);
	bool HasBuiltInPixelShaderData(const std::string& PixelShaderName);

	//BuiltIn Render Target Texture 2D Info
	FPRenderTargetTexture2DInfo& GetBuiltInRenderTargetTexture2DInfoData(const std::string& RenderTargetTexture2DName);
	void AddBuiltInRenderTargetTexture2DData(const std::string& RenderTargetTexture2DName, FPRenderTargetTexture2DInfo& RenderTargetTexture2DData);
	bool HasBuiltInRenderTargetTexture2DData(const std::string& RenderTargetTexture2DName);

	//BuiltIn DepthStencil Info
	FPDepthStencilInfo& GetBuiltInDepthStencilInfoData(const std::string& DepthStencilName);
	void AddBuiltInDepthStencilInfoData(const std::string& DepthStencilName, FPDepthStencilInfo& DepthStencilyData);
	bool HasBuiltInDepthStencilInfoData(const std::string& DepthStencilName);

	//BuiltIn Render Target / DepthStencil 전체 크기 갱신 (해상도 대응)
	bool ResizeBuiltInRenderTargetAndDepthStencil();

	//Mesh
	void AddMeshData(const std::string& ModelNodeName, FPMeshData& MeshData);
	void AddMeshData(const std::string& ModelNodeName, FPMeshData&& MeshData);	//복사 없이 이동 (Worker Thread 가 만든 CPU 데이터 등록)
	FPMeshData& GetMeshData(const std::string& FbxPath);
	bool HasMeshData(const std::string& ModelNodeName);

	//Ocean Mesh
	void AddOceanMeshData(const std::string& MeshName, FPMeshData& MeshData);
	FPMeshData& GetOceanMeshData(const std::string& MeshName);
	bool HasOceanMeshData(const std::string& MeshName);
	void RemoveOceanMeshData(std::string MeshName);
	std::string MakeOceanMeshBuffer(FPMeshData& MeshData);

	//각 필요한 정점 버퍼에 값 추가

	//Position
	void AddPositionVertexBuffer(const std::string& FbxPath, FPVertexBufferData& PositionVertexBuffer);
	void AddPositionVertexBuffer(const std::string& FbxPath, void* VertexBuffer, unsigned long VBSize, unsigned long VBCnt, unsigned long Stride, unsigned long Offset);
	bool HasPositionBuffer(const std::string& MeshPath);
	FPVertexBufferData GetPositionVertexBuffer(const std::string& MeshPath);

	//Color
	void AddColorVertexBuffer(const std::string& FbxPath, FPVertexBufferData& ColorVertexBuffer);
	void AddColorVertexBuffer(const std::string& FbxPath, void* VertexBuffer, unsigned long VBSize, unsigned long VBCnt, unsigned long Stride, unsigned long Offset);
	bool HasColorBuffer(const std::string& MeshPath);
	FPVertexBufferData GetColorVertexBuffer(const std::string& MeshPath);

	//Normal
	void AddNormalVertexBuffer(const std::string& FbxPath, FPVertexBufferData& NormalVertexBuffer);
	void AddNormalVertexBuffer(const std::string& FbxPath, void* VertexBuffer, unsigned long VBSize, unsigned long VBCnt, unsigned long Stride, unsigned long Offset);
	bool HasNormalBuffer(const std::string& MeshPath);
	FPVertexBufferData GetNormalVertexBuffer(const std::string& MeshPath);

	//UV
	void AddUVVertexBuffer(const std::string& FbxPath, FPVertexBufferData& UVVertexBuffer);
	void AddUVVertexBuffer(const std::string& FbxPath, void* VertexBuffer, unsigned long VBSize, unsigned long VBCnt, unsigned long Stride, unsigned long Offset);
	bool HasUVBuffer(const std::string& MeshPath);
	FPVertexBufferData GetUVVertexBuffer(const std::string& MeshPath);

	//Index
	void AddIndexBuffer(const std::string& FbxPath, FPIndexBufferData& PositionVertexBuffer);
	void AddIndexBuffer(const std::string& FbxPath, void* IndexBuffer, unsigned long IBSize, unsigned long IBCnt, unsigned long FaceCnt, unsigned long Stride, unsigned long Offset);
	bool HasIndexBuffer(const std::string& MeshPath);
	FPIndexBufferData GetIndexBuffer(const std::string& MeshPath);

	//Tangent
	void AddTangentVertexBuffer(const std::string& FbxPath, FPVertexBufferData& TangentVertexBuffer);
	void AddTangentVertexBuffer(const std::string& FbxPath, void* VertexBuffer, unsigned long VBSize, unsigned long VBCnt, unsigned long Stride, unsigned long Offset);
	bool HasTangentBuffer(const std::string& MeshPath);
	FPVertexBufferData GetTangentVertexBuffer(const std::string& MeshPath);

	//StaticMesh
	FPStaticMesh* GetStaticMesh(const std::string& StaticMeshName);	//호출할 때마다 새로 만듦 : 소유권은 호출한 쪽에 있으며 다 쓰면 delete
	FPStaticMeshData& GetStaticMeshData(const std::string& StaticMeshName);
	void AddStaticMeshData(const std::string& StaticMeshName, FPStaticMeshData* StaticMeshData);
	bool HasStaticMeshData(const std::string& StaticMeshName);

	//Renderer 공용 StaticMesh
	//  Make : 모든 Asset Loading 이 끝난 뒤 호출 (StaticMesh 설명 데이터 · Mesh 데이터 · Material 이 필요). 이미 만든 것은 건너뛰고, 하나라도 만들지 못하면 false
	//  Get : 만들어 둔 것을 반환 (없으면 nullptr). 반환한 객체는 AssetManager 소유이므로 delete 하지 않음
	bool MakeRendererSharedStaticMesh();
	FPStaticMesh* GetRendererSharedStaticMesh(const std::string& StaticMeshName) const;
	void ReleaseRendererSharedStaticMesh();

	//Texture
	FPTextureData& GetTextureData(const std::string& TextureName);
	void AddTextureData(const std::string& TextureName, FPTextureData& TextureData);
	bool HasTextureData(const std::string& TextureName);
	bool MakeTexture(FPTextureInfo& TextureInfo);

	//Texture Array
	FPTextureArrayData& GetTextureArrayData(const std::string& TextureArrayName);
	void AddTextureArrayData(const std::string& TextureArrayName, FPTextureArrayData& TextureArrayData);
	bool HasTextureArrayData(const std::string& TextureArrayName);
	bool MakeTextureArray(FPTextureArrayInfo& TextureInfo);

	//Texture Info
	FPTextureInfo& GetTextureInfoData(const std::string& TextureName);
	void AddTextureInfoData(const std::string& TextureName, FPTextureInfo& TextureData);
	bool HasTextureInfoData(const std::string& TextureName);

	//Texture Array Info
	FPTextureArrayInfo& GetTextureArrayInfoData(const std::string& TextureArrayName);
	void AddTextureArrayInfoData(const std::string& TextureArrayName, FPTextureArrayInfo& TextureArrayData);
	bool HasTextureArrayInfoData(const std::string& TextureArrayName);
	
	//StructuredBuffer Info
	StructuredBufferDataInfo& GetStructuredBufferDataInfo(const std::string& Name);
	void AddStructuredBufferDataInfo(const std::string& Name, StructuredBufferDataInfo& Info);
	bool HasStructuredBufferDataInfo(const std::string& Name);

	//StructuredBuffer Data (Buffer + SRV)
	FPStructuredBufferData& GetStructuredBufferData(const std::string& Name);
	void AddStructuredBufferData(const std::string& Name, FPStructuredBufferData& Data);
	bool HasStructuredBufferData(const std::string& Name);
	bool MakeStructuredBuffer(const std::string& Name, void* BufferData, unsigned int StructureByteStride, unsigned int ElementCount);

	//사용하는 쪽 호출용 : 이름에 해당하는 데이터가 없으면 생성하고, 있으면 만들어 놓은 데이터를 그대로 반환
	FPStructuredBufferData& GetOrCreateStructuredBufferData(const std::string& Name, void* BufferData, unsigned int StructureByteStride, unsigned int ElementCount);

	//Render Target Texture 2D Info
	FPRenderTargetTexture2DInfo& GetRenderTargetTexture2DInfoData(const std::string& RenderTargetTexture2DName);
	void AddRenderTargetTexture2DData(const std::string& RenderTargetTexture2DName, FPRenderTargetTexture2DInfo& RenderTargetTexture2DData);
	bool HasRenderTargetTexture2DData(const std::string& RenderTargetTexture2DName);

	//Render Target Data
	FPRenderTargetData& GetRenderTargetData(const std::string& RenderTargetName);
	void AddRenderTargetData(const std::string& RenderTargetName, FPRenderTargetData& RenderTargetData);
	bool HasRenderTargetData(const std::string& RenderTargetName);
	bool MakeRenderTarget(FPRenderTargetTexture2DInfo& RenderTargetInfo);
	bool MakeBuiltInRenderTarget(FPRenderTargetTexture2DInfo& RenderTargetInfo);

//Mip Chain Render Target Data (IBL PrefilteredMap)
	FPMipChainRenderTargetData& GetMipChainRenderTargetData(const std::string& RenderTargetName);
	void AddMipChainRenderTargetData(const std::string& RenderTargetName, FPMipChainRenderTargetData& RenderTargetData);
	bool HasMipChainRenderTargetData(const std::string& RenderTargetName);

	//Mip Chain Render Target Texture 2D Info (범용 AssetManager 운용 함수)
	FPMipChainRenderTargetTexture2DInfo& GetMipChainRenderTargetTexture2DInfoData(const std::string& RenderTargetTexture2DName);
	void AddMipChainRenderTargetTexture2DData(const std::string& RenderTargetTexture2DName, FPMipChainRenderTargetTexture2DInfo& RenderTargetTexture2DData);
	bool HasMipChainRenderTargetTexture2DData(const std::string& RenderTargetTexture2DName);

	bool MakeMipChainRenderTarget(FPMipChainRenderTargetTexture2DInfo& RenderTargetInfo);

	//IBL 굽기 요청 (이미 구워져 있으면 큐에 쌓지 않고 재사용) / 소비 (가져가면서 큐를 비움)
	void RequestIBLBake(std::string SourceSphereMap, std::string IrradianceMapName, std::string PrefilteredMapName);
	std::vector<FPPendingIBLBakeRequest> ConsumePendingIBLBakeRequests();

	//BRDF_LUT 자원 소실 대응용 저장소 (복구시 Renderer BakeBRDFLUT를 다시 호출)
	bool HasLoadedBRDFLUT(const std::string& Name);
	std::string& GetLoadedBRDFLUT(const std::string& Name);
	void AddLoadedBRDFLUT(const std::string& Name);

	//IBL 자원 소실 대응용 저장소 (BakeQueue에 다시 넣을 때 사용)
	bool HasLoadedIrradianceMap(const std::string& Name);
	std::string& GetLoadedIrradianceMap(const std::string& Name);
	void AddLoadedIrradianceMap(const std::string& Name, const std::string& SourceSphereMap);

	bool HasLoadedPrefilteredMap(const std::string& Name);
	std::string& GetLoadedPrefilteredMap(const std::string& Name);
	void AddLoadedPrefilteredMap(const std::string& Name, const std::string& SourceSphereMap);

	//DepthStencil Info
	FPDepthStencilInfo& GetDepthStencilInfoData(const std::string& DepthStencilName);
	void AddDepthStencilInfoData(const std::string& DepthStencilName, FPDepthStencilInfo& DepthStencilyData);
	bool HasDepthStencilInfoData(const std::string& DepthStencilName);

	//DepthStencil Data
	FPDepthStencilData& GetDepthStencilData(const std::string& DepthStencilName);
	void AddDepthStencilData(const std::string& DepthStencilName, FPDepthStencilData& TextureData);
	bool HastDepthStencilData(const std::string& DepthStencilName);
	bool MakeDepthStencil(FPDepthStencilInfo& DepthStecilInfo);
	bool MakeBuiltInDepthStencil(FPDepthStencilInfo& DepthStecilInfo);
	std::unordered_map<std::string, FPDepthStencilData>& GetDepthStencilDataMap(); //살짝 아쉬움

	//DepthStencil Array Info
	FPDepthStencilArrayInfo& GetDepthStencilArrayInfoData(const std::string& DepthStencilArrayName);
	void AddDepthStencilArrayInfoData(const std::string& DepthStencilArrayName, FPDepthStencilArrayInfo& DepthStencilArrayInfo);
	bool HasDepthStencilArrayInfoData(const std::string& DepthStencilArrayName);

	//DepthStencil Array Data
	FPDepthStencilArrayData& GetDepthStencilArrayData(const std::string& DepthStencilArrayName);
	void AddDepthStencilArrayData(const std::string& DepthStencilArrayName, FPDepthStencilArrayData& DepthStencilArrayData);
	bool HasDepthStencilArrayData(const std::string& DepthStencilArrayName);
	bool MakeDepthStencilArray(FPDepthStencilArrayInfo& DepthStencilArrayInfo);
	std::unordered_map<std::string, FPDepthStencilArrayData>& GetDepthStencilArrayDataMap();

	//Cascade Shadow Map 생성/갱신 (자동 할당된 Name을 반환)
	std::string CreateCascadeShadowMap(unsigned int CascadeCount, unsigned int ShadowResolution);
	void UpdateCascadeShadowMap(std::string CascadeShadowMapName, unsigned int CascadeCount, unsigned int ShadowResolution);


	//DepthStencilState Info
	FPDepthStencilStateInfo& GetDepthStencilStateInfoData(const std::string& DepthStencilStateName);
	void AddDepthStencilStateInfoData(const std::string& DepthStencilStateName, FPDepthStencilStateInfo& DepthStencilStateData);
	bool HasDepthStencilStateInfoData(const std::string& DepthStencilStateName);

	//DepthStencilState Data
	FPDepthStencilStateData& GetDepthStencilStateData(const std::string& DepthStencilStateName);
	void AddDepthStencilStateData(const std::string& DepthStencilStateName, FPDepthStencilStateData& DepthStencilStateData);
	bool HasDepthStencilStateData(const std::string& DepthStencilStateName);
	bool MakeDepthStencilState(FPDepthStencilStateInfo& DepthStencilStateInfo);

	//Hardware Stencil Test 를 쓰는 Decal 용 DepthStencilState : Depth Test/Write 끔, Stencil 은 EQUAL 비교만 하고 기록하지 않음 (WriteMask = 0, Front · Back Face 동일 규칙)
	//StencilReadMask 는 State 생성 시 결정되므로 ReadMask 별로 한 번만 만들어 재사용함 (StencilRef 는 State 를 바인딩할 때 전달)
	FPDepthStencilStateData& GetDecalStencilState(uint8_t StencilReadMask);

	//Depth 를 기록하면서 Depth Test 를 통과한 Pixel 에 Stencil 의 WriteMask Bit 만 REPLACE 로 기록하는 DepthStencilState (Ocean 용 : DS_DEPTH_ON 과 같은 DepthFunc, Front · Back Face 동일 규칙)
	//WriteMask 별로 한 번만 만들어 재사용함 (기록할 값은 State 를 바인딩할 때 StencilRef 로 전달)
	FPDepthStencilStateData& GetDepthOnStencilWriteState(uint8_t StencilWriteMask);

	//BlendState Info
	FPBlendStateInfo& GetBlendStateInfoData(const std::string& BlendStateName);
	void AddBlendStateInfoData(const std::string& BlendStateName, FPBlendStateInfo& BlendStateInfoData);
	bool HasBlendStateInfoData(const std::string& BlendStateName);

	//BlendState Data
	FPBlendStateData& GetBlendStateData(const std::string& BlendStateName);
	void AddBlendStateData(const std::string& BlendStateName, FPBlendStateData& BlendStateData);
	bool HasBlendStateData(const std::string& BlendStateName);
	bool MakeBlendState(FPBlendStateInfo& BlendStateInfo);

	//RasterizerState Info
	FPRasterizerStateInfo& GetRasterizerStateInfoData(const std::string& RasterizerStateName);
	void AddRasterizerStateInfoData(const std::string& RasterizerStateName, FPRasterizerStateInfo& RasterizerStateInfoData);
	bool HasRasterizerStateInfoData(const std::string& RasterizerStateName);

	//RasterizerState Data
	FPRasterizerStateData& GetRasterizerStateData(const std::string& RasterizerStateName);
	void AddRasterizerStateData(const std::string& RasterizerStateName, FPRasterizerStateData& RasterizerStateData);
	bool HasRasterizerStateData(const std::string& RasterizerStateName);
	bool MakeRasterizerState(FPRasterizerStateInfo& RasterizerStateInfo);

	//SamplerState Info
	FPSamplerStateInfo& GetSamplerStateInfoData(const std::string& SamplerStateName);
	void AddSamplerStateInfoData(const std::string& SamplerStateName, FPSamplerStateInfo& SamplerStateInfoData);
	bool HasSamplerStateInfoData(const std::string& SamplerStateName);

	//SamplerState Data
	FPSamplerStateData& GetSamplerStateData(const std::string& SamplerStateName);
	void AddSamplerStateData(const std::string& SamplerStateName, FPSamplerStateData& SamplerStateData);
	bool HasSamplerStateData(const std::string& SamplerStateName);
	bool MakeSamplerState(FPSamplerStateInfo& SamplerStateInfo);

	//Material Info
	FPMaterialData& GetMaterialData(const std::string& MaterialName);
	void AddMaterialData(const std::string& MaterialName, FPMaterialData& MaterialData);
	bool HasMaterialData(const std::string& MaterialName);

	//Material
	//bPostProcess = true : Vertex Shader를 Built-In "DefaultQuad2DVertexShader"로 고정 (Material JSON의 VertexShader는 무시)
	FPMaterialInterface* MakeMaterial(const std::string& MaterialName, bool bPostProcess = false);

	//OceanMaterial Info
	FPOceanMaterialData& GetOceanMaterialData(const std::string& OceanMaterialName);
	void AddOceanMaterialData(const std::string& OceanMaterialName, FPOceanMaterialData& OceanMaterialData);
	bool HasOceanMaterialData(const std::string& OceanMaterialName);

	//OceanMaterial : OceanMaterial JSON 원본으로 실행 중 Instance 를 만듦 (소유권은 호출한 쪽에 있으며 FPOceanComponent::SetOceanMaterial 로 넘김). 등록되지 않은 이름이면 nullptr
	FPOceanMaterial* MakeOceanMaterial(const std::string& OceanMaterialName);

	//Sound Info
	FPSoundInfo& GetSoundInfoData(const std::string& SoundName);
	void AddSoundInfoData(const std::string& SoundName, FPSoundInfo& SoundInfo);
	bool HasSoundInfoData(const std::string& SoundName);

	//Sound
	bool MakeSound(FPSoundInfo& SoundInfo);
	FPSoundData& GetSoundData(const std::string& SoundName);
	bool HasSoundData(const std::string& SoundName);
	void ReleaseSoundData(std::string SoundName);

	//Font Info
	FPFontInfo& GetFontInfoData(const std::string& FontName);
	void AddFontInfoData(const std::string& FontName, FPFontInfo& FontInfo);
	bool HasFontInfoData(const std::string& FontName);

	//Font : MakeFont 는 만들었으면(이미 있어도) true, 파일 없음 · 잘못된 .sfont 등으로 만들지 못하면 false
	bool MakeFont(FPFontInfo& FontInfo);
	FPFontData& GetFontData(const std::string& FontName);
	bool HasFontData(const std::string& FontName);
	void ReleaseFontData(const std::string& FontName);
	void ReleaseAllFontData();		//만든 SpriteFont 를 모두 소멸 (FontInfo 는 Device 복구를 위해 유지)

	//Renderer 가 문자열을 그릴 때 쓰는 조회 : FontName 이 없거나 아직 만들어지지 않았으면 DefaultFont, 그것도 없으면 nullptr (그 문자열은 그리지 않음)
	//반환한 포인터는 그 자리에서만 쓰고 저장하지 않음 (Device 소실 · Asset 해제 뒤에는 무효)
	DirectX::SpriteFont* GetFontOrDefault(const std::string& FontName) const;

	//문자열이 FontName 의 Font 로 FontScale 배율로 그려졌을 때의 화면 크기 (Pixel, 줄바꿈 포함). 가운데 · 오른쪽 맞춤 같은 배치에 씀. Font 가 없으면 {0, 0}
	FPVector2 MeasureText(const std::string& FontName, const std::basic_string<TCHAR>& Text, float FontScale = 1.0f) const;

	//GameSetting
	bool HasGameSettingData();
	void UpdateGameSettingData(FPGameSettingData& GameSettingData);
	FPGameSettingData* GetGameSettingData();

	//Level
	bool HasLevelData(const std::string& LevelName);
	void AddLevelData(const std::string& LevelName, FPActorData* ActorData);
	std::vector<FPActorData>& GetLevelData(const std::string& LevelName);

	//시작 Level 이름 (GameProject.json 의 StartLevel)
	void SetStartLevelName(const std::string& LevelName);
	const std::string& GetStartLevelName() const;

	//GameMode
	void AddGameModeData(const std::string& LevelName, const std::string& GameModeName);
	std::string GetGameModeData(const std::string& LevelName);


	//Shader
	//Vertext
	FPVertexShaderData& GetVertexShaderData(const std::string& VertexShaderName);
	void AddVertexShaderData(const std::string& VertexShaderName, FPVertexShaderData& VertexShaderData);
	bool HasVertexShaderData(const std::string& VertexShaderName);

	//Shader객체 생성
	bool HasVertexShader(const std::string& ShaderName);
	void AddVertexShader(const std::string& ShaderName, void* VertexShader, void* VSCode, void* VBLayout);
	//VertexShader , VSCode, VBLayout
	std::tuple<void*, void*, void*> GetVertexShader(const std::string& ShaderName);

	//pixel
	FPPixelShaderData& GetPixelShaderData(const std::string& PixelShaderName);
	void AddPixelShaderData(const std::string& PixelShaderName, FPPixelShaderData& PixelShaderData);
	bool HasPixelShaderData(const std::string& PixelShaderName);

	//Shader 객체 생성
	bool HasPixelShader(const std::string& ShaderName);
	void AddPixelShader(const std::string& ShaderName, void* PixelShader, void* PSCode);
	//PixelShader, PSCode
	std::pair<void*, void*> GetPixelShader(const std::string& ShaderName);

	//Geometry (Cascade Shadow Map Layered Rendering 전용)
	FPGeometryShaderInfo& GetGeometryShaderInfo(const std::string& GeometryShaderName);
	void AddGeometryShaderInfo(const std::string& GeometryShaderName, FPGeometryShaderInfo& GeometryShaderInfo);
	bool HasGeometryShaderInfo(const std::string& GeometryShaderName);

	//Shader 객체 생성
	bool HasGeometryShader(const std::string& ShaderName);
	void AddGeometryShader(const std::string& ShaderName, void* GeometryShader, void* GSCode);
	//GeometryShader, GSCode
	std::pair<void*, void*> GetGeometryShader(const std::string& ShaderName);
	void ReleaseGeometryShader(const std::string& ShaderName);
};