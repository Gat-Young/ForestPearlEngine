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
//  - 판을 Component/Material 생성 없이 Pool + RenderData 제출 방식으로 그린다.
//  - 판은 모두 수면에 눕힘 (ShipWakeVertexShader). 픽셀은 Engine 공용 FXParticlePixelShader, 더하기 블렌드
//  - 언제 · 어디에 낼지는 ShipWakeFX(Actor) 가 정함 : 이 System 은 그리기와 거품 조각 수명만 맡음
//  - 이미 낸 거품 조각은 배가 사라져도 수명이 끝날 때까지 남음
//  - Effect 패스는 물 반사(PlanarReflection)에 안 들어감 → 반사에 안 찍힘
//
//  ponytail: 판마다 draw call 하나 (Engine EffectRenderPass 가 인스턴싱 없음). 무거우면 엔진에 인스턴싱
//
class ShipWakeEffectSystem : public FPEffectSystem
{
	private:
		struct Foam
		{
			FPVector3 Pos;				//월드
			FPVector3 Drift;			//옆으로 퍼지는 속도 (월드, m/s)
			FPVector3 Axis;				//판 방향 (수평) : 조각마다 달라서 같은 무늬 반복 안 보임
			float Size0 = 1, Size1 = 1;	//처음 · 끝 지름
			float Power = 0;			//처음 세기 (낼 때 배 속도)
			float Age = 0, Life = 0;	//Life = 0 → 빈 칸
		};

		struct BowDraw
		{
			FPVector3 Center, Fwd;
			float Length = 1, Width = 1, Power = 0;
			FPMaterialInterface* Material = nullptr;
		};

		static constexpr int FOAM_MAX = 256;	//배 한 척 5 m/s ≈ 50 개 + 회전 · 여러 척 여유. 넘치면 가장 오래된 것부터 뺏음

		Foam Foams[FOAM_MAX];
		int NextFoam = 0;						//다음에 쓸 칸 (돌려씀)
		std::vector<BowDraw> Bows;				//이번 프레임 뱃머리 판 (ShipWakeFX 가 매 Tick ClearBows 후 채움)

		//공유 Material : 거품 하나, 뱃머리는 텍스처마다 하나 (System 생명주기 동안 유지)
		FPMaterialInterface* FoamMaterial = nullptr;
		std::unordered_map<std::string, FPMaterialInterface*> BowMaterials;
		FPMaterialInterface* GetBowMaterial(const std::string& Texture);

	public:
		virtual void Initialize() override;
		virtual void Update(float DeltaTime) override;
		virtual void CollectRenderData(FPEffectRenderList& RenderList) override;
		virtual void Reset() override;

		//뱃머리 판 : 매 Tick ClearBows 다음 배마다 AddBow
		//  Center = 판 가운데 (월드), Fwd = 배 앞 (수평, 정규화), Length · Width = 판 크기 (m), Power = 세기 0 ~ 1
		//  Texture = TextureResource/ShipWake/<이름>.png 의 이름 (Ships.json "BowTexture")
		void ClearBows() { Bows.clear(); }
		void AddBow(const FPVector3& Center, const FPVector3& Fwd, float Length, float Width, float Power, const std::string& Texture);

		//고물 거품 조각 하나 : Pos = 수면 위 자리, Drift = 퍼지는 속도 (m/s), Size0 → Size1 = 지름 (m), Power = 세기 0 ~ 1
		void Emit(const FPVector3& Pos, const FPVector3& Drift, float Size0, float Size1, float Power);
};
