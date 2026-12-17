#pragma once
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>
#include <chrono>
#include "Renderers/FPRenderingCommon.h"
#include "../ForestPearlEngine/Define/FPMath.h"
#include "FPGameInstanceSubSystem.h"
#include "Libraries/nlohmann/json_fwd.hpp"
#include "FPAssetLoadingCommon.h"

//Manifest 의 Asset 한 건 : Asset Type (FPAssetLoader.cpp 의 AssetKinds 표 인덱스) + 정규화한 Asset JSON 상대 경로
//JSON 객체나 string_view 가 아니라 문자열을 복사해 보관 (LoadAssetManifest 가 끝나 JSON 이 해제된 뒤에도 안전)
struct FPManifestEntry
{
	int KindIndex = 0;
	std::string Path;
};

struct FPManifestLevelEntry
{
	std::string Name;
	std::string Path;	//정규화한 Level 폴더 기준 상대 경로
};

//Manifest 하나를 한 번만 Parsing 해서 보관한 결과 : PreLoad / Load / Levels 를 독립적으로 등록할 수 있음
struct FPStoredManifest
{
	std::string ManifestPath;
	AssetOwner Owner = AssetOwner::User;

	std::vector<FPManifestEntry> PreLoad;
	std::vector<FPManifestEntry> Load;
	std::vector<FPManifestLevelEntry> Levels;

	size_t PreLoadIndex = 0;	//다음에 등록할 PreLoad 항목
	size_t LoadIndex = 0;		//다음에 등록할 Load 항목
	size_t LevelIndex = 0;		//다음에 등록할 Level 항목
};

class FPAssetLoader : public FPGameInstanceSubSystem
{
	private:
		//LoadAssetManifest 가 Parsing 해 둔 Manifest 목록 (호출 순서 = 등록 순서 : Engine 먼저, Game 다음)
		std::vector<FPStoredManifest> StoredManifests;

		//등록에 실패한 Asset (Owner + Type + 경로). 실패한 요청은 RequestedAssetKeys 에서 빼므로 다시 시도할 수 있고, 이 목록으로 실패 상태를 구분
		std::unordered_set<std::string> FailedAssetKeys;

		//지금 등록 중인 Asset 경로 (Loading Screen 표시용)
		std::string CurrentRegisteringAsset;

		//GameProject.json 의 "Loading" 항목 (없으면 기본값)
		FPAssetLoadingSettings LoadingSettings;

		//누적 로딩 오류 (Hook 이 void 이므로 PreInitialize 가 HasLoadError 로 확인)
		bool bLoadError = false;

		//이미 등록 요청한 Asset (Owner + Type + 정규화한 상대 경로). 같은 요청은 한 번만 처리
		std::unordered_set<std::string> RequestedAssetKeys;

		//Manifest 오류 한 건을 Log 로 남기고 누적 오류 상태를 켬
		void ReportLoadError(const std::string& ManifestPath, const char* AssetType, const std::string& AssetPath, AssetOwner Owner, const char* Reason);

		//Level 목록 [ { "Name", "Path" } ] 을 LoadLevelData 로 등록 (LoadLevelManifest 와 LoadGameProject 가 공용으로 사용)
		bool LoadLevelList(const std::string& ManifestPath, const nlohmann::json& Levels, AssetOwner Owner);

		//Manifest 의 PreLoad / Load 그룹 하나를 검사해 항목 목록으로 보관 (Asset Type 처리 순서는 코드에서 정함 : JSON Key 순서와 무관)
		bool ParseManifestGroup(const std::string& ManifestPath, const char* GroupName, const nlohmann::json& Group, AssetOwner Owner, std::vector<FPManifestEntry>& OutEntries);

		//보관한 Asset 한 건을 등록 (같은 Owner · Type · 경로 요청은 한 번만 처리)
		bool RegisterManifestEntry(const FPStoredManifest& Manifest, const char* GroupName, const FPManifestEntry& Entry);

		//보관한 Level 한 건을 등록
		bool RegisterLevelEntry(const FPStoredManifest& Manifest, const FPManifestLevelEntry& Entry);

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

		//GameProject.json 의 "Loading" 항목 : 비동기 Asset Loading · Loading Screen 설정 (선택 항목이라 없으면 기본값)
		const FPAssetLoadingSettings& GetLoadingSettings() const { return LoadingSettings; }

		//Asset Manifest (EngineAssets.json / GameAssets.json) : Manifest 를 한 번만 읽어 Parsing · 형식 검증하고 PreLoad / Load / Levels 항목을 보관
		//  이 함수는 Asset 을 등록하지 않음 : 등록은 아래 RegisterPreLoadAssets / RegisterLoadAssets 가 PreLoad -> Load 순서로, Engine -> Game 순서로 수행
		//  "Levels" : [ { "Name", "Path" } ] 도 함께 보관 (등록은 Load 와 함께)
		//  Owner = Engine 이면 Engine Asset Root, User 이면 Game Asset Root 기준
		//  형식 오류가 있으면 false (나머지 항목은 계속 검사하고 누적 오류 상태를 켬)
		bool LoadAssetManifest(const std::string& ManifestPath, AssetOwner Owner);

		//보관한 모든 Manifest 의 PreLoad 그룹을 등록 (Engine 먼저, Game 다음). 개별 Asset JSON 의 내용만 읽고 GPU Resource 는 만들지 않음. 하나라도 실패하면 false
		bool RegisterPreLoadAssets();

		//보관한 모든 Manifest 의 Load 그룹과 Levels 를 최대 MaxCount 개 · Deadline 까지 등록 (Loading Loop 에서 프레임마다 제한된 개수씩 호출)
		//  모두 등록했으면 true 를 반환. 실패한 항목은 누적 오류 상태를 켜고 계속 진행
		bool RegisterLoadAssets(unsigned int MaxCount, std::chrono::steady_clock::time_point Deadline, unsigned int* OutRegisteredCount = nullptr);

		//Load 그룹 + Levels 를 모두 한 번에 등록 (동기 Loading)
		bool RegisterAllLoadAssets();

		//Load 그룹 + Levels 항목의 전체 / 등록 완료 개수 (진행률 계산용)
		unsigned int GetTotalLoadEntryCount() const;
		unsigned int GetRegisteredLoadEntryCount() const;

		//지금 등록 중인 Asset 경로
		const std::string& GetCurrentRegisteringAsset() const { return CurrentRegisteringAsset; }

		//등록에 실패한 Asset 이 있나 (등록 요청 상태 RequestedAssetKeys 와 구분)
		bool HasFailedAsset() const { return !FailedAssetKeys.empty(); }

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

		//Font Load : Font JSON(Assets/Font/<FontPath>)을 읽어 FPFontInfo 설명 데이터만 등록 (SpriteFont 는 AssetManager 의 Font 생성 Job 이 만듦)
		bool LoadFont(const std::string& FontPath, AssetOwner Owner);
};