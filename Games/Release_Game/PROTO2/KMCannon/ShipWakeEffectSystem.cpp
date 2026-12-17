#include "ShipWakeEffectSystem.h"
#include "ForestPearlEngine/FPEffectRenderList.h"
#include "ForestPearlEngine/FPMaterialInterface.h"
#include "ForestPearlEngine/FPAssetManager.h"
#include "ForestPearlEngine/FPGameInstance.h"
#include <iostream>

//보면서 조절할 값들
namespace
{
	const FPVector3 FOAM_COLOR(0.9f, 0.95f, 1.0f);	//더하기 블렌드라 색 × 세기 = 밝기

	//뱃머리 판 텍스처 방향 : +1 = 텍스처 오른쪽(u = 1) 이 배 앞. 뾰족한 끝이 뒤로 보이면 −1
	const float BOW_AXIS_SIGN = 1.0f;
}

void ShipWakeEffectSystem::Initialize()
{
	//뱃머리 Material 은 텍스처마다 처음 쓸 때 GetBowMaterial 이 만듦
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

//뱃머리 판은 매 Tick ShipWakeFX 가 ClearBows 후 다시 채우므로 시뮬레이션할 상태가 없음
void ShipWakeEffectSystem::Update(float DeltaTime)
{
}

void ShipWakeEffectSystem::CollectRenderData(FPEffectRenderList& RenderList)
{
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
	Bows.clear();
}
