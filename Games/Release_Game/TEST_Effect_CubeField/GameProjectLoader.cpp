#include "ForestPearlEngine/GameProjectLoader.h"
#include "GameMode.h"
#include "GameController.h"
#include "ASkyLight.h"
#include "ASkySphere.h"
#include "ADirectionalLight.h"
#include "AFreeCam.h"
#include "ACube.h"
#include "ACubeFieldMesh.h"
#include "AReflectionFloor.h"
#include "CannonFireFX.h"
#include "CannonFireEffectSystem.h"

void RegistProjectName()
{
	FPPathManager::Get().Initialize("TEST_Effect_CubeField");
	FPAssetLoader* AssetLoader = static_cast<FPAssetLoader*>(FPGameInstance::Get().GetAssetLoader());
	AssetLoader->LoadGameSetting("GameSetting.json");
}

void LoadLevel()
{
	FPAssetLoader* AssetLoader = static_cast<FPAssetLoader*>(FPGameInstance::Get().GetAssetLoader());
	AssetLoader->LoadLevelData("CubeField", "CubeField.json", AssetOwner::User);
}

void LoadClassRegist()
{
	FPGameProjectClassRegistry* ClassRegistry = static_cast<FPGameProjectClassRegistry*>(FPGameInstance::Get().GetClassRegister());
	ClassRegistry->Register<GameMode>("GameMode");
	ClassRegistry->Register<GameController>("GameController");
	ClassRegistry->Register<ASkyLight>("ASkyLight");
	ClassRegistry->Register<ASkySphere>("ASkySphere");
	ClassRegistry->Register<ADirectionalLight>("ADirectionalLight");
	ClassRegistry->Register<AFreeCam>("AFreeCam");
	ClassRegistry->Register<ACube>("ACube");
	ClassRegistry->Register<ACubeFieldMesh>("ACubeFieldMesh");
	ClassRegistry->Register<AReflectionFloor>("AReflectionFloor");

	//PROTO2 발사 이펙트 (ported) : 레벨에 한 개 놓는 CannonFireFX(위임용) + Custom EffectSystem(연기 · 총구 섬광)
	ClassRegistry->Register<CannonFireFX>("CannonFireFX");
	ClassRegistry->RegisterEffectSystem<CannonFireEffectSystem>("CannonFireEffectSystem");
}

void LoadAssets()
{
	// SkyBoxQuad / Cube_StaticMesh / DefaultMaterial / DefaultSphereMap 모두 엔진 기본 제공 에셋이라
	// 이 프로젝트에서 별도로 로드할 에셋이 없음.
	// CubeField169_StaticMesh(169개 Cube를 합친 Mesh)와 그 빨간색 Material만 이 프로젝트 전용 에셋이라 직접 로드함
	FPAssetLoader* AssetLoader = static_cast<FPAssetLoader*>(FPGameInstance::Get().GetAssetLoader());
	AssetLoader->LoadMaterial("CubeField_Red_Material.json", AssetOwner::User);
	AssetLoader->LoadStaticMesh("CubeField169_StaticMesh.json", AssetOwner::User);

	//PlanarReflection 바닥 (F3 On/Off) : RenderTarget / DepthStencil / Material
	AssetLoader->LoadRenderTargetTexture2D("ReflectionFloor_RenderTarget.json", AssetOwner::User);
	AssetLoader->LoadDepthStencil("ReflectionFloor_DepthStencil.json", AssetOwner::User);
	AssetLoader->LoadMaterial("ReflectionFloor_Material.json", AssetOwner::User);

	//PROTO2 발사 이펙트 (연기 + 총구 섬광) : Vertex/Pixel Shader는 Engine 공용 FXParticleVertexShader/PixelShader 사용
	AssetLoader->LoadBlendState("KM/BS_FX_ALPHA.json", AssetOwner::User);
	AssetLoader->LoadBlendState("KM/BS_FX_ADD.json", AssetOwner::User);

	AssetLoader->LoadTexture("KM/FX/FX_Smoke_dds.json", AssetOwner::User);
	AssetLoader->LoadTexture("KM/FX/FX_MuzzleFront_jpg.json", AssetOwner::User);
	AssetLoader->LoadTexture("KM/FX/FX_MuzzleSide_jpg.json", AssetOwner::User);

	AssetLoader->LoadMaterial("KM/FX/FX_Smoke_Material.json", AssetOwner::User);
	AssetLoader->LoadMaterial("KM/FX/FX_MuzzleFront_Material.json", AssetOwner::User);
	AssetLoader->LoadMaterial("KM/FX/FX_MuzzleSide_Material.json", AssetOwner::User);
}

std::string ReturnStartLevel()
{
	return "CubeField";
}
