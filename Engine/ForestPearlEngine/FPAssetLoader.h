#pragma once
#include <string>
#include <unordered_map>
#include <unordered_set>
#include "Renderers/FPRenderingCommon.h"
#include "../ForestPearlEngine/Define/FPMath.h"
#include "FPGameInstanceSubSystem.h"
#include "Libraries/nlohmann/json_fwd.hpp"

class FPAssetLoader : public FPGameInstanceSubSystem
{
	private:
		//누적 로딩 오류 (Hook 이 void 이므로 PreInitialize 가 HasLoadError 로 확인)
		bool bLoadError = false;

		//이미 등록 요청한 Asset (Owner + Type + 정규화한 상대 경로). 같은 요청은 한 번만 처리
		std::unordered_set<std::string> RequestedAssetKeys;

		//Manifest 오류 한 건을 Log 로 남기고 누적 오류 상태를 켬
		void ReportLoadError(const std::string& ManifestPath, const char* AssetType, const std::string& AssetPath, AssetOwner Owner, const char* Reason);

		//Level 목록 [ { "Name", "Path" } ] 을 LoadLevelData 로 등록 (LoadLevelManifest 와 LoadGameProject 가 공용으로 사용)
		bool LoadLevelList(const std::string& ManifestPath, const nlohmann::json& Levels, AssetOwner Owner);

		//Manifest 의 PreLoad / Load 그룹 하나를 처리 (Asset Type 처리 순서는 코드에서 정함 : JSON Key 순서와 무관)
		bool LoadManifestGroup(const std::string& ManifestPath, const char* GroupName, const nlohmann::json& Group, AssetOwner Owner);

	public:
		FPAssetLoader() = default;
		~FPAssetLoader() = default;

		//GameSetting
		void LoadGameSetting(std::string GameSettingPath);

		//GameProject (GameProject.json) : ProjectName · StartLevel · GameSetting 을 한 파일로 읽음 (게임 Asset Root 기준)
		//  FPPathManager::Initialize 로 Asset Root 가 정해진 뒤에 호출해야 함 (그 Project 이름만 코드에 하드코딩)
		//  GameSetting 은 FPAssetManager 에, StartLevel 은 FPAssetManager::SetStartLevelName 으로 저장
		//  Level 목록은 GameAssets.json 의 "Levels" (LoadAssetManifest) : StartLevel 이 등록되었는지는 Asset 을 모두 읽은 뒤 엔진이 확인
		//  하나라도 실패하면 false (누적 오류 상태도 켬)
		bool LoadGameProject(const std::string& ProjectPath);

		//Asset Manifest (EngineAssets.json / GameAssets.json) : Asset JSON 의 상대 경로 목록을 읽어 아래 Load 함수들로 등록
		//  "Levels" : [ { "Name", "Path" } ] 가 있으면 Level 도 함께 등록 (LoadLevelData)
		//  Owner = Engine 이면 Engine Asset Root, User 이면 Game Asset Root 기준. 개별 Asset JSON 의 내용만 읽고 GPU Resource 는 만들지 않음
		//  하나라도 실패하면 false (나머지 Asset 은 계속 등록하고 누적 오류 상태를 켬)
		bool LoadAssetManifest(const std::string& ManifestPath, AssetOwner Owner);

		//Level Manifest (GameLevels.json) : { "Levels": [ { "Name", "Path" } ] } → LoadLevelData(Name, Path, Owner)
		bool LoadLevelManifest(const std::string& ManifestPath, AssetOwner Owner);

		//Manifest 로딩 중 오류가 한 번이라도 났나
		bool HasLoadError() const { return bLoadError; }
		void ResetLoadError();

		//BuiltInAssetLoad
		bool LoadBuiltInStaticMesh(const std::string& BuiltInStaticMeshPath);
		bool LoadBuiltInMaterial(const std::string& BuiltInMaterialPath);
		bool LoadBuiltInVertexShader(const std::string& BuiltInVertexShaderPath);
		bool LoadBuiltInPixelShader(const std::string& BuiltInPixelShaderPath);
		bool LoadBuiltInRenderTargetTexture2D(const std::string& BuiltInRenderTargetTexture2DPath);
		bool LoadBuiltInDepthStencil(const std::string& BuiltInDepthStencilPath);


		//Level Load
		bool LoadLevelData(const std::string& LevelName, const std::string& LevelPath, AssetOwner EngineAsset);

		//VertexShader
		bool LoadVertexShader(const std::string& ShaderPath, AssetOwner EngineAsset);

		//PixelShader
		bool LoadPixelShader(const std::string& ShaderPath, AssetOwner EngineAsset);

		//GeometryShader (Cascade Shadow Map Layered Rendering 전용)
		bool LoadGeometryShader(const std::string& ShaderPath, AssetOwner EngineAsset);

		//StaticMesh Load
		bool LoadStaticMesh(const std::string& StaticMeshPath, AssetOwner EngineAsset);

		//Texture Load
		bool LoadTexture(const std::string& TexturePath, AssetOwner EngineAsset);

		//Texture 2D Array Load
		bool LoadTexture2DArray(const std::string& Texture2DArrayPath, AssetOwner EngineAsset);

		//Material Load
		bool LoadMaterial(const std::string& MaterialPath, AssetOwner EngineAsset);

		//RenderTargetTexture2D Load
		bool LoadRenderTargetTexture2D(const std::string& RenderTargetTexture2DPath, AssetOwner EngineAsset);

		//DepthStencil Load
		bool LoadDepthStencil(const std::string& DepthStencilPath, AssetOwner EngineAsset);

		//DepthStencil Array Load
		bool LoadDepthStencilArray(const std::string& DepthStencilArrayPath, AssetOwner EngineAsset);

		//DepthStencil State Laod
		bool LoadDepthStencilState(const std::string& DepthStencilStatePath, AssetOwner EngineAsset);

		//BlendState Load
		bool LoadBlendState(const std::string& BlendStatePath, AssetOwner EngineAsset);
		bool LoadRasterizerState(const std::string& RasterizerStatePath, AssetOwner EngineAsset);

		//SamplerState Load
		bool LoadSamplerState(const std::string& SamplerStatePath, AssetOwner EngineAsset);

		//Sound Load
		bool LoadSound(const std::string& SoundPath, AssetOwner EngineAsset);
};