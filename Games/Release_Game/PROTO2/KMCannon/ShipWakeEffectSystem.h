#pragma once
#include "ForestPearlEngine/FPEffectSystem.h"
#include "ForestPearlEngine/Define/FPMath.h"
#include <string>
#include <unordered_map>
#include <vector>

class FPMaterialInterface;

//////////////////////////////////////////////////////////////////////////////
//
// ShipWakeEffectSystem : 배 물거품 Custom EffectSystem (CannonFireEffectSystem 처럼)
//
//  - 뱃머리 판(Bow Wave)만 담당 : Component/Material 생성 없이 RenderData 제출 방식으로 그린다.
//  - 판은 모두 수면에 눕힘 (ShipWakeVertexShader). 픽셀은 Engine 공용 FXParticlePixelShader, 더하기 블렌드
//  - 언제 · 어디에 낼지는 ShipWakeFX(Actor) 가 정함 : 이 System 은 그리기만 맡음
//  - Effect 패스는 물 반사(PlanarReflection)에 안 들어감 → 반사에 안 찍힘
//  - 고물 거품(Stern Foam)은 Screen Space Decal 로 바뀌어 ShipWakeFX 의 FPDecalComponent Pool 이 맡음
//
class ShipWakeEffectSystem : public FPEffectSystem
{
	private:
		struct BowDraw
		{
			FPVector3 Center, Fwd;
			float Length = 1, Width = 1, Power = 0;
			FPMaterialInterface* Material = nullptr;
		};

		std::vector<BowDraw> Bows;				//이번 프레임 뱃머리 판 (ShipWakeFX 가 매 Tick ClearBows 후 채움)

		//공유 Material : 뱃머리는 텍스처마다 하나 (System 생명주기 동안 유지)
		std::unordered_map<std::string, FPMaterialInterface*> BowMaterials;
		FPMaterialInterface* GetBowMaterial(const std::string& Texture);

	public:
		virtual void Initialize() override;
		virtual void Update(float DeltaTime) override;
		virtual void CollectRenderData(FPEffectRenderList& RenderList) override;
		virtual void Reset() override;

		//뱃머리 판 : 매 Tick ClearBows 다음 배마다 AddBow
		//  Center = 판 가운데 (월드), Fwd = 배 앞 (수평, 정규화), Length · Width = 판 크기 (m), Power = 세기 0 ~ 1
		//  Texture = TextureResource/ShipWake/<이름>.png 의 이름 (FShipType 의 BowTexture)
		void ClearBows() { Bows.clear(); }
		void AddBow(const FPVector3& Center, const FPVector3& Fwd, float Length, float Width, float Power, const std::string& Texture);
};
