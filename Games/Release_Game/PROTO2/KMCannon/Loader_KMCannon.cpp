#include "Loader_KMCannon.h"
#include "ForestPearlEngine/GameProjectLoader.h"
#include "Cannon.h"
#include "CannonFireFX.h"
#include "CannonFireEffectSystem.h"
#include "CannonBall.h"
#include "ShipWakeFX.h"
#include "ShipWakeEffectSystem.h"
#include "HitIndicator.h"
#include "ForestPearlEngine/Utility/FPPathManager.h"
#include <filesystem>
#include <iostream>
#include "EnemyShip.h"
#include "KMGameMode.h"
#include "KMSound.h"
#include <string>

void Loader_KMCannon::RegisterClasses()
{
	FPGameProjectClassRegistry* ClassRegistry = static_cast<FPGameProjectClassRegistry*>(FPGameInstance::Get().GetClassRegister());

	ClassRegistry->Register<Cannon>("Cannon");
	ClassRegistry->Register<CannonSocket>("CannonSocket");
	ClassRegistry->Register<CannonFireFX>("CannonFireFX");
	ClassRegistry->Register<CannonBall>("CannonBall");
	ClassRegistry->Register<ShipWakeFX>("ShipWakeFX");	//배 물거품 : 뱃머리 V자 판 + 고물 거품 조각
	ClassRegistry->Register<Ship>("Ship");
	ClassRegistry->Register<EnemyShip>("EnemyShip");	//적 배 몸통 : 모델은 이름 "EnemyShip01_..." 으로 와서 붙음

	ClassRegistry->Register<KMSound>("KMSound");		//소리 : 배경음 (페이즈별)
	ClassRegistry->Register<KMGameMode>("KMGameMode");	//레벨 JSON "gamemode"

	//Custom EffectSystem : 연기 · 총구 섬광 (FPEffectSystemManager::GetOrCreate<CannonFireEffectSystem>()으로 사용)
	ClassRegistry->RegisterEffectSystem<CannonFireEffectSystem>("CannonFireEffectSystem");
	ClassRegistry->RegisterEffectSystem<ShipWakeEffectSystem>("ShipWakeEffectSystem");	//배 물거품 (ShipWakeFX 가 씀)
	ClassRegistry->RegisterEffectSystem<HitIndicator>("HitIndicator");	//적 포탄 착탄 예고 (ShipModel 이 씀)
}

//★ 모듈 에셋은 종류별 폴더 안의 KM 하위 폴더에 있음 (Assets/Texture/KM, Assets/Material/KM ...)
//  다른 프로젝트로 옮길 때 : Assets/*/KM 폴더들을 그대로 복사
void Loader_KMCannon::LoadAssets()
{
	FPAssetLoader* AssetLoader = static_cast<FPAssetLoader*>(FPGameInstance::Get().GetAssetLoader());

	//소리 : Assets/Sound/KM 의 json 전부 (json 의 Name = 코드에서 찾는 이름, Path = SoundResource 안 파일)
	{
		std::filesystem::path Dir = FPPathManager::Get().GetAssetPath("Sound/KM");
		std::error_code Error;
		for (const auto& Entry : std::filesystem::directory_iterator(Dir, Error))
			if (Entry.path().extension() == ".json")
				AssetLoader->LoadSound("KM/" + Entry.path().filename().string(), AssetOwner::User);
	}

	//대포 메쉬 (Canon_T2) : FBX 재질 속성용 셰이더
	{
		AssetLoader->LoadPixelShader("KM/BlenderCannonPixelShader.json", AssetOwner::User);

		AssetLoader->LoadTexture("KM/Canon_T2/Canon_Low_Canon_BaseColor_png.json", AssetOwner::User);
		AssetLoader->LoadTexture("KM/Canon_T2/Canon_Low_Canon_Normal_png.json", AssetOwner::User);
		AssetLoader->LoadTexture("KM/Canon_T2/Canon_Low_Canon_Metallic_png.json", AssetOwner::User);
		AssetLoader->LoadTexture("KM/Canon_T2/Canon_Low_Canon_Roughness_png.json", AssetOwner::User);

		AssetLoader->LoadMaterial("KM/Canon_T2/Canon_Canon_1_StaticMesh_MaterialInstance.json", AssetOwner::User);

		AssetLoader->LoadStaticMesh("KM/Canon_T2/Canon_1_StaticMesh.json", AssetOwner::User);
	}

	//발사 FX : 연기 + 총구 섬광 (CannonFireEffectSystem) (CannonFireFX 가 넘김)
	{
		//Vertex / Pixel Shader 는 Engine 공용 FXParticleVertexShader / FXParticlePixelShader 사용 (그리기는 CannonFireEffectSystem)
		//BlendState : 연기 = 알파, 섬광 = 더하기 (ONE + ONE)
		AssetLoader->LoadBlendState("KM/BS_FX_ALPHA.json", AssetOwner::User);
		AssetLoader->LoadBlendState("KM/BS_FX_ADD.json", AssetOwner::User);

		AssetLoader->LoadTexture("KM/FX/FX_Smoke_dds.json", AssetOwner::User);
		AssetLoader->LoadTexture("KM/FX/FX_MuzzleFront_jpg.json", AssetOwner::User);
		AssetLoader->LoadTexture("KM/FX/FX_MuzzleSide_jpg.json", AssetOwner::User);
		//UI 텍스처 = Texture/KM/UI/ 안 json 전부 (크로스헤어 + 상태별 UI 이미지 "<키>_<순서>_..." → PhaseImageHud)
		std::error_code UiErr;
		for (const auto& Entry : std::filesystem::directory_iterator(FPPathManager::Get().GetAssetPath("Texture/KM/UI"), UiErr))
			if (Entry.path().extension() == ".json")
				AssetLoader->LoadTexture("KM/UI/" + Entry.path().filename().string(), AssetOwner::User);
		//Material : CannonFireEffectSystem 이 종류마다 MakeMaterial 로 하나씩 만들어 공유
		AssetLoader->LoadMaterial("KM/FX/FX_Smoke_Material.json", AssetOwner::User);
		AssetLoader->LoadMaterial("KM/FX/FX_MuzzleFront_Material.json", AssetOwner::User);
		AssetLoader->LoadMaterial("KM/FX/FX_MuzzleSide_Material.json", AssetOwner::User);
		//포구 빛번짐 : 점광원 대신 빛 색 둥근 판 (텍스처 없음, 깊이 0 = 항상 맨 앞)
		AssetLoader->LoadPixelShader("KM/FXGlowFrontPixelShader.json", AssetOwner::User);
		AssetLoader->LoadMaterial("KM/FX/FX_MuzzleGlow_Material.json", AssetOwner::User);
	}

	//배 물거품 (ShipWakeFX) : 뱃머리 V자 판 · 고물 거품 조각. 텍스처 원본 = TextureResource/ShipWake
	{
		AssetLoader->LoadVertexShader("KM/ShipWakeVertexShader.json", AssetOwner::User);	//수면에 눕힌 판. Pixel = Engine 공용 FXParticlePixelShader (BS_FX_ADD)
		//텍스처 = Texture/KM/ShipWake/ 안 json 전부 (뱃머리 텍스처는 배마다 FShipType 의 BowTexture 로 고름)
		std::error_code Err;
		for (const auto& Entry : std::filesystem::directory_iterator(FPPathManager::Get().GetAssetPath("Texture/KM/ShipWake"), Err))
			if (Entry.path().extension() == ".json")
				AssetLoader->LoadTexture("KM/ShipWake/" + Entry.path().filename().string(), AssetOwner::User);
		if (Err) std::cout << "[Loader_KMCannon] folder not found : Texture/KM/ShipWake" << std::endl;
		AssetLoader->LoadMaterial("KM/ShipWake/ShipWake_Bow_Material.json", AssetOwner::User);
		AssetLoader->LoadMaterial("KM/ShipWake/ShipWake_Foam_Material.json", AssetOwner::User);
	}

	//하늘 : F12 로 바꾸는 SphereMap (Equirectangular, 2:1) · 스카이박스 재질 (ASkyBox · ASkyLight)
	{
		AssetLoader->LoadTexture("KM/Sky/Sky_Trapdoor_jpg.json", AssetOwner::User);
		AssetLoader->LoadMaterial("KM/Sky/Sky_Trapdoor_Material.json", AssetOwner::User);
	}

	//타겟 구슬 (PlayerAim) : 조명 없이 한 색 + 깊이 0 으로 항상 맨 앞. 안 불러오면 MakeMaterial 이 DefaultMaterial 로 바꿔치기함
	{
		AssetLoader->LoadPixelShader("KM/AimMarkPixelShader.json", AssetOwner::User);
		AssetLoader->LoadMaterial("KM/AimMarkMaterial.json", AssetOwner::User);
	}

	//적 포탄 착탄 예고 (HitIndicator) : 수면에 눕힌 빨간 원 (Vertex = 물거품 셰이더, 위에서 불러옴. Pixel = 깊이 쓰는 둥근 원 → 배에 가려짐)
	AssetLoader->LoadPixelShader("KM/HitMarkPixelShader.json", AssetOwner::User);
	AssetLoader->LoadMaterial("KM/HitMark_Material.json", AssetOwner::User);
}