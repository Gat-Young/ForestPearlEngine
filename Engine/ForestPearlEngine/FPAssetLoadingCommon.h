#pragma once
#include <string>
#include <vector>
#include <cstddef>
#include <cstdint>
#include "Renderers/FPRenderingCommon.h"

////////////////////////////
//
// Asynchronous Asset Loading 공용 데이터
//
// FPAssetLoadingSystem / FPAssetManager / FPAssetLoader / ForestPearlEngine / Renderer 가 함께 쓰는 정의
//

//Asset Loading 상태 (Asset 하나, 또는 Loading Task 하나의 진행 단계)
enum class FPAssetLoadingState
{
	Unloaded,		//아직 Asset Loading 이 요청되지 않은 상태
	Queued,			//PendingTaskQueue 에 작업이 등록된 상태
	Loading,		//Worker Thread 에서 CPU 데이터를 생성 중인 상태
	CPUReady,		//CPU 데이터 생성은 끝났으나 GPU Resource 생성 · 최종 등록이 끝나지 않은 상태
	GPUCreating,	//Main Thread 에서 GPU Resource 를 생성 중인 상태
	Ready,			//필요한 데이터와 Resource 가 모두 생성되어 사용 가능한 상태
	Failed,			//Asset 등록 또는 생성에 실패한 상태
	Cancelled		//Loading 취소 요청으로 작업이 중단된 상태
};

//Loading 전체 단계 (Loading Screen 의 Stage 표시와 진행률 계산에 사용)
enum class FPAssetLoadingStage
{
	Idle,
	RegisteringAssets,	//Manifest 의 Asset JSON 등록 (Main Thread, 프레임당 제한된 개수)
	LoadingModels,		//FBX CPU 데이터 생성 대기 (Worker Thread)
	CreatingResources,	//GPU Resource 생성 (Main Thread, 프레임당 제한된 시간)
	Finalizing,			//Level 확인 · 엔진 공용 Resource 생성
	Completed,
	Failed,
	Cancelled
};

//GPU Resource 생성 작업 종류 (FPAssetManager::AllAssetDataCreate 의 기존 생성 순서와 동일 : 값이 작을수록 먼저 생성)
enum class FPAssetCreateKind : int
{
	BuiltInMesh = 0,
	BuiltInVertexShader,
	BuiltInPixelShader,
	BuiltInRenderTarget,
	BuiltInDepthStencil,
	Texture,
	TextureArray,
	RenderTarget,
	DepthStencil,
	DepthStencilArray,
	DepthStencilState,
	BlendState,
	RasterizerState,
	SamplerState,
	StaticMeshFbx,		//FBX 를 동기 방식으로 읽는 작업 (비동기 Loading 에서는 FBX Task 가 대신하므로 만들지 않음)
	MeshBuffer,
	OceanMeshBuffer,
	VertexShader,
	PixelShader,
	GeometryShader,
	Sound,
	Font,			//SpriteFont (Main Thread 에서 생성 : FontData 를 Worker Thread 가 건드리지 않음)

	FPAssetCreateKind_MAX_
};

//GPU Resource 생성 작업 하나 : 어떤 종류의 어떤 이름의 Asset 인가 (설명 데이터는 FPAssetManager 의 Loaded* 에서 이름으로 찾음)
struct FPAssetCreateJob
{
	FPAssetCreateKind Kind = FPAssetCreateKind::BuiltInMesh;
	std::string Name;
};

//FBX Loading Task : FBX 파일 단위 (StaticMesh JSON 단위가 아님)
struct FPFbxLoadTask
{
	unsigned int TaskID = 0;
	AssetOwner Owner = AssetOwner::User;

	std::string FilePath;							//실제 FBX 파일 경로 (정규화한 경로, 중복 확인 기준)
	std::string MeshPath;							//StaticMesh JSON 의 MeshPath (로그 표시용)
	std::string FbxFileStem;						//NodeName 접두어 ("<FbxFileStem>_<FBX 노드 이름>")
	std::vector<std::string> RequestedNodeNames;	//이 FBX 에서 꺼내야 하는 StaticMesh 의 NodeName (완료 후 존재 여부 확인)
};

//FBX Loading 결과 : Worker Thread 가 만든 CPU 데이터 (Main Thread 로 이동 전달)
//ufbx_scene / ufbx_node 의 주소는 담지 않음 : Mesh 데이터는 FPMeshData 가 직접 소유
struct FPFbxLoadResult
{
	FPFbxLoadTask Task;

	bool bSuccess = false;
	bool bCancelled = false;
	std::string Error;

	std::vector<FPMeshData> Meshes;		//NodeName 은 "<FbxFileStem>_<FBX 노드 이름>" 으로 채워짐

	size_t ByteSize = 0;				//Meshes 의 CPU 메모리 크기 (CompletedTaskQueue 메모리 제한용)
	double ElapsedMs = 0.0;				//Worker Thread 에서 걸린 시간 (Main Thread 가 Log 로 남김)
};

//Texture Loading Task : Texture 하나 단위 (파일 읽기 · WIC 디코딩을 Worker Thread 가 담당)
struct FPTextureLoadTask
{
	unsigned int TaskID = 0;
	std::string Name;			//Texture Asset 이름 (FPAssetManager 의 LoadedTextureData 키)
	AssetOwner Owner = AssetOwner::User;
	std::string FilePath;		//실제 이미지 파일 경로
	std::string Type;			//"DDS" / "WIC"
	bool bCubeMap = false;
};

//Texture Worker 의 결과
//  GpuReady : Worker 가 기존 DDS FromFile 방식(Immediate Context 를 쓰지 않는 형태)으로 GPU Texture(SRV) 까지 만들어 둠.
//             ID3D11Device 의 리소스 생성 함수는 멀티스레드에서 호출해도 안전하므로 Main Thread 는 SRV 를 넘겨받아 등록만 함
//  None     : Worker 가 만들지 않음 (Mip 자동 생성에 Immediate Context 가 필요한 DDS · WIC · 만들기 실패) -> Main Thread 가 기존처럼 파일에서 직접 만듦
struct FPTextureCpuData
{
	enum class EKind
	{
		None,
		GpuReady
	};

	EKind Kind = EKind::None;
	void* ShaderResourceView = nullptr;	//GpuReady 일 때 ID3D11ShaderResourceView* (소유권은 받는 쪽)
};

struct FPTextureLoadResult
{
	FPTextureLoadTask Task;

	bool bSuccess = false;			//CPU 데이터를 만들었나 (false 여도 Main Thread 가 기존 파일 경로로 다시 시도함)
	bool bCancelled = false;
	std::string Error;

	FPTextureCpuData Data;

	size_t ByteSize = 0;
	double ElapsedMs = 0.0;
};

//FPMeshData 의 CPU 메모리 크기 (정점 · 인덱스 · 인접 정보)
inline size_t CalcMeshDataByteSize(const FPMeshData& Mesh)
{
	size_t Size = sizeof(FPMeshData);
	Size += Mesh.Position_Vertices.capacity() * sizeof(POSITION_VERTEX);
	Size += Mesh.Normal_Vertices.capacity() * sizeof(NORMAL_VERTEX);
	Size += Mesh.Color_Vertices.capacity() * sizeof(COLOR_VERTEX);
	Size += Mesh.UV_Vertices.capacity() * sizeof(UV_VERTEX);
	Size += Mesh.Tangent_Vertices.capacity() * sizeof(TANGENT_VERTEX);
	Size += Mesh.Index.capacity() * sizeof(INDEX_32BIT);
	for (const std::vector<uint32_t>& Adjacent : Mesh.VertexAdjacency)
	{
		Size += sizeof(Adjacent) + Adjacent.capacity() * sizeof(uint32_t);
	}
	return Size;
}

//Asset Loading 설정 (GameProject.json 의 "Loading" 항목, 모두 선택 : 없으면 기본값)
struct FPAssetLoadingSettings
{
	//false 이면 기존 동기 방식 (모든 Asset 등록 -> AllAssetDataCreate). 성능 비교 · 문제 확인용
	bool bAsync = true;

	//FBX Worker Thread 개수. PROTO2 Release 측정 (Loading 전체 : 1개 7.0초 / 2개 5.6초 / 4개 4.7초) 에서 2개부터 증가폭이 줄어 기본값 2
	unsigned int WorkerThreadCount = 2;

	//false 이면 Texture 파일 읽기 · 디코딩도 Main Thread 에서 함 (FBX 는 그대로 Worker). 성능 비교 · 문제 확인용
	bool bTextureWorker = true;

	//Main Thread 가 한 번의 Tick 에서 Asset 등록 · GPU Resource 생성에 쓸 수 있는 최대 시간 (ms). Asset 작업 사이에서 검사
	float FrameBudgetMs = 8.0f;

	//한 Tick 에서 등록하는 Manifest 항목 최대 개수 (FrameBudgetMs 도 함께 적용)
	unsigned int MaxRegisterPerTick = 64;

	//CompletedTaskQueue 에 쌓아둘 수 있는 FBX 결과 개수 / CPU 데이터 크기 상한 (도달하면 Worker Thread 가 대기)
	unsigned int MaxCompletedCount = 8;
	size_t MaxCompletedBytes = static_cast<size_t>(256) * 1024 * 1024;

	//true 이면 FBX 에 없는 Mesh Node · 중복 Mesh NodeName · 읽기에 실패한 FBX 를 Loading 오류로 처리 (기본 false : 경고만 출력하고 계속)
	//기존 게임 데이터에는 NodeName 이 FBX 의 실제 노드와 맞지 않는 StaticMesh 가 있어도 기존 동기 방식은 그대로 실행되므로, 기본은 같은 동작을 유지함
	bool bStrictAssetCheck = false;

	//Loading Screen : PreLoad 에 등록된 Material 이름 (비어 있으면 엔진 기본 Loading Screen)
	std::string LoadingMaterial;

	//Loading Screen : 진행률 Bar 표시 여부와 색 (비어 있는 Material 도 Bar 는 엔진 기본 Material 로 그림)
	bool bShowProgressBar = true;
	float BarColor[4] = { 0.35f, 0.75f, 1.0f, 1.0f };
	float BarBackColor[4] = { 0.15f, 0.15f, 0.18f, 1.0f };
	float BackgroundColor[4] = { 0.04f, 0.04f, 0.06f, 1.0f };
};
