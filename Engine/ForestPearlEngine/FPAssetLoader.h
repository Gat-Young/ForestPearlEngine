#pragma once
#include <string>
#include <unordered_map>
#include "Renderers/FPRenderingCommon.h"
#include "../ForestPearlEngine/Define/FPMath.h"
#include "FPGameInstanceSubSystem.h"

class FPAssetLoader : public FPGameInstanceSubSystem
{
	private:

	public:
		FPAssetLoader() = default;
		~FPAssetLoader() = default;

		//GameSetting
		void LoadGameSetting(std::string GameSettingPath);

		//BuiltInAssetLoad
		void LoadBuiltInStaticMesh(std::string BuiltInStaticMeshPath);
		void LoadBuiltInMaterial(std::string BuiltInMaterialPath);
		void LoadBuiltInVertexShader(std::string BuiltInVertexShaderPath);
		void LoadBuiltInPixelShader(std::string BuiltInPixelShaderPath);
		void LoadBuiltInRenderTargetTexture2D(std::string BuiltInRenderTargetTexture2DPath);
		void LoadBuiltInDepthStencil(std::string BuiltInDepthStencilPath);


		//Level Load
		void LoadLevelData(std::string LevelName, std::string LevelPath, AssetOwner EngineAsset);

		//VertexShader
		void LoadVertexShader(std::string ShaderPath, AssetOwner EngineAsset);

		//PixelShader
		void LoadPixelShader(std::string ShaderPath, AssetOwner EngineAsset);

		//GeometryShader (Cascade Shadow Map Layered Rendering 전용)
		void LoadGeometryShader(std::string ShaderPath, AssetOwner EngineAsset);

		//StaticMesh Load
		void LoadStaticMesh(std::string StaticMeshPath, AssetOwner EngineAsset);

		//Texture Load
		void LoadTexture(std::string TexturePath, AssetOwner EngineAsset);

		//Texture 2D Array Load
		void LoadTexture2DArray(std::string Texture2DArrayPath, AssetOwner EngineAsset);

		//Material Load
		void LoadMaterial(std::string MaterialPath, AssetOwner EngineAsset);

		//RenderTargetTexture2D Load
		void LoadRenderTargetTexture2D(std::string RenderTargetTexture2DPath, AssetOwner EngineAsset);

		//DepthStencil Load
		void LoadDepthStencil(std::string DepthStencilPath, AssetOwner EngineAsset);

		//DepthStencil Array Load
		void LoadDepthStencilArray(std::string DepthStencilArrayPath, AssetOwner EngineAsset);

		//DepthStencil State Laod
		void LoadDepthStencilState(std::string DepthStencilStatePath, AssetOwner EngineAsset);

		//BlendState Load
		void LoadBlendState(std::string BlendStatePath, AssetOwner EngineAsset);
		void LoadRasterizerState(std::string RasterizerStatePath, AssetOwner EngineAsset);

		//SamplerState Load
		void LoadSamplerState(std::string SamplerStatePath, AssetOwner EngineAsset);

		//Sound Load
		void LoadSound(std::string SoundPath, AssetOwner EngineAsset);
};