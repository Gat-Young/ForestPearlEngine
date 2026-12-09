#include "ForestPearlEngine/GameProjectLoader.h"
#include "GameMode.h"
#include "GameController.h"
#include "ASkyLight.h"
#include "ASkySphere.h"
#include "ADirectionalLight.h"
#include "AOcean.h"
#include "AFreeCam.h"

void RegistProjectName()
{
	FPPathManager::Get().Initialize("DEMO_WATER");
	FPAssetLoader* AssetLoader = static_cast<FPAssetLoader*>(FPGameInstance::Get().GetAssetLoader());
	AssetLoader->LoadGameSetting("GameSetting.json");
}

void LoadLevel()
{
	FPAssetLoader* AssetLoader = static_cast<FPAssetLoader*>(FPGameInstance::Get().GetAssetLoader());
	AssetLoader->LoadLevelData("DemoWater", "DemoWater.json", AssetOwner::User);
}

void LoadClassRegist()
{
	FPGameProjectClassRegistry* ClassRegistry = static_cast<FPGameProjectClassRegistry*>(FPGameInstance::Get().GetClassRegister());
	ClassRegistry->Register<GameMode>("GameMode");
	ClassRegistry->Register<GameController>("GameController");
	ClassRegistry->Register<ASkyLight>("ASkyLight");
	ClassRegistry->Register<ASkySphere>("ASkySphere");
	ClassRegistry->Register<ADirectionalLight>("ADirectionalLight");
	ClassRegistry->Register<AOcean>("AOcean");
	ClassRegistry->Register<AFreeCam>("AFreeCam");
}

void LoadAssets()
{
	FPAssetLoader* AssetLoader = static_cast<FPAssetLoader*>(FPGameInstance::Get().GetAssetLoader());

	// Ocean Planar Reflection : Ocean이 반사면으로서 주변 장면을 캡처하는 RenderTarget / DepthStencil
	// (BumpWaterMaterial이 PlanarReflectionTex로 참조하므로 Material보다 먼저 로드)
	AssetLoader->LoadRenderTargetTexture2D("Ocean_RenderTarget.json", AssetOwner::User);
	AssetLoader->LoadDepthStencil("Ocean_DepthStencil.json", AssetOwner::User);

	// Bump Water : Ocean에 Bump 텍스처를 적용하기 위한 전용 Pixel Shader/Texture/Material
	// (Vertex Shader는 Engine의 DefaultOceanVertexShader를 그대로 재사용)
	AssetLoader->LoadPixelShader("BumpWaterPixelShader.json", AssetOwner::User);
	AssetLoader->LoadTexture("OceanBump.json", AssetOwner::User);
	AssetLoader->LoadMaterial("BumpWaterMaterial.json", AssetOwner::User);

	// BRDF LUT 디버그 시각화 : 수면 위 Plane에 BRDF_LUT 텍스처를 그대로 띄워 보이기 위한 전용 Pixel Shader/Material
	AssetLoader->LoadPixelShader("DebugBRDFLUTPixelShader.json", AssetOwner::User);
	AssetLoader->LoadMaterial("DebugBRDFLUTMaterial.json", AssetOwner::User);

	// SkyLight(환경광/IBL) · SkySphere(배경)에 쓸 커스텀 SphereMap(2:1 Equirectangular)
	AssetLoader->LoadTexture("DemoWaterSphereMap.json", AssetOwner::User);
}

std::string ReturnStartLevel()
{
	return "DemoWater";
}
