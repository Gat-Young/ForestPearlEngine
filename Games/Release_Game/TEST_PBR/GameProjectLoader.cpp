#include "ForestPearlEngine/GameProjectLoader.h"
#include "GameMode.h"
#include "GameController.h"
#include "ASkyLight.h"
#include "ASkySphere.h"
#include "ASphere.h"
#include "AFreeCam.h"
#include "ADirectionalLight.h"
#include "ALightColorSphere.h"
#include "Axis.h"

void RegistProjectName()
{
	FPPathManager::Get().Initialize("TEST_PBR");
	FPAssetLoader* AssetLoader = static_cast<FPAssetLoader*>(FPGameInstance::Get().GetAssetLoader());
	AssetLoader->LoadGameSetting("GameSetting.json");
}

void LoadLevel()
{
	FPAssetLoader* AssetLoader = static_cast<FPAssetLoader*>(FPGameInstance::Get().GetAssetLoader());
	AssetLoader->LoadLevelData("TestPBR", "TestPBR.json", AssetOwner::User);
}

void LoadClassRegist()
{
	FPGameProjectClassRegistry* ClassRegistry = static_cast<FPGameProjectClassRegistry*>(FPGameInstance::Get().GetClassRegister());
	ClassRegistry->Register<GameMode>("GameMode");
	ClassRegistry->Register<GameController>("GameController");
	ClassRegistry->Register<ASkyLight>("ASkyLight");
	ClassRegistry->Register<ASkySphere>("ASkySphere");
	ClassRegistry->Register<ASphere>("ASphere");
	ClassRegistry->Register<AFreeCam>("AFreeCam");
	ClassRegistry->Register<ADirectionalLight>("ADirectionalLight");
	ClassRegistry->Register<ALightColorSphere>("ALightColorSphere");
	ClassRegistry->Register<Axis>("Axis");
}

void LoadAssets()
{
	// 엔진이 기본으로 제공하는 StaticMesh(SkyBoxQuad) · Material(DefaultSkyBoxMaterial) ·
	// Texture(DefaultSphereMap)는 그대로 사용하고, PBRTestMaterial(편집용)만 프로젝트에서 직접 로드함
	FPAssetLoader* AssetLoader = static_cast<FPAssetLoader*>(FPGameInstance::Get().GetAssetLoader());
	AssetLoader->LoadMaterial("PBRTestMaterial.json", AssetOwner::User);

	// Sphere를 대체할 SubstanceSphere(텍스처 기반 PBR) 모델 로드
	// : BaseColor/Metallic/Roughness/AmbientOcclusion/Normal을 샘플링하는 전용 PixelShader + Texture 5종 + Material + StaticMesh
	AssetLoader->LoadPixelShader("TexturedPBRPixelShader.json", AssetOwner::User);

	AssetLoader->LoadTexture("SubstanceSphere/SubstanceSphere_BaseColor.json", AssetOwner::User);
	AssetLoader->LoadTexture("SubstanceSphere/SubstanceSphere_Metallic.json", AssetOwner::User);
	AssetLoader->LoadTexture("SubstanceSphere/SubstanceSphere_Roughness.json", AssetOwner::User);
	AssetLoader->LoadTexture("SubstanceSphere/SubstanceSphere_AO.json", AssetOwner::User);
	AssetLoader->LoadTexture("SubstanceSphere/SubstanceSphere_Normal.json", AssetOwner::User);

	AssetLoader->LoadMaterial("SubstanceSphereMaterial.json", AssetOwner::User);

	AssetLoader->LoadStaticMesh("SubstanceSphere_StaticMesh.json", AssetOwner::User);
}

std::string ReturnStartLevel()
{
	return "TestPBR";
}
