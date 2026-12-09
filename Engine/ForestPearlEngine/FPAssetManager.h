#pragma once
#include <string>
#include <unordered_map>
#include "../ForestPearlEngine/Define/FPMath.h"
#include "FPGameInstanceSubSystem.h"
#include "Renderers/FPRenderingCommon.h"
#include "SoundCommon.h"
#include "Libraries/Ufbx/ufbx.h"

class FPStaticMesh;
class FPMaterialInterface;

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
	std::unordered_map<std::string, FPStaticMeshData> LoadedStaticMeshData;
	std::unordered_map<std::string, FPVertexShaderData> LoadedVertexShaderData;
	std::unordered_map<std::string, FPPixelShaderData> LoadedPixelShaderData;
	std::unordered_map<std::string, FPMeshData> LoadedMeshData;
	std::unordered_map<std::string, FPMeshData> LoadedOceanMeshData;
	std::unordered_map<std::string, std::vector<FPActorData> > LevelData;
	std::unordered_map<std::string, std::string> GameModeData;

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

	//Texture
	std::unordered_map<std::string, FPTextureData> TextureData;
	std::unordered_map<std::string, FPTextureArrayData> TextureArrayData;

	//RenderTarget
	std::unordered_map<std::string, FPRenderTargetTexture2DInfo> LoadedRenderTargetTexture2DData;
	std::unordered_map<std::string, FPRenderTargetData> RenderTargetData;

	//Sound
	std::unordered_map<std::string, FPSoundInfo> SoundInfoData;
	std::unordered_map<std::string, FPSoundData> SoundData;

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

	bool CalculateTriangleTangent(const POSITION_VERTEX& P0, const POSITION_VERTEX& P1, const POSITION_VERTEX& P2,
									const UV_VERTEX& UV0, const UV_VERTEX& UV1, const UV_VERTEX& UV2,
										FPVector3& OutTangent, FPVector3& OutBinormal);

	bool SameTangentAttributes(const FPMeshData& Mesh, uint32_t A, uint32_t B);
	
	float CalculateCornerAngle(const FPMeshData& Mesh, size_t Base, size_t LocalCorner);

	bool GenerateTangents(FPMeshData& MeshData);

	std::string ConvertUfbxString(ufbx_string String);
	struct FPMeshData ConvertUfbxMesh(const ufbx_mesh* Mesh, const ufbx_node* Node);

public:
	FPAssetManager() = default;
	~FPAssetManager() = default;

	//모든 Asset Data를 객체 생성
	void AllAssetDataCreate();

	//Gizmo Vertex Buffer 생성
	void MakeGizmoVertexBuffer(std::vector<struct VERTEX>& Mesh, const std::string& GizemoMeshPath);

	//Buffer 생성
	void MakeMeshBuffer(FPMeshData& MeshData);
	void* MakePositionVertexBuffer(std::vector<struct POSITION_VERTEX>& Mesh);
	void* MakeColorVertexBuffer(std::vector<struct COLOR_VERTEX>& Mesh);
	void* MakeNormalVertexBuffer(std::vector<struct NORMAL_VERTEX>& Mesh);
	void* MakeUVVertexBuffer(std::vector<struct UV_VERTEX>& Mesh);
	void* MakeIndex16BitBuffer(std::vector<struct INDEX_16BIT>& Mesh);
	void* MakeIndex32BitBuffer(std::vector<struct INDEX_32BIT>& Mesh);
	void* MakeTangentVertexBuffer(std::vector<struct TANGENT_VERTEX>& Mesh);

	//Shader 생성
	void MakeVertexShader(FPVertexShaderData& VertexShaderData);
	void MakePixelShader(FPPixelShaderData& PixelShaderData);

	//FBX Load
	void LoadFbxData(FPStaticMeshData& StaticMeshData);

	//BuiltIn Mesh
	void AddBuiltInMeshData(std::string MeshName, FPMeshData& MeshData);
	FPMeshData& GetBuiltInMeshData(std::string MeshName);
	bool HasBuiltInMeshData(std::string MeshName);

	//BuiltIn Material
	FPMaterialData& GetBuiltInMaterialData(std::string MaterialName);
	void AddBuiltInMaterialData(std::string MaterialName, FPMaterialData& MaterialData);
	bool HasBuiltInMaterialData(std::string MaterialName);

	//BuiltIn Vertex Shader
	FPVertexShaderData& GetBuiltInVertexShaderData(std::string VertexShaderName);
	void AddBuiltInVertexShaderData(std::string VertexShaderName, FPVertexShaderData& VertexShaderData);
	bool HasBuiltInVertexShaderData(std::string VertexShaderName);

	//BuiltIn Pixel Shader
	FPPixelShaderData& GetBuiltInPixelShaderData(std::string PixelShaderName);
	void AddBuiltInPixelShaderData(std::string PixelShaderName, FPPixelShaderData& PixelShaderData);
	bool HasBuiltInPixelShaderData(std::string PixelShaderName);

	//BuiltIn Render Target Texture 2D Info
	FPRenderTargetTexture2DInfo& GetBuiltInRenderTargetTexture2DInfoData(std::string RenderTargetTexture2DName);
	void AddBuiltInRenderTargetTexture2DData(std::string RenderTargetTexture2DName, FPRenderTargetTexture2DInfo& RenderTargetTexture2DData);
	bool HasBuiltInRenderTargetTexture2DData(std::string RenderTargetTexture2DName);

	//BuiltIn DepthStencil Info
	FPDepthStencilInfo& GetBuiltInDepthStencilInfoData(std::string DepthStencilName);
	void AddBuiltInDepthStencilInfoData(std::string DepthStencilName, FPDepthStencilInfo& DepthStencilyData);
	bool HasBuiltInDepthStencilInfoData(std::string DepthStencilName);

	//BuiltIn Render Target / DepthStencil 전체 크기 갱신 (해상도 대응)
	void ResizeBuiltInRenderTargetAndDepthStencil();

	//Mesh
	void AddMeshData(std::string ModelNodeName, FPMeshData& MeshData);
	FPMeshData& GetMeshData(std::string FbxPath);
	bool HasMeshData(std::string ModelNodeName);

	//Ocean Mesh
	void AddOceanMeshData(std::string MeshName, FPMeshData& MeshData);
	FPMeshData& GetOceanMeshData(std::string MeshName);
	bool HasOceanMeshData(std::string MeshName);
	void RemoveOceanMeshData(std::string MeshName);
	std::string MakeOceanMeshBuffer(FPMeshData& MeshData);

	//각 필요한 정점 버퍼에 값 추가

	//Position
	void AddPositionVertexBuffer(std::string FbxPath, FPVertexBufferData& PositionVertexBuffer);
	void AddPositionVertexBuffer(std::string FbxPath, void* VertexBuffer, unsigned long VBSize, unsigned long VBCnt, unsigned long Stride, unsigned long Offset);
	bool HasPositionBuffer(std::string MeshPath);
	FPVertexBufferData GetPositionVertexBuffer(std::string MeshPath);

	//Color
	void AddColorVertexBuffer(std::string FbxPath, FPVertexBufferData& ColorVertexBuffer);
	void AddColorVertexBuffer(std::string FbxPath, void* VertexBuffer, unsigned long VBSize, unsigned long VBCnt, unsigned long Stride, unsigned long Offset);
	bool HasColorBuffer(std::string MeshPath);
	FPVertexBufferData GetColorVertexBuffer(std::string MeshPath);

	//Normal
	void AddNormalVertexBuffer(std::string FbxPath, FPVertexBufferData& NormalVertexBuffer);
	void AddNormalVertexBuffer(std::string FbxPath, void* VertexBuffer, unsigned long VBSize, unsigned long VBCnt, unsigned long Stride, unsigned long Offset);
	bool HasNormalBuffer(std::string MeshPath);
	FPVertexBufferData GetNormalVertexBuffer(std::string MeshPath);

	//UV
	void AddUVVertexBuffer(std::string FbxPath, FPVertexBufferData& UVVertexBuffer);
	void AddUVVertexBuffer(std::string FbxPath, void* VertexBuffer, unsigned long VBSize, unsigned long VBCnt, unsigned long Stride, unsigned long Offset);
	bool HasUVBuffer(std::string MeshPath);
	FPVertexBufferData GetUVVertexBuffer(std::string MeshPath);

	//Index
	void AddIndexBuffer(std::string FbxPath, FPIndexBufferData& PositionVertexBuffer);
	void AddIndexBuffer(std::string FbxPath, void* IndexBuffer, unsigned long IBSize, unsigned long IBCnt, unsigned long FaceCnt, unsigned long Stride, unsigned long Offset);
	bool HasIndexBuffer(std::string MeshPath);
	FPIndexBufferData GetIndexBuffer(std::string MeshPath);

	//Tangent
	void AddTangentVertexBuffer(std::string FbxPath, FPVertexBufferData& TangentVertexBuffer);
	void AddTangentVertexBuffer(std::string FbxPath, void* VertexBuffer, unsigned long VBSize, unsigned long VBCnt, unsigned long Stride, unsigned long Offset);
	bool HasTangentBuffer(std::string MeshPath);
	FPVertexBufferData GetTangentVertexBuffer(std::string MeshPath);

	//StaticMesh
	FPStaticMesh* GetStaticMeshData(std::string StaticMeshName);
	FPStaticMeshData& GetStaticMeshData_(std::string StaticMeshName);
	void AddStaticMeshData(std::string StaticMeshName, FPStaticMeshData* StaticMeshData);
	bool HasStaticMeshData(std::string StaticMeshName);

	//Texture
	FPTextureData& GetTextureData(std::string TextureName);
	void AddTextureData(std::string TextureName, FPTextureData& TextureData);
	bool HasTextureData(std::string TextureName);
	void MakeTexture(FPTextureInfo& TextureInfo);

	//Texture Array
	FPTextureArrayData& GetTextureArrayData(std::string TextureArrayName);
	void AddTextureArrayData(std::string TextureArrayName, FPTextureArrayData& TextureArrayData);
	bool HasTextureArrayData(std::string TextureArrayName);
	void MakeTextureArray(FPTextureArrayInfo& TextureInfo);

	//Texture Info
	FPTextureInfo& GetTextureInfoData(std::string TextureName);
	void AddTextureInfoData(std::string TextureName, FPTextureInfo& TextureData);
	bool HasTextureInfoData(std::string TextureName);

	//Texture Array Info
	FPTextureArrayInfo& GetTextureArrayInfoData(std::string TextureArrayName);
	void AddTextureArrayInfoData(std::string TextureArrayName, FPTextureArrayInfo& TextureArrayData);
	bool HasTextureArrayInfoData(std::string TextureArrayName);
	
	//Render Target Texture 2D Info
	FPRenderTargetTexture2DInfo& GetRenderTargetTexture2DInfoData(std::string RenderTargetTexture2DName);
	void AddRenderTargetTexture2DData(std::string RenderTargetTexture2DName, FPRenderTargetTexture2DInfo& RenderTargetTexture2DData);
	bool HasRenderTargetTexture2DData(std::string RenderTargetTexture2DName);

	//Render Target Data
	FPRenderTargetData& GetRenderTargetData(std::string RenderTargetName);
	void AddRenderTargetData(std::string RenderTargetName, FPRenderTargetData& RenderTargetData);
	bool HasRenderTargetData(std::string RenderTargetName);
	void MakeRenderTarget(FPRenderTargetTexture2DInfo& RenderTargetInfo);
	void MakeBuiltInRenderTarget(FPRenderTargetTexture2DInfo& RenderTargetInfo);

//Mip Chain Render Target Data (IBL PrefilteredMap)
	FPMipChainRenderTargetData& GetMipChainRenderTargetData(std::string RenderTargetName);
	void AddMipChainRenderTargetData(std::string RenderTargetName, FPMipChainRenderTargetData& RenderTargetData);
	bool HasMipChainRenderTargetData(std::string RenderTargetName);

	//Mip Chain Render Target Texture 2D Info (범용 AssetManager 운용 함수)
	FPMipChainRenderTargetTexture2DInfo& GetMipChainRenderTargetTexture2DInfoData(std::string RenderTargetTexture2DName);
	void AddMipChainRenderTargetTexture2DData(std::string RenderTargetTexture2DName, FPMipChainRenderTargetTexture2DInfo& RenderTargetTexture2DData);
	bool HasMipChainRenderTargetTexture2DData(std::string RenderTargetTexture2DName);

	void MakeMipChainRenderTarget(FPMipChainRenderTargetTexture2DInfo& RenderTargetInfo);

	//IBL 굽기 요청 (이미 구워져 있으면 큐에 쌓지 않고 재사용) / 소비 (가져가면서 큐를 비움)
	void RequestIBLBake(std::string SourceSphereMap, std::string IrradianceMapName, std::string PrefilteredMapName);
	std::vector<FPPendingIBLBakeRequest> ConsumePendingIBLBakeRequests();

	//BRDF_LUT 자원 소실 대응용 저장소 (복구시 Renderer BakeBRDFLUT를 다시 호출)
	bool HasLoadedBRDFLUT(std::string Name);
	std::string& GetLoadedBRDFLUT(std::string Name);
	void AddLoadedBRDFLUT(std::string Name);

	//IBL 자원 소실 대응용 저장소 (BakeQueue에 다시 넣을 때 사용)
	bool HasLoadedIrradianceMap(std::string Name);
	std::string& GetLoadedIrradianceMap(std::string Name);
	void AddLoadedIrradianceMap(std::string Name, std::string SourceSphereMap);

	bool HasLoadedPrefilteredMap(std::string Name);
	std::string& GetLoadedPrefilteredMap(std::string Name);
	void AddLoadedPrefilteredMap(std::string Name, std::string SourceSphereMap);

	//DepthStencil Info
	FPDepthStencilInfo& GetDepthStencilInfoData(std::string DepthStencilName);
	void AddDepthStencilInfoData(std::string DepthStencilName, FPDepthStencilInfo& DepthStencilyData);
	bool HasDepthStencilInfoData(std::string DepthStencilName);

	//DepthStencil Data
	FPDepthStencilData& GetDepthStencilData(std::string DepthStencilName);
	void AddDepthStencilData(std::string DepthStencilName, FPDepthStencilData& TextureData);
	bool HastDepthStencilData(std::string DepthStencilName);
	void MakeDepthStencil(FPDepthStencilInfo& DepthStecilInfo);
	void MakeBuiltInDepthStencil(FPDepthStencilInfo& DepthStecilInfo);
	std::unordered_map<std::string, FPDepthStencilData>& GetDepthStencilDataMap(); //살짝 아쉬움

	//DepthStencil Array Info
	FPDepthStencilArrayInfo& GetDepthStencilArrayInfoData(std::string DepthStencilArrayName);
	void AddDepthStencilArrayInfoData(std::string DepthStencilArrayName, FPDepthStencilArrayInfo& DepthStencilArrayInfo);
	bool HasDepthStencilArrayInfoData(std::string DepthStencilArrayName);

	//DepthStencil Array Data
	FPDepthStencilArrayData& GetDepthStencilArrayData(std::string DepthStencilArrayName);
	void AddDepthStencilArrayData(std::string DepthStencilArrayName, FPDepthStencilArrayData& DepthStencilArrayData);
	bool HasDepthStencilArrayData(std::string DepthStencilArrayName);
	void MakeDepthStencilArray(FPDepthStencilArrayInfo& DepthStencilArrayInfo);
	std::unordered_map<std::string, FPDepthStencilArrayData>& GetDepthStencilArrayDataMap();

	//Cascade Shadow Map 생성/갱신 (자동 할당된 Name을 반환)
	std::string CreateCascadeShadowMap(unsigned int CascadeCount, unsigned int ShadowResolution);
	void UpdateCascadeShadowMap(std::string CascadeShadowMapName, unsigned int CascadeCount, unsigned int ShadowResolution);


	//DepthStencilState Info
	FPDepthStencilStateInfo& GetDepthStencilStateInfoData(std::string DepthStencilStateName);
	void AddDepthStencilStateInfoData(std::string DepthStencilStateName, FPDepthStencilStateInfo& DepthStencilStateData);
	bool HasDepthStencilStateInfoData(std::string DepthStencilStateName);

	//DepthStencilState Data
	FPDepthStencilStateData& GetDepthStencilStateData(std::string DepthStencilStateName);
	void AddDepthStencilStateData(std::string DepthStencilStateName, FPDepthStencilStateData& DepthStencilStateData);
	bool HasDepthStencilStateData(std::string DepthStencilStateName);
	void MakeDepthStencilState(FPDepthStencilStateInfo& DepthStencilStateInfo);

	//BlendState Info
	FPBlendStateInfo& GetBlendStateInfoData(std::string BlendStateName);
	void AddBlendStateInfoData(std::string BlendStateName, FPBlendStateInfo& BlendStateInfoData);
	bool HasBlendStateInfoData(std::string BlendStateName);

	//BlendState Data
	FPBlendStateData& GetBlendStateData(std::string BlendStateName);
	void AddBlendStateData(std::string BlendStateName, FPBlendStateData& BlendStateData);
	bool HasBlendStateData(std::string BlendStateName);
	void MakeBlendState(FPBlendStateInfo& BlendStateInfo);

	//RasterizerState Info
	FPRasterizerStateInfo& GetRasterizerStateInfoData(std::string RasterizerStateName);
	void AddRasterizerStateInfoData(std::string RasterizerStateName, FPRasterizerStateInfo& RasterizerStateInfoData);
	bool HasRasterizerStateInfoData(std::string RasterizerStateName);

	//RasterizerState Data
	FPRasterizerStateData& GetRasterizerStateData(std::string RasterizerStateName);
	void AddRasterizerStateData(std::string RasterizerStateName, FPRasterizerStateData& RasterizerStateData);
	bool HasRasterizerStateData(std::string RasterizerStateName);
	void MakeRasterizerState(FPRasterizerStateInfo& RasterizerStateInfo);

	//SamplerState Info
	FPSamplerStateInfo& GetSamplerStateInfoData(std::string SamplerStateName);
	void AddSamplerStateInfoData(std::string SamplerStateName, FPSamplerStateInfo& SamplerStateInfoData);
	bool HasSamplerStateInfoData(std::string SamplerStateName);

	//SamplerState Data
	FPSamplerStateData& GetSamplerStateData(std::string SamplerStateName);
	void AddSamplerStateData(std::string SamplerStateName, FPSamplerStateData& SamplerStateData);
	bool HasSamplerStateData(std::string SamplerStateName);
	void MakeSamplerState(FPSamplerStateInfo& SamplerStateInfo);

	//Material Info
	FPMaterialData& GetMaterialData(std::string MaterialName);
	void AddMaterialData(std::string MaterialName, FPMaterialData& MaterialData);
	bool HasMaterialData(std::string MaterialName);

	//Material
	//bPostProcess = true : Vertex Shader를 Built-In "DefaultQuad2DVertexShader"로 고정 (Material JSON의 VertexShader는 무시)
	FPMaterialInterface* MakeMaterial(std::string MaterialName, bool bPostProcess = false);

	//Sound Info
	FPSoundInfo& GetSoundInfoData(std::string SoundName);
	void AddSoundInfoData(std::string SoundName, FPSoundInfo& SoundInfo);
	bool HasSoundInfoData(std::string SoundName);

	//Sound
	void MakeSound(FPSoundInfo& SoundInfo);
	FPSoundData& GetSoundData(std::string SoundName);
	bool HasSoundData(std::string SoundName);
	void ReleaseSoundData(std::string SoundName);

	//GameSetting
	bool HasGameSettingData();
	void UpdateGameSettingData(FPGameSettingData& GameSettingData);
	FPGameSettingData* GetGameSettingData();

	//Level
	bool HasLevelData(std::string LevelName);
	void AddLevelData(std::string LevelName, FPActorData* ActorData);
	std::vector<FPActorData>& GetLevelData(std::string LevelName);

	//GameMode
	void AddGameModeData(std::string LevelName, std::string GameModeName);
	std::string GetGameModeData(std::string LevelName);


	//Shader
	//Vertext
	FPVertexShaderData& GetVertexShaderData(std::string VertexShaderName);
	void AddVertexShaderData(std::string VertexShaderName, FPVertexShaderData& VertexShaderData);
	bool HasVertexShaderData(std::string VertexShaderName);

	//Shader객체 생성
	bool HasVertexShader(std::string ShaderName);
	void AddVertexShader(std::string ShaderName, void* VertexShader, void* VSCode, void* VBLayout);
	//VertexShader , VSCode, VBLayout
	std::tuple<void*, void*, void*> GetVertexShader(std::string ShaderName);

	//pixel
	FPPixelShaderData& GetPixelShaderData(std::string PixelShaderName);
	void AddPixelShaderData(std::string PixelShaderName, FPPixelShaderData& PixelShaderData);
	bool HasPixelShaderData(std::string PixelShaderName);

	//Shader 객체 생성
	bool HasPixelShader(std::string ShaderName);
	void AddPixelShader(std::string ShaderName, void* PixelShader, void* PSCode);
	//PixelShader, PSCode
	std::pair<void*, void*> GetPixelShader(std::string ShaderName);
};