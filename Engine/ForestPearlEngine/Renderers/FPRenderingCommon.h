#pragma once
#include "../Define/FPMath.h"
#include "FPConstantBufferCommon.h"
#include <string>
#include "tchar.h"
#include <vector>
#include <unordered_map>
#include <tuple>
#include <array>
#include <cstdint>
#include <functional>
#include <memory>

//DirectXTK 의 SpriteFont 전방 선언 (DirectXTK 는 DirectX::DX11 inline namespace 안에 있으므로 같은 모양으로 선언해야 같은 형식이 됨)
namespace DirectX { inline namespace DX11 { class SpriteFont; } }

//Project Setting
struct FPGameSettingData
{
	std::string GameName;

	// Graphics
	int MSAA = 1;
	int AnisotropicFiltering = 1;

	int Width = 960;
	int Height = 600;

	bool FullScreen = false;

	// Display
	bool VSync = true;
	int Hz = 60;

	// Input
	// 창 클라이언트 영역 위에서 마우스 커서를 보여줄지 여부 (JSON에 항목이 없으면 true)
	bool bShowCursor = true;

	// Device Lost 복구 (GameSetting 의 "DeviceRecovery" 항목, 없으면 기본값)
	int DeviceRecoveryMaxRetry = 5;					//연속 복구 시도 최대 횟수
	float DeviceRecoveryRetryInterval = 1.0f;		//재시도 간격 (초)
};

enum AssetOwner
{
	Engine,
	User
};

//Camera / SceneCapture components Projection mode
enum FPProjectionMode
{
	Perspective,
	Orthographic
};

//정점 구조체 분리 
//Position
struct POSITION_VERTEX
{
	float x, y, z;		//좌표 Position
};

//Color
struct COLOR_VERTEX
{
	float r = 0, g = 0, b = 0, a = 0;	//Vertex 색상
};

//Normal
struct NORMAL_VERTEX
{
	float nx, ny, nz;	//노말 Normal
};

//UV
struct UV_VERTEX
{
	float u, v;			//좌표 UV
};

//Index
struct INDEX_16BIT
{
	unsigned short A, B, C;
};

struct INDEX_32BIT
{
	unsigned long A, B, C;
};

//Tangnet , w는 TangentSign : 방향 값, Binormal을 외적과 TangentSign으로 구함
struct TANGENT_VERTEX
{
	float x, y, z, w;
};

//VERTEX
struct VERTEX
{
	POSITION_VERTEX PositionVertex;
	NORMAL_VERTEX NormalVertex;
	COLOR_VERTEX ColorVertex;
	UV_VERTEX UVVertex;
	TANGENT_VERTEX Tangent;
	INDEX_32BIT Index;
};

//메시 데이터 구조체
struct FPMeshData
{
	std::string Name;
	std::string NodeName;
	std::vector<POSITION_VERTEX> Position_Vertices;
	std::vector<NORMAL_VERTEX> Normal_Vertices;
	std::vector<COLOR_VERTEX> Color_Vertices;
	std::vector<UV_VERTEX> UV_Vertices;
	std::vector<TANGENT_VERTEX> Tangent_Vertices;
	std::vector<INDEX_32BIT> Index;
	std::vector<std::vector<uint32_t>> VertexAdjacency;

	FPAABB BoundingBox;
};

//소켓용 트랜스폼
struct SOCKET_TRANSFORM
{
	std::string SocketName;

	float Location_x, Location_y, Location_z;
	float Rotation_x, Rotation_y, Rotation_z;
	float Scale_x, Scale_y, Scale_Z;
};


//VertexBuffer Topology
enum class Topology
{
	TRIANGLELIST,
	TRIANGLESTRIP,
	LINELIST
};

Topology StringToTopology(std::string Topo);

//Static 메시 데이터 구조체
struct FPStaticMeshData
{
	std::string Name;
	std::string NodeName;
	std::string MeshPath;
	Topology MeshTopology;
	std::vector<SOCKET_TRANSFORM> Sockets;
	std::string MaterialName;
	int StencilRefValue = 0;
	bool bCustomDepthStencil = false;
	AssetOwner Owner;
};


enum class FPSamplerFilterType
{
	Point,
	BiLinear,
	TriLinear,
	Anisotropic,
	ComparisonBiLinear,

	FPSamplerFilterType_MAX_
};

FPSamplerFilterType StringToFPSamplerFilterType(const std::string& Name);

enum class FPTextureAddressMode
{
	CLAMP,
	WRAP,
	MIRROR,
	MIRROR_ONCE,
	BORDER,

	FPTextureAddressMode_MAX_
};

FPTextureAddressMode StringToFPTextureAddressMode(const std::string& Name);

enum class FPBlend
{
	ZERO,
	ONE,
	SRC_COLOR,
	INV_SRC_COLOR,
	SRC_ALPHA,
	INV_SRC_ALPHA,
	DEST_ALPHA,
	INV_DEST_ALPHA,
	DEST_COLOR,
	INV_DEST_COLOR,
	SRC_ALPHA_SAT,
	BLEND_FACTOR,
	INV_BLEND_FACTOR,
	SRC1_COLOR,
	INV_SRC1_COLOR,
	SRC1_ALPHA,
	INV_SRC1_ALPHA,

	FPBlend_MAX_
};

FPBlend StringToFPBlend(const std::string& Name);

enum class FPBlendOp
{
	ADD,
	SUBTRACT,
	REV_SUBTRACT,
	MIN,
	MAX,

	FPBlendOp_MAX_
};

FPBlendOp StringToFPBlendOp(const std::string& Name);

enum class FPColorWriteMask
{
	RED,
	GREEN,
	BLUE,
	ALPHA,

	FPColorWriteMask_MAX_
};

FPColorWriteMask StringToFPColorWriteMask(const std::string& Name);

//Textue 데이터 구조체
struct FPTextureData
{
	void* ShaderResourceView = nullptr;
	void* TextureDESC = nullptr;
};

struct FPTextureArrayData
{
	void* TextureArraySRV = nullptr;
};

//Texture Info
struct FPTextureInfo
{
	std::string Name;
	std::string Path;
	std::string Type;
	bool CubeMap = false;			//CubeMap Texture 생성 여부
	AssetOwner Owner;
};

//RenderTarget

enum class FPRenderTargetFormat
{
	R8,
	RG8,
	RGBA8,
	RGBA8_SRGB,
	R16F,
	RGBA16F,
	RG16F,
	R32F,
	RGBA32F,
	RGBA10A2,


	FPRenderTargetType_MAX_
};

FPRenderTargetFormat StringToFPRenderTargetFormat(const std::string& Name);

struct FPRenderTargetTexture2DInfo
{
	std::string Name;
	std::string Type;
	unsigned int SizeX;
	unsigned int SizeY;
	float ScaleX;
	float ScaleY;
	FPRenderTargetFormat RenderTragetFormat = FPRenderTargetFormat::RGBA8;
	FPVector4 ClearColor = {0.0f, 0.0f, 0.0f, 1.0f};
	unsigned int MSAA = 1;
	bool MipMap = false;
	AssetOwner Owner;
};

struct FPRenderTargetData
{
	void* Texture = nullptr;
	void* ResolveTexture = nullptr;
	void* RenderTargetView = nullptr;
	void* ShaderResourceView = nullptr;
};

//Mip Chain RenderTarget 생성 정보 (일반 RenderTarget과 생성 호출이 달라 별도 Info 구조체/저장 map 사용 - 추후 자원 소실 대응용)
struct FPMipChainRenderTargetTexture2DInfo
{
	std::string Name;
	unsigned int SizeX;
	unsigned int SizeY;
	FPRenderTargetFormat RenderTragetFormat = FPRenderTargetFormat::RGBA8;
	unsigned int MipCount = 1;
	AssetOwner Owner;
};

//Mip Chain RenderTarget (IBL PrefilteredMap처럼 밉 레벨별로 직접 렌더링해야 하는 경우에 사용)
struct FPMipChainRenderTargetData
{
	void* Texture = nullptr;
	std::vector<void*> MipRenderTargetViews;
	void* ShaderResourceView = nullptr;
};

//Font Info (JSON 에서 읽은 SpriteFont 설명 데이터)
//.sfont 는 만들 때 글자 크기가 정해진 Bitmap Font Asset : 같은 TTF 라도 크기가 다르면 서로 다른 Font Asset 으로 등록하고, 화면에서의 확대 · 축소는 FontScale 로 함
struct FPFontInfo
{
	std::string Name;				//Font 를 찾을 때 쓰는 Asset 이름
	std::string Path;				//.sfont 파일의 Assets/Font 기준 상대 경로 (UTF-8)

	float LineSpacing = 0.0f;		//줄 간격 (0 이면 .sfont 에 저장된 값을 그대로 씀)
	uint32_t DefaultCharacter = 0x005F;	//Font 에 없는 글자 대신 출력할 글자 ('_')

	AssetOwner Owner = AssetOwner::User;
};

//Font Data (실제로 만들어진 SpriteFont : 소유권은 FPAssetManager 에만 있음. 다른 곳에서 만들거나 지우지 않고 장기간 포인터를 저장하지도 않음)
struct FPFontData
{
	DirectX::SpriteFont* Font = nullptr;
};

//IBL 굽기 대기 요청 (FPSkyLightComponent::SetSphereMap에서 큐에 쌓고, Renderer::IBLBakeRenderPass에서 한 번에 소비)
struct FPPendingIBLBakeRequest
{
	std::string SourceSphereMap;
	std::string IrradianceMapName;
	std::string PrefilteredMapName;
};

//DepthStencill

enum class FPDepthStencilFormat
{
	D16,
	D24_S8_UINT,
	D32F,
	D32F_S8X24_UINT,

	FPDepthStencilFormat_MAX_
};

FPDepthStencilFormat StringToFPDepthStencilFormat(const std::string& Name);

struct FPDepthStencilInfo
{
	std::string Name;
	unsigned int SizeX;
	unsigned int SizeY;
	float ScaleX;
	float ScaleY;
	FPDepthStencilFormat DepthStencilFormat = FPDepthStencilFormat::D24_S8_UINT;
	float ClearDepth = 1.0;
	unsigned int ClearStencil = 0;
	unsigned int MSAA = 1;
	bool ShaderResource = false;


	AssetOwner Owner;
};

struct FPDepthStencilData
{
	void* Texture = nullptr;
	void* DepthStencilView = nullptr;
	void* ReadOnlyDepthStencilView = nullptr;		//Depth · Stencil 을 읽기 전용으로 바인딩하는 DSV (DecalRenderPass 의 Hardware Stencil Test 용. 같은 Resource 를 SRV 로 읽는 Pass 와 동시에 바인딩 가능)
	void* ShaderResourceView = nullptr;
	void* StencilShaderResourceView = nullptr;
};

//DepthStencil Array
struct FPDepthStencilArrayInfo
{
	std::string Name;
	unsigned int SizeX;
	unsigned int SizeY;
	float ScaleX;
	float ScaleY;
	FPDepthStencilFormat DepthStencilFormat = FPDepthStencilFormat::D24_S8_UINT;
	int ArraySize = 1;
	float ClearDepth = 1.0;
	unsigned int ClearStencil = 0;
	unsigned int MSAA = 1;
	bool ShaderResource = false;


	AssetOwner Owner;
};

struct FPDepthStencilArrayData
{
	void* Texture = nullptr;

	//Cascade별 개별 DSV (기존 PerCascade Rendering 및 디버깅용으로 유지)
	std::vector<void*> DepthStencilView;

	//전체 Array Slice를 한 번에 포함하는 DSV (Layered Rendering Binding용)
	void* ArrayDepthStencilView = nullptr;

	void* ShaderResourceView = nullptr;
	void* StencilShaderResourceView = nullptr;
};


//DepthStencilState
enum class FPDepthWriteMask
{
	ZERO,
	ALL,

	FPDepthWriteMask_MAX_
};

FPDepthWriteMask StringToFPDepthWriteMask(const std::string& Name);

enum class FPCompraisonFunc
{
	NERVER,
	LESS,
	EQUAL,
	LESS_EQUAL,
	GREATER,
	NOT_EQUAL,
	GREATER_EQUAL,
	ALWAYS,

	FPDepthFunc_MAX_
};

FPCompraisonFunc StringToFPCompraisonFunc(const std::string& Name);

enum  class FPStencilOP
{
	KEEP,
	ZERO,
	REPLACE,
	INCR_SAT,
	DECR_SAT,
	INVERT,
	INCR,
	DECR,

	FPStencilFailOp_MAX_
};

FPStencilOP StringToFPStencilOP(const std::string& Name);

struct FPDepthStencilStateInfo
{
	std::string Name;
	bool DepthEnable;
	FPDepthWriteMask DepthWriteMask;
	FPCompraisonFunc DepthFunc;

	bool StencilEnable;
	unsigned int StencilReadMask;
	unsigned int StencilWriteMask;

	FPStencilOP FrontFaceStencilFailOp;
	FPStencilOP FrontStencilDepthFailOp;
	FPStencilOP FrontStencilPassOp;
	FPCompraisonFunc FrontStencilFunc;

	FPStencilOP BackFaceStencilFailOp;
	FPStencilOP BackStencilDepthFailOp;
	FPStencilOP BackStencilPassOp;
	FPCompraisonFunc BackStencilFunc;

	AssetOwner Owner;
};

struct FPDepthStencilStateData
{
	void* DepthStencilData;
};


//RasterizerState
enum class FPFillMode
{
	SOLID,
	WIREFRAME,

	FPFillMode_MAX_
};

FPFillMode StringToFPFillMode(const std::string& Name);

enum class FPCullMode
{
	NONE,
	FRONT,
	BACK,

	FPCullMode_MAX_
};

FPCullMode StringToFPCullMode(const std::string& Name);

struct FPRasterizerStateInfo
{
	std::string Name;

	FPFillMode FillMode;
	FPCullMode CullMode;
	bool FrontCounterClockwise;

	int DepthBias;
	float DepthBiasClamp;
	float SlopeScaledDepthBias;

	bool DepthClipEnable;
	bool ScissorEnable;
	bool MultisampleEnable;
	bool AntialiasedLineEnable;

	AssetOwner Owner;
};

struct FPRasterizerStateData
{
	void* RasterizerStateData;
};

struct FPSamplerStateInfo
{
	std::string Name;

	FPSamplerFilterType Filter;
	FPTextureAddressMode AddressU;
	FPTextureAddressMode AddressV;
	FPTextureAddressMode AddressW;

	//ComparisonBiLinear(PCF) Filter에서만 사용
	FPCompraisonFunc ComparisonFunc;
	FPVector4 BorderColor;

	unsigned int MaxAnisotropy;
	float MinLOD;
	float MaxLOD;
	float MipLODBias;

	AssetOwner Owner;
};

struct FPSamplerStateData
{
	void* SamplerStateData = nullptr;
};


//BlendState
struct FPRenderTargetBlendDesc
{
	bool BlendEnable;
	FPBlend SrcBlend;
	FPBlend DestBlend;
	FPBlendOp BlendOp;

	FPBlend SrcBlendAlpha;
	FPBlend DestBlendAlpha;
	FPBlendOp BlendOpAlpha;

	std::vector<FPColorWriteMask> RenderTargetWriteMask;
};

struct FPBlendStateInfo
{
	std::string Name;

	bool AlphaToCoverageEnable;
	bool IndependentBlendEnable;

	//IndependentBlendEnable이 false면 RenderTargets[0]만 사용
	std::vector<FPRenderTargetBlendDesc> RenderTargets;

	AssetOwner Owner;
};

struct FPBlendStateData
{
	void* BlendStateData;
};


//Texture Array Info
struct FPTextureArrayInfo
{
	std::string Name;
	unsigned int Width;
	unsigned int Height;
	unsigned int ArraySize;

	std::vector<std::string> SourceTextures;
	AssetOwner Owner;
};

enum FPTextureType
{
	Texture2D,
	Texture2DArray,

	RenderTargetTexture2D,
	DepthStencilTexture2D,
	StencilTexture2D,

	CubeMap,

	//MSAA Texture2DMS resource (reflection-only, never set directly via JSON)
	Texture2DMS,

	FPTextureType_MAX_
};

FPTextureType StringToTextureType(const std::string& Name);

enum class FPShaderType
{
	VS,
	PS,

	None
};

FPShaderType StringToFPShaderType(const std::string& ShaderType);

enum class FPMaterialDetail
{
	Opaque,
	Masked,
	Translucent,

	FPMaterialDetail_MAX_
};

FPMaterialDetail StringToFPMaterialDetail(const std::string& Name);

//////Material Data 구조체////////

struct FPReflectionParameterInfo
{
	FPShaderType Type = FPShaderType::PS;
	std::string ConstantBufferName;
	std::string ParameterName;
	size_t BufferOffset = 0;
	unsigned int Components = 0;
	unsigned int ArrayCount = 1; // 배열 요소 개수
	size_t ArrayStride = 0;      // 다음 요소까지의 바이트 간격
};

struct FPReflectionResourceInfo
{
	std::string Name;
	std::string AssetName;
	FPTextureType TextureType = Texture2D;
	unsigned int Slot = 0;
	unsigned int BindCount = 1;

	//Effect Instance Batching에서 같은 Texture를 쓰는지 비교하는 용도 (RenderingData::EffectBatchingKey)
	bool operator==(const FPReflectionResourceInfo& Other) const
	{
		return Name == Other.Name && AssetName == Other.AssetName && TextureType == Other.TextureType && Slot == Other.Slot && BindCount == Other.BindCount;
	}
};

struct FPReflectionSamplerInfo
{
	std::string Name;
	std::string SamplerType = "Filter_Tri_Linear_Sampler_CLAMP";
	unsigned int Slot = 0;
	unsigned int BindCount = 1;

	//Effect Instance Batching에서 같은 Sampler를 쓰는지 비교하는 용도 (RenderingData::EffectBatchingKey)
	bool operator==(const FPReflectionSamplerInfo& Other) const
	{
		return Name == Other.Name && SamplerType == Other.SamplerType && Slot == Other.Slot && BindCount == Other.BindCount;
	}
};

struct FPShaderReflectionData
{
	std::vector<FPReflectionParameterInfo> Parameters;
	std::vector<FPReflectionResourceInfo> Resources;
	std::vector<FPReflectionSamplerInfo> Samplers;
};

//////////////////////////////////////////////////////////
//
// Mesh GPU Instancing : Instance 별 StructuredBuffer Layout
//

//StructuredBuffer 한 Element 안의 멤버 하나 (Engine Material 은 C++ 구조체에서, 사용자 정의 Buffer 는 Shader Asset JSON 에서 만듦)
struct FPStructuredBufferMember
{
	std::string Name;
	unsigned int Offset = 0;		//Element 시작부터의 Byte
	unsigned int Size = 0;			//Components * 4 * ArrayCount
	unsigned int Components = 0;	//float / int 개수 (float4x4 는 16)
	unsigned int ArrayCount = 1;
	unsigned int ArrayStride = 0;	//배열 원소 간격 (Byte)
	bool bInteger = false;			//int / uint 계열 (값은 float 으로 받아 정수로 변환해 저장)
};

//Shader 가 사용하는 StructuredBuffer 하나의 Layout
//Slot 과 Stage 는 Shader Reflection 이, Stride 와 Member 는 Engine 정의 또는 Shader Asset JSON 이 제공한다
struct FPStructuredBufferLayout
{
	std::string Name;
	FPShaderType ShaderType = FPShaderType::PS;
	unsigned int Slot = 0;
	unsigned int StructureByteStride = 0;
	bool bEngineResource = false;
	bool bHasMemberLayout = false;	//Member 정보가 등록되어 있는지 (없으면 Parameter 를 이름으로 설정할 수 없음)
	std::vector<std::string> Aliases;	//기존 Material JSON 이 쓰던 ConstantBuffer 이름 (ex : MaterialConstBuffer)
	std::vector<FPStructuredBufferMember> Members;
};

//Shader 하나의 Resource Binding 분석 결과 (Shader Asset 이 한 번만 만들어 보관하고, 같은 Shader 를 쓰는 Material 은 이를 공유)
struct FPShaderResourceLayout
{
	bool bReflected = false;
	std::vector<std::pair<std::string, unsigned int>> ConstantBuffers;	//Shader 가 실제로 읽는 ConstantBuffer (이름, Slot) - Engine 공용 ConstantBuffer 검증용
	std::vector<FPReflectionResourceInfo> Resources;	//Texture (Stage 별로 따로 보관)
	std::vector<FPReflectionSamplerInfo> Samplers;
	std::vector<std::shared_ptr<const FPStructuredBufferLayout>> StructuredBuffers;

	const FPStructuredBufferLayout* FindStructuredBuffer(const std::string& Name) const
	{
		for (const std::shared_ptr<const FPStructuredBufferLayout>& Buffer : StructuredBuffers) if (Buffer->Name == Name) return Buffer.get();
		return nullptr;
	}

	//Mesh Instancing Shader 인지 (MeshMVPBuffer 를 읽음)
	bool UsesMeshMVP() const { return FindStructuredBuffer("MeshMVPBuffer") != nullptr; }
};

//Material 이 보관하는 Instance 하나의 StructuredBuffer CPU 데이터 (Layout 은 Shader Asset 이 소유, Material 은 값만 보관)
struct FPInstanceBufferData
{
	std::shared_ptr<const FPStructuredBufferLayout> Layout;
	std::vector<uint8_t> Data;		//Layout->StructureByteStride Byte
};

//////////////////////////////////////////////////////////

//실수 파라이터 데이터 구조체
struct FPFloatParameterData
{
	FPShaderType Type = FPShaderType::PS;
	std::string ConstantBufferName; // 예: SurfaceCB
	std::string ParameterName;      // 예: TintColor 또는 Material.BaseColor
	std::vector<float> Values;
};

// 텍스처 SRV(t#)와 샘플러 상태(s#)는 서로 독립적으로 설정
struct FPTextureParameterData
{
	FPShaderType Type = FPShaderType::PS;
	std::string Parameter;							// HLSL 텍스처 변수 이름
	std::string Name;								// 로딩한 텍스처 에셋 이름
	FPTextureType TextureType = Texture2D;
	unsigned int ArrayIndex = 0;					// HLSL 리소스 배열 인덱스. Texture2DArray의 슬라이스가 아님
};

struct FPSamplerParameterData
{
	FPShaderType Type = FPShaderType::PS;
	std::string Parameter;							// HLSL 샘플러 변수 이름
	std::string SamplerType = "Filter_Tri_Linear_Sampler_Wrap";
	unsigned int ArrayIndex = 0;					// HLSL SamplerState 배열 원소 번호
};

//Material 데이터 구조체
struct FPMaterialData
{
	std::string Name;
	std::string VertexShader;
	std::string PixelShader;
	AssetOwner Owner;

	bool TwoSided;

	std::string BlendState;
	FPMaterialDetail Detail = FPMaterialDetail::Opaque;
	bool bIsSky = false;
	bool bUsePlanarForwardReflections = false;

	std::vector<FPFloatParameterData> Parameters;
	std::vector<FPTextureParameterData> NamedTextures;
	std::vector<FPSamplerParameterData> NamedSamplers;
};

//VertexShader 데이터 구조체
struct FPVertexShaderData
{
	std::string Name;
	std::string Path;
	std::string InputLayout;
	AssetOwner Owner;

	//Shader Asset JSON 의 "InstanceBuffers" : 사용자 정의 StructuredBuffer 의 Layout (Slot 은 Reflection 으로 확인)
	std::vector<FPStructuredBufferLayout> InstanceBufferDefs;

	//Shader 생성 시 한 번 분석한 Resource Layout (Material 이 공유)
	FPShaderResourceLayout ResourceLayout;
};

//PixelShader 데이터 구조체
struct FPPixelShaderData
{
	std::string Name;
	std::string Path;
	AssetOwner Owner;

	std::vector<FPStructuredBufferLayout> InstanceBufferDefs;
	FPShaderResourceLayout ResourceLayout;
};

//GeometryShader 데이터 구조체 (모든 Geometry Shader 공통. Cascade Count별 Variant는 Name으로 구분해 RenderPass에서 선택)
struct FPGeometryShaderInfo
{
	std::string Name;
	std::string Path;
	AssetOwner Owner;
};

//VertexBuffer 데이터 구조체
struct FPVertexBufferData
{
	void* VertexBuffer;
	unsigned long VB_Size;
	unsigned long VB_Cnt;
	unsigned int Stride;
	unsigned int Offset;
};

//IndexBuffer 데이터 구조체
struct FPIndexBufferData
{
	void* IndexBuffer;
	unsigned long Index_Size;
	unsigned long Index_Cnt;
	unsigned long FaceCnt;
	unsigned int Stride;
	unsigned int Offset;
};

//StructuredBuffer 생성에 사용되는 정보 : Struct 하나의 크기와 버퍼가 담을 수 있는 전체 용량(원소 개수)을 기록
struct StructuredBufferDataInfo
{
	uint32_t StructureByteStride = 0;	//Struct 하나의 크기 (Byte)
	uint32_t ElementCount = 0;			//버퍼 전체 용량 (Struct 개수)
};

//StructuredBuffer 데이터 구조체 : 실제 GPU Buffer와 그에 대응하는 SRV
struct FPStructuredBufferData
{
	void* Buffer = nullptr;
	void* ShaderResourceView = nullptr;
};

struct FPActorData
{
	std::string ClassName;
	std::string ActorName;
	float Location_x, Location_y, Location_z;
	float Rotation_x, Rotation_y, Rotation_z;
	float Scale_x, Scale_y, Scale_Z;
};

//Frustum Culling 설정 : Camera · SceneCapture(Planar Reflection 포함) 가 소유하고, Proxy 가 참조하며, CameraItem 등이 프레임마다 값으로 복사함
struct FPFrustumCullingSettings
{
	bool bEnabled = true;			//false 면 이 View 는 Frustum 검사를 하지 않고 RenderList 전체를 그림

	float PaddingRatio = 0.1f;		//좌우 · 상하로 넓힐 비율 (0.1 = 10%)
	float DepthPadding = 5.0f;		//Near · Far 방향으로 넓힐 거리 (월드 단위, 이 프로젝트는 미터)
};

struct RenderProxy
{
	bool* Active = nullptr;
	FPBoxSphereBounds* Bounds = nullptr;

	//false 면 이 Mesh 는 Frustum Culling 에서 제외 (정점 변위로 Bounds 가 실제 Geometry 를 못 담는 Mesh 용). nullptr = Culling 대상
	bool* bFrustumCulling = nullptr;
	bool bVisibleInCaptures = true;

	//FPActor*
	void* OwnActor = nullptr;

	std::string* MeshPath = nullptr;
	std::string* NodeName = nullptr;
	
	//핵심 데이터
	bool* TwoSided = nullptr;

	std::string* BlendState = nullptr;
	FPMaterialDetail* Detail = nullptr;
	bool* bIsSky = nullptr;
	bool* bUsePlanarForwardReflections = nullptr;
	int* StencilRefValue = nullptr;
	bool* bCustomDepthStencil = nullptr;
	bool* bCastShadow = nullptr;

	FPMatrix* Location = nullptr;
	FPMatrix* Rotation = nullptr;
	FPMatrix* Scale = nullptr;

	std::string* VertexShaderPath = nullptr;
	std::string* PixelShaderPath = nullptr;

	std::vector<FPReflectionResourceInfo>* Resources = nullptr;
	std::vector<FPReflectionSamplerInfo>* Samplers = nullptr;

	//상수 버퍼용 (Engine 이 아닌 Material 의 ConstantBuffer. Mesh GPU Instancing Material 은 비어 있음)
	FPConstantBufferRenderData* VertexConstBuffer = nullptr;
	FPConstantBufferRenderData* PixelConstBuffer = nullptr;

	//Mesh GPU Instancing : Material Instance 의 StructuredBuffer CPU 데이터 (Engine Material + 사용자 정의 Buffer)
	std::vector<FPInstanceBufferData>* InstanceBuffers = nullptr;
};

//WaveParameter: 하나의 Gerstner Wave를 구성하는 파라미터
struct WaveParameter
{
	float dx = 0.0f;
	float dz = 0.0f;
	float Amplitude = 0.0f;
	float Wavelength = 0.0f;
	float Steepness = 0.0f;
	float Phase = 0.0f;

	//HLSL cbuffer 배열은 원소가 16B 경계에 맞춰지므로(24B->32B), OceanWave.hlsli의 WaveParameter와 레이아웃을 맞추기 위한 Padding
	float Padding[2] = {};
};

static constexpr uint32_t MaxOceanWaves = 8;
static constexpr uint32_t MaxBumpTexSize = 4;

//Ocean Tile Pool 의 Tile 수 (플레이어 중심 3 x 3 고정, 항상 9개를 유지하며 동적으로 늘리거나 줄이지 않음)
static constexpr uint32_t MaxOceanTiles = 9;

//WaterBumpParameter: WaterBump 텍스처 샘플링에 쓰이는 UV 파라미터
struct WaterBumpParameter
{
	float RepeatCount = 0.0f;
	float ScrollSpeedU = 0.0f;
	float ScrollSpeedV = 0.0f;
	float Padding = 0.0f;				//MetersPerUV 제거 후에도 OceanWave.hlsli의 16Byte 배열 정리을 위한 Padding
};

//OceanConstructBuffer: Ocean 셰이더 상수 버퍼로 전달되는 파라미터
struct OceanConstructBuffer
{
	std::array<WaveParameter, MaxOceanWaves> Waves{};
	uint32_t WaveCount = 0;

	//HLSL cbuffer에서 WaterBumpParamP 배열이 16B 경계에서 시작하도록 맞추는 Padding (OceanWave.hlsli와 레이아웃 일치)
	float Padding1[3] = {};
	std::array<WaterBumpParameter, MaxBumpTexSize> WaterBumpParamP{};
	uint32_t Cells = 0;
	float OceanPlaneSize = 0.0f;
	float DeltaTime = 0.0f;
	float ElapsedTime = 0.0f;	//Gerstner Wave의 Seconds로 쓰이는 누적 경과 시간 (FPGameTimer::TotalTime())

	//수면 좌표계 기준 (OceanWave.hlsli 의 SurfaceReference 와 1:1 대응, FPOceanMaterial::WriteConstructBuffer 가 채움)
	//x : WaveOriginX, y : SurfaceLevel, z : WaveOriginZ, w : Padding (16Byte 정렬)
	//Vertex Shader 는 Tile 의 World XZ 에서 이 WaveOrigin 을 뺀 좌표로 Wave 를 샘플링함 (CPU 의 FPOceanMath 와 같은 좌표)
	float SurfaceReference[4] = {};
};

//FPOceanWaveVariationData: Wave 진폭이 시간에 따라 천천히 변하는 동작의 원본 설정 (OceanMaterial JSON 의 "WaveVariation")
struct FPOceanWaveVariationData
{
	bool Enabled = false;

	//진폭이 변하는 Wave 의 Index (WaveCount 미만, 중복 없음)
	std::vector<uint32_t> WaveIndices;

	//목표 진폭 = 기준 진폭 * [MinAmplitudeScale, MaxAmplitudeScale] 의 난수
	float MinAmplitudeScale = 1.0f;
	float MaxAmplitudeScale = 1.0f;

	//목표 진폭을 다시 뽑는 간격(초) 범위
	float MinChangeInterval = 1.0f;
	float MaxChangeInterval = 1.0f;

	//현재 진폭이 목표 진폭에 수렴하는 시간 상수(초) : Alpha = 1 - exp(-DeltaTime / TransitionTime)
	float TransitionTime = 1.0f;

	//WaveIndices 의 i 번째 Wave 가 처음으로 목표를 뽑기까지의 대기 시간 = InitialIntervalStep * i (Wave 들이 같은 순간에 변하지 않게 어긋나게 함)
	float InitialIntervalStep = 0.0f;

	uint32_t RandomSeed = 0;
};

//FPOceanMaterialData: OceanMaterial JSON 에서 읽은 원본 Asset 데이터 (실행 중에는 수정하지 않음, 실행 중 값은 FPOceanMaterial 이 가짐)
struct FPOceanMaterialData
{
	//일반 Material 과 같은 Shader / Parameter / Texture / Sampler 정보
	FPMaterialData MaterialData;

	std::array<WaveParameter, MaxOceanWaves> Waves{};
	uint32_t WaveCount = 0;

	std::array<WaterBumpParameter, MaxBumpTexSize> WaterBumpParameters{};
	uint32_t WaterBumpCount = 0;

	FPOceanWaveVariationData WaveVariation;
};

//OceanRenderProxy: Ocean Mesh/Material 정보 + Ocean 전용 파라미터를 렌더 패스에 전달
//Ocean Tile 하나 : 같은 Grid Mesh / Material 을 공유하는 렌더링 Instance (Actor · Component 가 아님)
//FPOceanComponent 가 std::array 로 고정 9개를 소유하며, 재배치 시 GridX / GridZ / WorldMatrix / WorldBounds 만 갱신함
struct FPOceanTile
{
	//Ocean 의 논리적인 Grid 좌표 (WaveOrigin 기준, 중심 Grid 가 (0, 0) 일 때의 Index 가 아니라 절대 Grid 좌표)
	int64_t GridX = 0;
	int64_t GridZ = 0;

	//Tile 의 실제 World 변환 : Grid 좌표에서 매번 절대 위치로 계산 (이동량을 누적하지 않으므로 반복 재배치로 오차가 쌓이지 않음)
	FPMatrix WorldMatrix;

	//Wave 변위(Y 범위)를 포함한 World Bounds : Frustum Culling 에 사용
	FPBoxSphereBounds WorldBounds;

	//플레이어 기준 거리 활성화 상태 (렌더링 후보 여부만 의미. 부력 · Material 갱신 등에는 영향 없음)
	bool bActive = false;
};

//Renderer 로 전달하는 Tile 렌더링 데이터 (GridX / GridZ 는 Pooling 용이므로 전달하지 않음)
struct FPOceanTileRenderData
{
	FPMatrix WorldMatrix;
	FPBoxSphereBounds WorldBounds;
	bool bActive = false;
};

struct OceanRenderProxy
{
	bool* Active = nullptr;

	//Ocean Grid Mesh 의 Local Bounds (모든 Tile 이 공용)
	FPBoxSphereBounds* Bounds = nullptr;

	//FPActor*
	void* OwnActor = nullptr;

	std::string* MeshPath = nullptr;
	std::string* NodeName = nullptr;

	bool* TwoSided = nullptr;

	std::string* BlendState = nullptr;
	FPMaterialDetail* Detail = nullptr;
	bool* bIsSky = nullptr;
	bool* bUsePlanarForwardReflections = nullptr;
	bool* bCastShadow = nullptr;

	//Ocean Tile Pool : FPOceanComponent 하나당 Proxy 하나만 등록하고 Tile 9개는 이 배열로 참조함 (Tile 마다 Proxy 를 만들지 않음)
	const std::array<FPOceanTile, MaxOceanTiles>* Tiles = nullptr;
	bool* bTilePoolInitialized = nullptr;		//false 면 Tile 이 아직 배치되지 않았으므로 렌더링하지 않음

	//RenderList 수집 직전에 엔진이 호출 (FPOceanRenderProxyList::UpdateTilePools) : Tick 순서와 무관하게 이번 Frame 의 최종 위치로 Tile 을 갱신함
	std::function<void()> PreRenderUpdate;

	std::string* VertexShaderPath = nullptr;
	std::string* PixelShaderPath = nullptr;

	std::vector<FPReflectionResourceInfo>* Resources = nullptr;
	std::vector<FPReflectionSamplerInfo>* Samplers = nullptr;

	//머티리얼 상수 버퍼용
	FPConstantBufferRenderData* VertexConstBuffer = nullptr;
	FPConstantBufferRenderData* PixelConstBuffer = nullptr;

	//Ocean 전용 Wave/WaterBump/Grid 파라미터
	OceanConstructBuffer* OceanBuffer = nullptr;

	//Ocean 이 Depth Test 를 통과한 Pixel 에 Stencil 로 기록할 Bit (0 이면 Stencil 을 기록하지 않음. Engine 은 Stencil Bit 를 예약하지 않고 Component 를 쓰는 Game 이 정함)
	uint8_t* StencilMask = nullptr;
};

class FPMaterialInterface;

//FPDecalRenderProxy: FPDecalComponent의 Rendering 관련 정보를 참조 (Component/Material의 소유권을 가지지 않음)
//LifeTime/ElapsedTime 등의 Gameplay 로직 정보는 포함하지 않음
struct FPDecalRenderProxy
{
	//FPActor*
	void* OwnActor = nullptr;

	bool* Active = nullptr;

	FPMatrix* Location = nullptr;
	FPMatrix* Rotation = nullptr;
	FPMatrix* Scale = nullptr;

	FPVector3* DecalSize = nullptr;
	FPVector4* DecalColor = nullptr;

	//Component가 계산한 FinalOpacity를 참조
	float* Opacity = nullptr;

	//Projection Angle Fade 범위 (Facing이 MinFacing 이하면 0, MaxFacing 이상이면 1, 그 사이는 smoothstep)
	float* MinFacing = nullptr;
	float* MaxFacing = nullptr;

	//Hardware Stencil Test 조건 (RenderState. GPU InstanceData 에는 넣지 않음)
	bool* bStencilTest = nullptr;
	uint8_t* StencilReadMask = nullptr;
	uint8_t* StencilRef = nullptr;

	//Component가 다른 Material로 변경하더라도 최신 값을 참조할 수 있도록 이중 포인터로 구성
	FPMaterialInterface** Material = nullptr;
};

struct GizmoRenderProxy
{
	int* Priority = nullptr;
	bool* Active = nullptr;

	std::string* MeshPath = nullptr;

	//핵심 데이터
	FPMatrix* Location = nullptr;
	FPMatrix* Rotation = nullptr;
	FPMatrix* Scale = nullptr;


	std::string* VertexShaderPath = nullptr;
	std::string* PixelShaderPath = nullptr;

	//상수 버퍼용
	FPConstantBufferRenderData* VertexConstBuffer = nullptr;
	FPConstantBufferRenderData* PixelConstBuffer = nullptr;
};

struct NormalRenderProxy
{
	bool* Active = nullptr;
	std::string* MeshPath = nullptr;
	float* NormalLength = nullptr;

	//핵심 데이터
	FPMatrix* Location = nullptr;
	FPMatrix* Rotation = nullptr;
	FPMatrix* Scale = nullptr;

	std::string* VertexShaderPath = nullptr;
	std::string* PixelShaderPath = nullptr;
};

class FPMaterialInterface;

//FPEffectRenderData : FPEffectSystem이 매 프레임 제출하는 Effect(빌보드) 렌더링 데이터
//  Axis.xyz = 늘인 빌보드의 축(월드, 정규화), Axis.w = 0 보통 빌보드 / 1 늘인 빌보드
//  Size.xy = 빌보드 가로/세로(또는 길이/폭), Size.z = 화면상 회전, Size.w = 예약
//  Color = RGB 및 Alpha. Material은 공유 참조이며, 해당 프레임의 모든 RenderPass가 끝날 때까지 유효해야 한다.
struct FPEffectRenderData
{
	FPVector3 Position;

	FPVector4 Axis;
	FPVector4 Size;
	FPVector4 Color;

	FPMaterialInterface* Material = nullptr;
};

struct CameraProxy
{
	//카메라의 위치
	FPMatrix* Location = nullptr;
	FPMatrix* Rotation = nullptr;
	FPMatrix* Scale = nullptr;

	FPMatrix* View = nullptr;
	FPMatrix* Projection = nullptr;

	bool* Active = nullptr;			//카메라 사용 여부

	//PostProcess Material (nullptr = 없음). PostProcess Material을 가진 Camera는 PostProcessList에 등록됨
	FPMaterialInterface** PostProcessMaterial = nullptr;

	//Projection 설정
	float* Fov = nullptr;
	float* Aspect = nullptr;
	float* Zn = nullptr;
	float* Zf = nullptr;
	FPProjectionMode* ProjectionMode = nullptr;
	float* OrthoWidth = nullptr;

	FPFrustumCullingSettings* FrustumCullingSettings = nullptr;
};

//Bloom Component (BloomComponent가 등록/해제를 관리)
struct BloomProxy
{
	const bool* Active = nullptr;						//소유 Camera의 활성 여부 (nullptr이면 항상 활성으로 취급)

	const bool* Enabled = nullptr;
	const float* Threshold = nullptr;
	const float* Intensity = nullptr;
	const float* BlurScale = nullptr;
	const unsigned int* BlurIterations = nullptr;
	const float* BlurWeights = nullptr;					//Gaussian Blur 가중치 5개
	const float* LumaCoefficients = nullptr;			//휘도 계수 3개 (R, G, B)
	const float* ExtractScale = nullptr;
};

//SceneCapture Component
struct SceneCaptureProxy
{
	//카메라의 위치
	FPMatrix* Location = nullptr;
	FPMatrix* Rotation = nullptr;
	FPMatrix* Scale = nullptr;

	FPMatrix* View = nullptr;
	FPMatrix* Projection = nullptr;

	bool* Active = nullptr;			//카메라 사용 여부

	std::string* RenderTarget = nullptr;								//사용하는 RenderTarget 이름
	std::string* DepthStencil = nullptr;

	bool* CaptureEveryFrame = nullptr;
	bool* CaptureThisFrame = nullptr;

	std::vector<std::string>* HiddenActors = nullptr;

	//Projection 설정
	float* Fov = nullptr;
	float* Aspect = nullptr;
	float* Zn = nullptr;
	float* Zf = nullptr;
	FPProjectionMode* ProjectionMode = nullptr;
	float* OrthoWidth = nullptr;

	FPFrustumCullingSettings* FrustumCullingSettings = nullptr;
};

//Planar Reflection Component
struct PlanarReflectionProxy
{
	//Capture Camera
	FPMatrix* Location = nullptr;
	FPMatrix* Rotation = nullptr;
	FPMatrix* Scale = nullptr;

	bool* Active = nullptr;

	std::string* RenderTarget = nullptr;
	std::string* DepthStencil = nullptr;

	bool* CaptureEveryFrame = nullptr;
	bool* CaptureThisFrame = nullptr;

	std::vector<std::string>* HiddenActors = nullptr;

	//Reflection Plane / Matrix
	FPVector4* Plane = nullptr;
	FPMatrix* ReflectionMatrix = nullptr;

	//Specular IBL과 Planar Reflection을 섞는 가중치 (PlanarReflection.hlsli, Pixel Shader b12)
	float* ReflectionWeight = nullptr;
	float* FresnelBias = nullptr;

	//Frustum Culling : 기본은 원본 Camera 의 설정을 상속하고, bOverrideSourceCullingSettings 가 true 면 이 Component 의 설정을 씀
	FPFrustumCullingSettings* FrustumCullingSettings = nullptr;
	bool* bOverrideSourceCullingSettings = nullptr;
};

struct UIContextProxy
{
	int* Priority;
	bool** active;
	int* x;
	int* y;
	FPVector4* color;
	std::basic_string<TCHAR>* msg;
	std::string* FontName;		//FPTextComponent 의 Font 이름 (FPAssetManager 에서 SpriteFont 를 찾는 키)
	float* FontScale;			//이미 만들어진 글자를 화면에서 확대 · 축소하는 배율
};

struct FPViewPort
{
	float TopLeftX = 0.0f;
	float TopLeftY = 0.0f;
	float Width;
	float Height;
	float MinDepth = 0.0f;
	float MaxDepth = 1.0f;
	//상수 버퍼용
	FPConstantBufferRenderData* VertexConstBuffer = nullptr;
	FPConstantBufferRenderData* PixelConstBuffer = nullptr;
};

enum FPLightType
{
	LightType_Direction,
	LightType_Point,
	LightType_Spot,
	LightType_Rect,

	LightType_None,
};

struct FPLightRenderProxy
{
	bool* Active = nullptr;

	FPVector3* Direction = nullptr;
	float* Range = nullptr;
	float* Strength = nullptr;
	FPVector4* Diffuse = nullptr;
	FPVector4* Ambient = nullptr;
	FPVector4* Specular = nullptr;
	FPVector4* Attenuation = nullptr;
	FPVector4* LightColor = nullptr;
	unsigned int* LightType = nullptr;

	FPMatrix* Location = nullptr;
	FPMatrix* Rotation = nullptr;
	FPMatrix* Scale = nullptr;
};

struct FPSkyLightRenderProxy
{
	bool* Active = nullptr;

	float* LightIntensity = nullptr;
	FPVector4* LightColor = nullptr;

	std::string* SphereMap = nullptr;

	//IBL용 : SphereMap으로부터 구워낸 IrradianceMap / PrefilteredMap 이름
	std::string* IrradianceMap = nullptr;
	std::string* PrefilteredMap = nullptr;
};

struct FPCascadeShadowRenderProxy
{
	bool* CastShadow = nullptr;

	FPVector3* Direction = nullptr;

	unsigned int* CascadeCount = nullptr;
	unsigned int* ShadowResolution = nullptr;

	float* DynamicShadowDistance = nullptr;
	float* CascadeSplitLambda = nullptr;
	float* CascadeTransitionFraction = nullptr;
	float* ShadowDistanceFadeoutFraction = nullptr;
	float* ShadowBias = nullptr;
	float* ShadowSlopeBias = nullptr;
	float* DistanceMargin = nullptr;

	std::string* CascadeShadowMapName = nullptr;
};

namespace RenderingData
{

	struct GizmoRenderItem
	{
		int Priority;

		std::string MeshPath;

		//주요 정보
		FPMatrix Location;
		FPMatrix Rotation;
		FPMatrix Scale;

		std::string VertexShaderPath;
		std::string PixelShaderPath;

		FPConstantBufferRenderData VertexConstBuffer;
		FPConstantBufferRenderData PixelConstBuffer;
	};

	struct alignas(16) NormalDebugItem
	{
		FPMatrix NormalMatrix;
		float NormalLength = 1.0f;
		float NormalSign = 1.0f;
		float Padding[2] = {};
	};

	struct NormalRenderItem
	{
		std::string MeshPath;
		float NormalLength;

		//핵심 데이터
		FPMatrix Location;
		FPMatrix Rotation;
		FPMatrix Scale;

		std::string VertexShaderPath;
		std::string PixelShaderPath;


		//상수 버퍼용
		FPConstantBufferRenderData VertexConstBuffer;
		FPConstantBufferRenderData PixelConstBuffer;
	};

	struct CameraItem
	{
		//카메라의 위치
		FPMatrix Location;
		FPMatrix Rotation;
		FPMatrix Scale;

		FPMatrix View;
		FPMatrix Projection;

		//Projection 설정
		float Fov;
		float Aspect;
		float Zn;
		float Zf;
		FPProjectionMode ProjectionMode;
		float OrthoWidth;

		//Frustum Culling : 이 View 의 설정과, 최종 View · Projection 으로 계산한 Culling Frustum (Renderer::UpdateCameraFrustum)
		FPFrustumCullingSettings FrustumCullingSettings;
		FPFrustum Frustum;
	};

	struct BloomItem
	{
		float Threshold;
		float Intensity;
		float BlurScale;
		unsigned int BlurIterations;
		float BlurWeights[5];
		float LumaCoefficients[3];
		float ExtractScale;
	};

	//BloomCommon.hlsli의 BloomConstBuffer와 레이아웃이 같아야 함 (16바이트 행 단위 4행 = 64바이트)
	struct alignas(16) BloomConstBuffer
	{
		float StepX;
		float StepY;
		float Threshold;
		float Intensity;
		float BlurWeights[5];			//Gaussian Blur 가중치 (BlurWeights[4] 뒤에 LumaCoefficients가 같은 행에 이어짐)
		float LumaCoefficients[3];
		float ExtractScale;
		float Padding[3];
	};

	//PostProcess 목록 항목 (PostProcess Material을 가진 Camera)
	struct PostProcessItem
	{
		FPMaterialInterface* Material = nullptr;		//Camera가 가진 PostProcess Material
	};

	struct UIContextItem
	{
		int Priority;
		bool active;
		int x;
		int y;
		FPVector4 color;
		std::basic_string<TCHAR> msg;
		std::string FontName;
		float FontScale = 1.0f;
	};

	//FPImage 하나를 Canvas RenderTarget에 그리기 위한 Draw 단위 데이터
	//Mesh의 RenderingData::MeshRenderItem과 동일하게, Material의 Reflection 결과를 프레임마다 값으로 복사해 사용한다
	struct WidgetDrawItem
	{
		bool Active = true;

		FPMatrix WorldMatrix;

		std::string VertexShaderPath;
		std::string PixelShaderPath;
		std::string BlendState;

		std::vector<FPReflectionResourceInfo> Resources;
		std::vector<FPReflectionSamplerInfo> Samplers;

		FPConstantBufferRenderData VertexConstBuffer;
		FPConstantBufferRenderData PixelConstBuffer;
	};

	//FPTextBlock 하나를 Canvas RenderTarget에 SpriteFont/SpriteBatch로 그리기 위한 Draw 데이터, Position은 Canvas 좌상단 기준 Pixel 좌표
	struct WidgetTextDrawItem
	{
		bool Active = true;

		FPVector2 Position;
		FPVector4 Color = { 1.0f, 1.0f, 1.0f, 1.0f };
		float Scale = 1.0f;

		std::string FontName;
		std::basic_string<TCHAR> Text;
	};

	struct alignas(16) FPSkyLightDataItem
	{
		FPVector4 LightColor;
		float LightIntensity;
	};

	struct FPSkyLightRenderItem
	{
		FPSkyLightDataItem SkyLightDataItem;

		std::string SphereMap;

		//IBL용 : SphereMap으로부터 구워낸 IrradianceMap / PrefilteredMap 이름
		std::string IrradianceMap;
		std::string PrefilteredMap;
	};

	struct FPCascadeShadowRenderItem
	{
		bool CastShadow;

		FPVector3 Direction;

		unsigned int CascadeCount;
		unsigned int ShadowResolution;

		float DynamicShadowDistance;
		float CascadeSplitLambda;
		float CascadeTransitionFraction;
		float ShadowDistanceFadeoutFraction;
		float ShadowBias;
		float ShadowSlopeBias;
		float DistanceMargin;

		std::string CascadeShadowMapName;
	};

	struct FPCascadeNearFar
	{
		float Near;
		float Far;
	};

	struct FPCascadeFrustum
	{
		std::vector<FPVector3> NDCVertex;
		FPVector3 Center;
		FPMatrix InvCascadeVP;
	};

	//한 Light가 가질 수 있는 최대 Cascade 개수 (CascadeShadow.hlsli의 MAX_CASCADE와 일치해야 함)
	constexpr unsigned int Cascade_MAX = 8;

	//CascadeShadow.hlsli의 CascadeShadowConstBuffer(register b13)와 1:1 대응되는 구조체
	struct alignas(16) CascadeShadowConstBuffer
	{
		FPMatrix mLightViewProj[Cascade_MAX];           //Shadow Map 투영 좌표 계산

		//HLSL에서 float 배열의 각 원소는 16B 단위로 패킹되므로 x만 사용
		FPVector4 CascadeNear[Cascade_MAX];             //Cascade 시작 깊이
		FPVector4 CascadeFar[Cascade_MAX];              //Cascade 종료 깊이 및 선택
		FPVector4 CascadeDepthRange[Cascade_MAX];       //Light Projection의 Far-Near, Bias 정규화

		unsigned int CascadeCount;                      //Cascade 개수
		float DynamicShadowDistance;                    //최대 그림자 적용 거리
		float CascadeTransitionFraction;                //Cascade Blending

		float ShadowDistanceFadeoutFraction;            //거리 기반 Shadow Fade Out
		float ShadowBias;                               //깊이 비교 보정
		float ShadowSlopeBias;                          //Slope-Scaled Bias 계수
		unsigned int CastShadow;                        //그림자 적용 여부
		float Padding;                                  //16B 배수 유지용 Padding

		FPVector4 LightDirectionView;                   //Slope-Scaled Bias 계산용 View Space 빛 방향 (xyz만 사용)
	};

	//DefaultShadowGeometryShader.gsh의 ShadowCascadeConstBuffer(register b0, GS)와 1:1 대응되는 구조체
	struct alignas(16) FPShadowCascadeConstBuffer
	{
		FPMatrix LightViewProj[Cascade_MAX];

		unsigned int CascadeCount;
		float Padding[3];
	};
	static_assert(sizeof(FPShadowCascadeConstBuffer) == 528, "FPShadowCascadeConstBuffer 크기가 HLSL ShadowCascadeConstBuffer(LightViewProj 512B + CascadeCount 4B + Padding 12B)와 일치해야 함");

	constexpr unsigned int Light_MAX = 64;

	struct alignas(16) LightDataItem
	{
		unsigned long LightType;
		float padding[3];
		FPVector4 LightPosition;
		FPVector4 Direction;
		float Range;
		float padding_2[2];
		float Strength;
		FPVector4 Diffuse;
		FPVector4 Ambient;
		FPVector4 Specular;
		FPVector4 Attenuation;
		FPVector4 LightColor;
	};

	struct alignas(16) LightItem
	{
		unsigned long LightCnt = 0;
		float Padding[3];
		LightDataItem Light[Light_MAX];
	};

	//상수 버퍼용 구조체 : 셰이더 내부 연산에 사용될 데이터들
	struct alignas(16) MVPConstBuffer
	{
		DirectX::XMMATRIX WorldMatrix;
		DirectX::XMMATRIX InverseWorldMatrix;
		DirectX::XMMATRIX TranseposeWorldMatrix;
		DirectX::XMMATRIX InverseTranseposeWorldMatrix;

		DirectX::XMMATRIX ViewMatrix;
		DirectX::XMMATRIX InverseViewMatrix;
		DirectX::XMMATRIX TranseposeViewMatrix;
		DirectX::XMMATRIX InverseTranseposeViewMatrix;

		DirectX::XMMATRIX ProjMatrix;
		DirectX::XMMATRIX InverseProjMatrix;
		DirectX::XMMATRIX TranseposeProjMatrix;
		DirectX::XMMATRIX InverseTranseposeProjMatrix;

		DirectX::XMMATRIX WVMatrix;
		DirectX::XMMATRIX InverseWVMatrix;
		DirectX::XMMATRIX TranseposeWVMatrix;
		DirectX::XMMATRIX InverseTranseposeWVMatrix;

		DirectX::XMMATRIX WVPMatrix;
		DirectX::XMMATRIX InverseWVPMatrix;
		DirectX::XMMATRIX TranseposeWVPMatrix;
		DirectX::XMMATRIX InverseTranseposeWVPMatrix;
	};

	//Planar Reflection Clip Plane / ReflectionViewProj / ReflectionWeight 상수 버퍼 (고정 슬롯 b13, VS/PS 공용)
	//ReflectionWeight는 Material이 아니라 FPPlanarReflectionComponent(반사 컴포넌트)가 값을 공급하며,
	//이 버퍼에 함께 담겨서 VS와 PS의 b13 슬롯 양쪽으로 보내진다
	struct alignas(16) ClipPlanarReflectionConstBuffer
	{
		FPVector4 GlobalClipPlane = FPVector4(0.0f, 0.0f, 0.0f, 0.0f);
		unsigned int ClipPlaneEnabled = 0;
		float Padding[3] = {};
		FPMatrix ReflectionViewProj;
		float ReflectionWeight = 0.0f;
		float FresnelBias = 0.0f;
		float ReflectionWeightPadding[2] = {};
	};

	//IBL PrefilteredMap 굽기용 : 밉 레벨마다 바뀌는 Roughness (IBLPrefilterConvolutionPixelShader.psh, b1)
	struct alignas(16) IBLPrefilterConstBuffer
	{
		float Roughness = 0.0f;
		float Padding[3] = {};
	};

	//RenderTarget 이름별로 캐싱된 ReflectionMatrix/Plane/ReflectionWeight (Renderer::PlanarReflectionCache 참고)
	struct PlanarReflectionCacheData
	{
		FPMatrix ReflectionMatrix;
		FPVector4 Plane;
		float ReflectionWeight = 1.0f;
		float FresnelBias = 0.0f;
	};

	struct LightRenderItem
	{
		FPVector3 Direction;
		float Range;
		float Strength;
		FPVector4 Diffuse;
		FPVector4 Ambient;
		FPVector4 Specular;
		FPVector4 Attenuation;
		FPVector4 LightColor;
		unsigned int LightType;

		FPMatrix Location;
		FPMatrix Rotation;
		FPMatrix Scale;

		//상수 버퍼용
		FPConstantBufferRenderData VertexConstBuffer;
		FPConstantBufferRenderData PixelConstBuffer;
	};

	struct FPTextureItem
	{
		int Slot;
		std::string TexturePath;
		std::string SamplerType;
		FPTextureType TextureType;
	};

	struct FPSamplerItem
	{
		int Slot;
		std::string SamplerType;
	};

	struct MeshRenderItem
	{
		FPBoxSphereBounds Bounds;			//Local Bounds (Mesh Component 기준)

		//World Bounds : RenderList 수집 때 한 번만 계산 (Local Bounds 를 World Matrix 로 변환). Frustum Culling 은 이 값으로 검사
		FPBoxSphereBounds WorldBounds;
		bool bVisibleInCaptures = true;
		bool bFrustumCullable = true;		//false : SkyBox 이거나 Component 가 Culling 에서 제외한 Mesh (항상 그림)

		std::string ActorName;
		std::string MeshPath;
		std::string NodeName;

		//주요 정보
		bool TwoSided;

		std::string BlendState;
		FPMaterialDetail Detail;
		bool bIsSky;
		bool bUsePlanarForwardReflections;
		int StencilRefValue;
		bool bCustomDepthStencil;
		bool bCastShadow;

		FPMatrix Location;
		FPMatrix Rotation;
		FPMatrix Scale;

		std::string VertexShaderPath;
		std::string PixelShaderPath;

		std::vector<FPReflectionResourceInfo> Resources;
		std::vector<FPReflectionSamplerInfo> Samplers;

		FPConstantBufferRenderData VertexConstBuffer;
		FPConstantBufferRenderData PixelConstBuffer;

		//Mesh GPU Instancing : 이 항목(Instance 하나)의 Engine Material / 사용자 정의 StructuredBuffer 데이터. Renderer 가 Batch 안의 항목들을 순서대로 모아 GPU Buffer 로 올림
		std::vector<FPInstanceBufferData> InstanceBuffers;
	};

	//Ocean Component
	struct OceanRenderItem
	{
		FPBoxSphereBounds Bounds;		//Grid Mesh 의 Local Bounds (공용)

		std::string ActorName;
		std::string MeshPath;
		std::string NodeName;

		//재질 관련
		bool TwoSided;

		std::string BlendState;
		FPMaterialDetail Detail;
		bool bIsSky;
		bool bUsePlanarForwardReflections;
		bool bCastShadow;

		//Ocean Tile 9개의 이번 Frame 렌더링 데이터 (값 복사). 공용 Mesh / Material 정보는 Tile 마다 복사하지 않음
		//View 별 Frustum Culling 은 Renderer 가 OceanRenderPass 에서 수행하며 이 값은 바꾸지 않음
		std::array<FPOceanTileRenderData, MaxOceanTiles> Tiles;

		std::string VertexShaderPath;
		std::string PixelShaderPath;

		std::vector<FPReflectionResourceInfo> Resources;
		std::vector<FPReflectionSamplerInfo> Samplers;

		FPConstantBufferRenderData VertexConstBuffer;
		FPConstantBufferRenderData PixelConstBuffer;

		//Ocean 전용 Wave/WaterBump/Grid 파라미터
		OceanConstructBuffer OceanBuffer;

		//Depth Test 를 통과한 Pixel 에 Stencil 로 기록할 Bit (0 이면 기록하지 않음)
		uint8_t StencilMask = 0;
	};

	//Decal Component : CreateDecalRenderList가 매 프레임 수집하는 Draw 단위 데이터
	//World Matrix의 역행렬은 여기에 저장하지 않고 ComputeMVPConstBuffer(DecalRenderPass)에서 계산함
	struct DecalRenderItem
	{
		FPMatrix WorldMatrix;

		FPBoxSphereBounds Bounds;

		std::string ActorName;

		FPVector4 DecalColor;

		float Opacity;

		//Projection Angle Fade 범위 (MinFacing >= MaxFacing이면 비활성화로 간주해 항상 Fade 없음)
		float MinFacing;
		float MaxFacing;

		//Hardware Stencil Test 조건 : DecalRenderPass 가 DepthStencilState · StencilRef 로 설정함 (Stencil Test 가 꺼져 있으면 ReadMask · Ref 는 Batch 비교에 영향 없음)
		bool bStencilTest = false;
		uint8_t StencilReadMask = 0xFF;
		uint8_t StencilRef = 0;

		std::string VertexShaderPath;
		std::string PixelShaderPath;

		std::vector<FPReflectionResourceInfo> Resources;
		std::vector<FPReflectionSamplerInfo> Samplers;

		FPConstantBufferRenderData VertexConstBuffer;
		FPConstantBufferRenderData PixelConstBuffer;

		//Mesh 와 같은 방식 : Material Instance 의 StructuredBuffer 데이터(Engine Material · 사용자 정의 Buffer)
		std::vector<FPInstanceBufferData> InstanceBuffers;

		//식별 및 조회 목적으로만 사용 (수명은 Renderer가 보장하지 않음, 호출 Frame 동안만 유효)
		FPMaterialInterface* Material = nullptr;
	};

	//Decal Instance 하나의 Property : StructuredBuffer DecalDataBuffer(t118, DefaultDecalPixelShader 의 DECAL_DATA)와 1:1 대응 (32 Byte)
	//Material 마다 값이 다르므로 ConstantBuffer 가 아니라 Instance 별 StructuredBuffer 로 전달함
	struct alignas(16) FPDecalInstanceData
	{
		FPVector4 DecalColor;

		float Opacity;

		//Projection Angle Fade 범위 (MinFacing >= MaxFacing이면 Shader에서 Fade를 적용하지 않음)
		float MinFacing;
		float MaxFacing;

		float Padding;
	};
	static_assert(sizeof(FPDecalInstanceData) == 32, "FPDecalInstanceData 는 HLSL DECAL_DATA 와 같은 32 Byte 여야 함");

	//Decal Pass 공용 Viewport 정보 : ConstantBuffer DecalViewConstBuffer(b11)와 1:1 대응. Pass 에서 한 번만 설정
	struct alignas(16) FPDecalViewConstBuffer
	{
		//x : ViewportTopLeftX, y : ViewportTopLeftY, z : ViewportWidth, w : ViewportHeight
		FPVector4 Viewport;
	};

	//SceneCapture Component
	struct SceneCaptureItem
	{
		//카메라의 위치
		FPMatrix Location;
		FPMatrix Rotation;
		FPMatrix Scale;

		FPMatrix View;
		FPMatrix Projection;

		std::string RenderTarget;								//사용하는 RenderTarget 이름
		std::string DepthStencil;

		std::vector<std::string> HiddenActors;

		//Projection 설정
		float Fov;
		float Aspect;
		float Zn;
		float Zf;
		FPProjectionMode ProjectionMode;
		float OrthoWidth;

		FPFrustumCullingSettings FrustumCullingSettings;
	};

	struct PlanarReflectionItem
	{
		FPMatrix Location;
		FPMatrix Rotation;
		FPMatrix Scale;

		std::string RenderTarget;
		std::string DepthStencil;

		std::vector<std::string> HiddenActors;

		FPVector4 Plane;
		FPMatrix ReflectionMatrix;
		float ReflectionWeight = 1.0f;
		float FresnelBias = 0.0f;

		FPFrustumCullingSettings FrustumCullingSettings;
		bool bOverrideSourceCullingSettings = false;
	};

	//View 하나의 Visible Mesh 목록 : RenderList 의 Index (원본 RenderList 는 그대로 두고, 이 View 에서 그릴 항목만 가리킴)
	//Frustum Culling 을 통과한 항목 + Culling 대상이 아닌 항목. 해당 프레임에서만 유효 (다음 프레임에 재사용 금지)
	struct FPVisibleMeshLists
	{
		std::vector<size_t> OpaqueIndices;
		std::vector<size_t> MaskedIndices;
		std::vector<size_t> TranslucentIndices;

		std::vector<size_t> PlanarOpaqueIndices;
		std::vector<size_t> PlanarMaskedIndices;
		std::vector<size_t> PlanarTranslucentIndices;
	};

	//Ocean Tile 통계 (프레임 단위, Main Camera View 와 SceneCapture View 를 구분해 집계)
	//Active 상태와 Frustum Culling 결과는 서로 다른 개념이므로 따로 센다
	struct FPOceanTileStats
	{
		unsigned int TileCount = 0;					//Pool 의 Tile 수 (항상 9)
		unsigned int ActiveTileCount = 0;			//플레이어 기준 Active Tile 수 (View 마다 같은 값이 누적되지 않도록 1회만 집계)
		unsigned int FrustumCulledTileCount = 0;	//Frustum Culling 으로 제외된 Tile 수 (View 합계)
		unsigned int VisibleTileCount = 0;			//실제로 제출한 Tile 수 (View 합계)
		unsigned int OceanDrawCallCount = 0;		//Ocean DrawIndexedInstanced 호출 수
		unsigned int OceanInstanceCount = 0;		//Ocean GPU Instance 수
		unsigned long long OceanTriangleCount = 0;	//Ocean 이 제출한 Triangle 수
	};

	//Frustum Culling 통계 (프레임 단위 합계, SkyBox · 특수 Mesh 같은 Culling 제외 대상은 따로 집계)
	struct FPFrustumCullingStats
	{
		unsigned int ViewCount = 0;				//Visible 목록을 만든 View 수 (Camera · SceneCapture · Planar Reflection)
		unsigned int TotalMeshCount = 0;		//검사 대상 RenderList 항목 수 (View 합계)
		unsigned int TestedMeshCount = 0;		//Frustum 검사를 실제로 한 항목 수
		unsigned int CulledMeshCount = 0;		//Frustum 밖이라 제외된 항목 수
		unsigned int VisibleMeshCount = 0;		//그리도록 남은 항목 수 (검사 통과 + 제외 대상)
		unsigned int ExcludedMeshCount = 0;		//Culling 대상이 아니라 검사 없이 남긴 항목 수 (Culling 비활성 View 포함)
		unsigned int MeshBatchCount = 0;		//Mesh Batch (DrawIndexedInstanced 호출) 수
		unsigned int MeshInstanceCount = 0;		//Batch 에 담긴 GPU Instance 수
	};

	struct GizmoRenderItemCompare
	{
		bool operator() (const RenderingData::GizmoRenderItem& Left, const RenderingData::GizmoRenderItem& Right) const
		{
			return Left.Priority < Right.Priority;
		};
	};

	//GPU Instancing Draw(DrawIndexedInstancedMeshRenderItem)에 넘기는 StructuredBuffer 하나의 바인딩 정보
	//ShaderResourceView를 Slot 위치에 VS·PS 양쪽으로 바인딩한다 (여러 개를 배열로 받아 한 번에 바인딩)
	struct StructuredBufferBindingInfo
	{
		void* ShaderResourceView = nullptr;
		unsigned int Slot = 0;
	};

	//FX Effect GPU Instancing용 Instance 데이터 : StructuredBuffer로 전달 (FXParticleVertexShader/FXParticlePixelShader의 FXInstanceItem과 레이아웃 일치)
	//Instance별 MVPConstBuffer(World/View/Proj)는 이 구조체가 아니라 별개의 StructuredBuffer(MVPConstBuffer 배열, VS·PS 공통 t0)로 따로 전달됨 - 같은 SV_InstanceID로 짝을 맞춰 읽음
	//Axis/Size/Color는 Material Parameter로 리플렉션하지 않고 이 구조체를 통해 직접 전달함 (VS·PS 공통 t10)
	struct alignas(16) FXInstanceItem
	{
		FPVector4 Axis;		//xyz = 늘인 축 (월드, 정규화), w = 0 보통 빌보드 / 1 늘인 빌보드
		FPVector4 Size;		//x = 가로(길이), y = 세로(폭), z = 화면 안 회전 (라디안), w = 미사용 Padding
		FPVector4 Color;	//RGBA
	};

	//Mesh Batching Key : 같은 Mesh(NodeName)이고, Material 포인터가 아니라 Material 내부의 실제 렌더링 요소들
	//(Shader / BlendState / Detail / TwoSided 등 상태값과 Texture/Sampler 목록)이 전부 같은 항목인지 검증 (unordered_map Key로 사용)
	//Material 포인터로만 비교하면, 서로 다른 Material 인스턴스가 내용이 완전히 같아도 Batching되지 못하는 문제가 있어 내용 비교로 검증함
	//(기존 EffectBatchingKey 를 일반 Mesh 에서도 쓰도록 일반화한 것. Effect System 도 이 Key 를 그대로 사용하며, 추가된 항목은 기본값)
	//일반 Mesh Pass(Renderer::DrawMeshRenderItemBatches)는 같은 항목들을 매 프레임 Key 객체로 복사하지 않고 MeshRenderItem 끼리 제자리에서 비교하며(IsSameMeshBatch),
	//그 비교 기준은 이 Key 의 항목 + StructuredBuffer 로 전달되지 않는 상수 버퍼(Vertex 전체, Pixel 중 Instance Material 제외)의 내용이다
	//Location / Rotation / Scale / MVP 와 StructuredBuffer 로 전달되는 Material Parameter(PBR · PixelLight) 는 Instance 별 데이터라 Key 에 넣지 않음
	struct MeshBatchingKey
	{
		std::string NodeName;
		std::string VertexShaderPath;
		std::string PixelShaderPath;
		std::string BlendState;
		FPMaterialDetail Detail = FPMaterialDetail::Opaque;
		bool TwoSided = false;
		bool bIsSky = false;
		bool bUsePlanarForwardReflections = false;

		//일반 Mesh : CustomDepthStencil 과 StencilRefValue 가 다르면 DepthStencilState 가 달라지므로 한 Batch 로 묶을 수 없음
		bool bCustomDepthStencil = false;
		int StencilRefValue = 0;

		std::vector<FPReflectionResourceInfo> Resources;	//Texture 목록이 달라지면 한 Draw Call로 묶일 수 없음
		std::vector<FPReflectionSamplerInfo> Samplers;

		bool operator==(const MeshBatchingKey& Other) const
		{
			return NodeName == Other.NodeName
				&& VertexShaderPath == Other.VertexShaderPath
				&& PixelShaderPath == Other.PixelShaderPath
				&& BlendState == Other.BlendState
				&& Detail == Other.Detail
				&& TwoSided == Other.TwoSided
				&& bIsSky == Other.bIsSky
				&& bUsePlanarForwardReflections == Other.bUsePlanarForwardReflections
				&& bCustomDepthStencil == Other.bCustomDepthStencil
				&& StencilRefValue == Other.StencilRefValue
				&& Resources == Other.Resources
				&& Samplers == Other.Samplers;
		}
	};

	//MeshBatchingKey를 unordered_map Key로 사용하기 위한 Hash
	//같은 Hash 라도 operator== 가 실제 Rendering 조건이 같은지 다시 확인하므로, Hash 가 같다는 이유만으로 한 Batch 가 되지는 않음
	struct MeshBatchingKeyHash
	{
		size_t operator()(const MeshBatchingKey& Key) const
		{
			size_t Hash = std::hash<std::string>()(Key.NodeName);
			Hash ^= (std::hash<std::string>()(Key.VertexShaderPath) << 1);
			Hash ^= (std::hash<std::string>()(Key.PixelShaderPath) << 2);
			Hash ^= (std::hash<std::string>()(Key.BlendState) << 3);
			Hash ^= (static_cast<size_t>(Key.StencilRefValue) << 5);
			Hash ^= (Key.bCustomDepthStencil ? 0x9E3779B9u : 0u);
			return Hash;
		}
	};

	//Shadow Map 용 간소화된 Batching Key : Shadow Pass 는 Material / Light 등 일반 Mesh Resource 를 쓰지 않고 Position Vertex Buffer 와 World Matrix 만 쓰므로 Mesh 와 Cull 설정만 비교
	struct ShadowBatchingKey
	{
		std::string NodeName;
		bool TwoSided = false;

		bool operator==(const ShadowBatchingKey& Other) const
		{
			return NodeName == Other.NodeName && TwoSided == Other.TwoSided;
		}
	};

	struct ShadowBatchingKeyHash
	{
		size_t operator()(const ShadowBatchingKey& Key) const
		{
			return std::hash<std::string>()(Key.NodeName) ^ (Key.TwoSided ? 0x9E3779B9u : 0u);
		}
	};

}

//Renderer에서 임시 문자열로 사용하던 기본(Built-In) 애셋 이름들을 모아둔 Namespace
namespace FPDefaultAssetName
{
	//RasterizerState
	const static std::string RasterizerState_CullBack = "RS_CULLBACK";
	const static std::string RasterizerState_Solid = "RS_SOLID";
	const static std::string RasterizerState_WireCullBack = "RS_WIRECULLBACK";
	const static std::string RasterizerState_WireFrame = "RS_WIREFRM";
	const static std::string RasterizerState_CullFront = "RS_CULLFRONT";
	const static std::string RasterizerState_FrontCounterClockwiseSuffix = "_FCCW";

	//Decal 전용 CullFront (DepthClipEnable = false) : 카메라가 Decal Box 가까이/내부로 들어가도 Near Plane에
	//Box Mesh가 Clipping되어 사라지지 않게 함
	const static std::string RasterizerState_DecalCullFront = "RS_DECAL_CULLFRONT";

	//DepthStencilState
	const static std::string DepthStencilState_DepthOff = "DS_DEPTH_OFF";
	const static std::string DepthStencilState_DepthOn = "DS_DEPTH_ON";
	const static std::string DepthStencilState_DepthWriteOff = "DS_DEPTH_WRITE_OFF";
	const static std::string DepthStencilState_DepthOnStencilOn = "DS_DEPTH_ON_STENCIL_ON";

	//BlendState
	const static std::string BlendState_Default = "BS_DEFAULT";
	const static std::string BlendState_PremultAlpha = "BS_PREMULT_ALPHA";
	const static std::string BlendState_DecalAlpha = "BS_DECAL_ALPHA";

	//Font
	const static std::string Font_Default = "DefaultFont";

	//SamplerState
	const static std::string SamplerState_TriLinearClamp = "Filter_Tri_Linear_Sampler_CLAMP";
	const static std::string SamplerState_TriLinearSphereMap = "Filter_Tri_Linear_Sampler_SphereMap";
	const static std::string SamplerState_ShadowComparison = "Filter_Shadow_Comparison_Sampler";

	//DepthStencil (리소스 이름)
	const static std::string DepthStencil_BackBuffer = "BackBufferDepthStencil";
	const static std::string DepthStencil_Custom = "CustomDepthStencil";

	//DepthStencilArray (리소스 이름)
	const static std::string DepthStencilArray_DefaultShadowMap = "DefaultShadowMap";

	//RenderTarget
	const static std::string RenderTarget_BRDFLUT = "BRDF_LUT";
	const static std::string RenderTarget_MeshRenderPass = "MeshRenderPass-RT-BuiltIn";
	const static std::string RenderTarget_BloomRenderPass = "BloomRenderPass-RT-BuiltIn";
	const static std::string RenderTarget_PostProcessRenderPass = "PostProcessRenderPass-RT-BuiltIn";

	//Decal이 Scene Depth를 안전하게(MSAA 영향 없이) 읽을 수 있도록 미리 1-Sample로 Resolve해 두는 전용 RenderTarget
	const static std::string RenderTarget_DecalSceneDepthResolve = "DecalSceneDepthResolve-RT-BuiltIn";

	//StructuredBuffer (리소스 이름)
	//FX Effect Instance Batching 전용 StructuredBuffer : Batch마다 내용을 다시 채워 같은 이름으로 재생성됨
	//Axis/Size/Color(FXInstanceItem) 배열 : VS·PS 공통 t10
	const static std::string StructuredBuffer_FXEffectInstance = "FXEffectInstanceBuffer-StructuredBuffer-BuiltIn";
	//Instance별 MVPConstBuffer(World/View/Proj) 배열 : VS·PS 공통 t0 (FXEffectInstance와 별개 버퍼, 같은 SV_InstanceID로 짝을 맞춰 읽음)
	const static std::string StructuredBuffer_FXEffectMVPCB = "FXEffectMVPCBBuffer-StructuredBuffer-BuiltIn";

	//일반 Mesh GPU Instancing StructuredBuffer : 용량(Capacity) 을 넉넉히 잡아 매 Batch 재사용하며 내용만 갱신함 (Element 크기가 다른 Buffer 는 이름을 따로 씀)
	const static std::string StructuredBuffer_MeshMVP = "MeshMVPBuffer-StructuredBuffer-BuiltIn";						//MVPConstBuffer 배열 (1280 Byte)
	const static std::string StructuredBuffer_PBRMaterial = "PBRMaterialBuffer-StructuredBuffer-BuiltIn";				//PBR MATERIAL 배열 (64 Byte)
	const static std::string StructuredBuffer_PixelLightMaterial = "PixelLightMaterialBuffer-StructuredBuffer-BuiltIn";	//PixelLight MATERIAL 배열 (96 Byte)
	const static std::string StructuredBuffer_DecalData = "DecalDataBuffer-StructuredBuffer-BuiltIn";				//FPDecalInstanceData 배열 (32 Byte)
	const static std::string StructuredBuffer_ShadowWorld = "ShadowWorldBuffer-StructuredBuffer-BuiltIn";				//Shadow Instance 별 World Matrix 배열 (64 Byte)

	//Mesh / VertexBuffer / IndexBuffer
	const static std::string Mesh_Quad2D = "Quad2D";
	const static std::string Mesh_DecalCube = "DecalCube";
	const static std::string StaticMesh_Plane = "Plane_StaticMesh";

	//Loading Screen (PreLoad 로 미리 만들어 두는 엔진 기본 Material)
	const static std::string Material_DefaultLoadingScreen = "DefaultLoadingScreenMaterial";
	const static std::string Material_DefaultLoadingBar = "DefaultLoadingBarMaterial";

	//VertexShader
	const static std::string VertexShader_DefaultQuad2D = "DefaultQuad2DVertexShader";
	const static std::string VertexShader_DefaultShadow = "DefaultShadowVertexShader";

	//GeometryShader (Cascade Shadow Map Layered Rendering 전용. CascadeCount별 Variant Asset Name Prefix, 실제 이름은 Prefix + CascadeCount)
	const static std::string GeometryShader_ShadowCascadePrefix = "DefaultShadowCascadeGS";

	//PixelShader
	const static std::string PixelShader_DefaultQuad2D = "DefaultQuad2DPixelShader";
	const static std::string PixelShader_BloomExtract = "BloomExtractPixelShader";
	const static std::string PixelShader_GaussianBlur = "GaussianBlurPixelShader";
	const static std::string PixelShader_BloomComposite = "BloomCompositePixelShader";
	const static std::string PixelShader_IBLBRDFIntegration = "IBLBRDFIntegrationPixelShader";
	const static std::string PixelShader_IBLIrradianceConvolution = "IBLIrradianceConvolutionPixelShader";
	const static std::string PixelShader_IBLPrefilterConvolution = "IBLPrefilterConvolutionPixelShader";
	const static std::string PixelShader_DecalSceneDepthResolve = "DecalSceneDepthResolvePixelShader";
}

//Renderer가 Device.SetCurrentRenderPass에 넘기는 디버그/프로파일링용 Pass 이름 (RenderDoc 등에서 구간을 구분하는 용도)
namespace FPRenderPassName
{
	const static std::string Quad2DRenderPass = "Quad2DRenderPass";
	const static std::string LoadingScreenRenderPass = "LoadingScreenRenderPass";
	const static std::string CascadeShadowMapMeshRenderPass = "CascadeShadowMapMeshRenderPass";
	const static std::string PlanarReflectionRenderPass = "PlanarReflectionRenderPass";
	const static std::string SceneCaptureRenderPass = "SceneCaptureRenderPass";
	const static std::string EffectRenderPass = "EffectRenderPass";
	const static std::string PreDepthStencilPass = "PreDepthStencilPass";
	const static std::string CustomDepthStencilPass = "CustomDepthStencilPass";
	const static std::string SkyBoxRenderPass = "SkyBoxRenderPass";
	const static std::string OpaqueRenderPass = "OpaqueRenderPass";
	const static std::string MaskedRenderPass = "MaskedRenderPass";
	const static std::string TranslucentRenderPass = "TranslucentRenderPass";
	const static std::string ResolveDecalSceneDepth = "ResolveDecalSceneDepth";
	const static std::string DecalRenderPass = "DecalRenderPass";
	const static std::string PlanarReflectionOpaqueRenderPass = "PlanarReflectionOpaqueRenderPass";
	const static std::string PlanarReflectionMaskedRenderPass = "PlanarReflectionMaskedRenderPass";
	const static std::string PlanarReflectionmTranslucentRenderPass = "PlanarReflectionmTranslucentRenderPass";
	const static std::string PlanarReflectionOpaqueSceneCaptureRenderPass = "PlanarReflectionOpaqueSceneCaptureRenderPass";
	const static std::string PlanarReflectionMaskedSceneCaptureRenderPass = "PlanarReflectionMaskedSceneCaptureRenderPass";
	const static std::string PlanarReflectionmTranslucentSceneCaptureRenderPass = "PlanarReflectionmTranslucentSceneCaptureRenderPass";
	const static std::string GizmoRenderPass = "GizmoRenderPass";
	const static std::string OceanRenderPass = "OceanRenderPass";
	const static std::string NormalRenderPass = "NormalRenderPass";
	const static std::string ScreenSpaceCanvasRenderPass = "ScreenSpaceCanvasRenderPass";
	const static std::string WorldSpaceWidgetRenderPass = "WorldSpaceWidgetRenderPass";
	const static std::string BakeBRDFLUT = "BakeBRDFLUT";
	const static std::string BakeIrradianceMap = "BakeIrradianceMap";
	const static std::string BakePrefilteredMap = "BakePrefilteredMap";
	const static std::string BloomExtractRenderPass = "BloomExtractRenderPass";
	const static std::string BloomHorizontalBlurRenderPass = "BloomHorizontalBlurRenderPass";
	const static std::string BloomVerticalBlurRenderPass = "BloomVerticalBlurRenderPass";
	const static std::string BloomCompositeRenderPass = "BloomCompositeRenderPass";
	const static std::string PostProcessRenderPass = "PostProcessRenderPass";
}
