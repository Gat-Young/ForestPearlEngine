#include "ShipWakeEffectSystem.h"
#include "ForestPearlEngine/FPEffectRenderList.h"
#include "ForestPearlEngine/FPMaterialInterface.h"
#include "ForestPearlEngine/FPAssetManager.h"
#include "ForestPearlEngine/FPGameInstance.h"
#include <cmath>
#include <cstdlib>
#include <iostream>

//보면서 조절할 값들
namespace
{
	const FPVector3 FOAM_COLOR(0.9f, 0.95f, 1.0f);	//더하기 블렌드라 색 × 세기 = 밝기
	const float FOAM_LIFE = 5.0f;					//거품 조각 수명 (초) : 조각마다 ±20%
	const float FADE_IN = 0.1f;						//수명 앞 이 비율 동안 켜짐, 나머지 동안 사라짐

	//뱃머리 판 텍스처 방향 : +1 = 텍스처 오른쪽(u = 1) 이 배 앞. 뾰족한 끝이 뒤로 보이면 −1
	const float BOW_AXIS_SIGN = 1.0f;

	const float WAKE_PI = 3.14159265f;
	float Rand01() { return static_cast<float>(std::rand()) / RAND_MAX; }
}

void ShipWakeEffectSystem::Initialize()
{
	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
	FoamMaterial = AssetManager->MakeMaterial("ShipWake_Foam_Material");
}

FPMaterialInterface* ShipWakeEffectSystem::GetBowMaterial(const std::string& Texture)
{
	auto It = BowMaterials.find(Texture);
	if (It != BowMaterials.end()) return It->second;

	//처음 보는 텍스처 : 머티리얼 하나 만들어 그 텍스처를 붙여 둠 (못 찾으면 머티리얼 JSON 의 기본 텍스처)
	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
	FPMaterialInterface* Material = AssetManager->MakeMaterial("ShipWake_Bow_Material");
	std::string Asset = Texture + "_png";
	if (Material != nullptr && AssetManager->HasTextureData(Asset))
		Material->SetNamedTexture(FPShaderType::PS, "TexDiff", Asset, Texture2D);
	else
		std::cout << "[ShipWakeEffectSystem] bow texture not loaded : " << Asset << std::endl;

	BowMaterials[Texture] = Material;
	return Material;
}

void ShipWakeEffectSystem::AddBow(const FPVector3& Center, const FPVector3& Fwd, float Length, float Width, float Power, const std::string& Texture)
{
	BowDraw B;
	B.Center = Center;
	B.Fwd = Fwd;
	B.Length = Length;
	B.Width = Width;
	B.Power = Power;
	B.Material = GetBowMaterial(Texture);
	Bows.push_back(B);
}

void ShipWakeEffectSystem::Emit(const FPVector3& Pos, const FPVector3& Drift, float Size0, float Size1, float Power)
{
	Foam& F = Foams[NextFoam];
	NextFoam = (NextFoam + 1) % FOAM_MAX;

	float Yaw = Rand01() * 2.0f * WAKE_PI;		//조각마다 돌려서 같은 무늬 반복 안 보이게
	F.Pos = Pos;
	F.Drift = Drift;
	F.Axis = { std::sin(Yaw), 0.0f, std::cos(Yaw) };
	F.Size0 = Size0 * (0.8f + 0.4f * Rand01());
	F.Size1 = Size1 * (0.8f + 0.4f * Rand01());
	F.Power = Power;
	F.Age = 0;
	F.Life = FOAM_LIFE * (0.8f + 0.4f * Rand01());
}

//Simulation만 : 위치 · 수명. 크기 · 밝기 계산은 CollectRenderData
void ShipWakeEffectSystem::Update(float DeltaTime)
{
	for (Foam& F : Foams)
	{
		if (F.Life <= 0) continue;
		F.Age += DeltaTime;
		if (F.Age >= F.Life) { F.Life = 0; continue; }
		F.Pos = F.Pos + F.Drift * DeltaTime;
	}
}

void ShipWakeEffectSystem::CollectRenderData(FPEffectRenderList& RenderList)
{
	for (const Foam& F : Foams)
	{
		if (F.Life <= 0 || FoamMaterial == nullptr) continue;

		float t = F.Age / F.Life;
		float Size = F.Size0 + (F.Size1 - F.Size0) * std::sqrt(t);						//처음에 빨리 퍼지고 점점 느리게
		float Fade = (t < FADE_IN) ? t / FADE_IN : 1.0f - (t - FADE_IN) / (1.0f - FADE_IN);	//잠깐 켜지고 천천히 사라짐
		float k = F.Power * Fade;

		FPEffectRenderData Data;
		Data.Position = F.Pos;
		Data.Axis = FPVector4(F.Axis.x, 0.0f, F.Axis.z, 0.0f);
		Data.Size = FPVector4(Size, Size, 0.0f, 0.0f);
		Data.Color = FPVector4(FOAM_COLOR.x * k, FOAM_COLOR.y * k, FOAM_COLOR.z * k, 1.0f);
		Data.Material = FoamMaterial;
		RenderList.Submit(Data);
	}

	for (const BowDraw& B : Bows)
	{
		if (B.Material == nullptr || B.Power <= 0.0f) continue;

		FPEffectRenderData Data;
		Data.Position = B.Center;
		Data.Axis = FPVector4(B.Fwd.x * BOW_AXIS_SIGN, 0.0f, B.Fwd.z * BOW_AXIS_SIGN, 0.0f);	//u 축 = 배 앞뒤
		Data.Size = FPVector4(B.Length, B.Width, 0.0f, 0.0f);
		Data.Color = FPVector4(FOAM_COLOR.x * B.Power, FOAM_COLOR.y * B.Power, FOAM_COLOR.z * B.Power, 1.0f);
		Data.Material = B.Material;
		RenderList.Submit(Data);
	}
}

void ShipWakeEffectSystem::Reset()
{
	for (Foam& F : Foams) F.Life = 0;
	Bows.clear();
}
