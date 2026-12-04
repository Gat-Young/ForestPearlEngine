#pragma once
#include "ForestPearlEngine/FPEffectSystem.h"
#include "ForestPearlEngine/Define/FPMath.h"

class FPMaterialInterface;

//////////////////////////////////////////////////////////////////////////////
//
// CannonFireEffectSystem : 대포 발사 연기 · 총구 섬광 Custom EffectSystem
//
//  - 기존 CannonFireFX(Actor)가 FPStaticMeshComponent로 그리던 연기/섬광 Billboard를
//    Component/Material 생성 없이 Pool + RenderData 제출 방식으로 옮긴 것이다.
//  - 동적 광원(점광원)은 이 System이 아니라 여전히 CannonFireFX(Actor)가 Light Component로 관리한다.
//  - Smoke / MuzzleFront / MuzzleSide 는 각각 하나의 공유 Material만 사용한다.
//
class CannonFireEffectSystem : public FPEffectSystem
{
	private:
		struct Puff
		{
			FPVector3 Pos, Vel;			//위치, 속도 (m/s)
			float Age = 0, Life = 1;		//지난 시간, 수명 (초)
			float Size = 1, Rot = 0, Spin = 0;
			bool  bLive = false;
		};

		struct Flash
		{
			FPVector3 Pos, Dir;
			float T = 0;			//남은 시간 : > 0 이면 그림
			float Rot = 0;			//정면 별 각도 : 쏠 때마다 다르게
		};

		static constexpr int SMOKE_MAX = 448;	//포구 34 x 연기 12 + 여유
		static constexpr int FLASH_MAX = 40;	//포구 34 + 여유

		Puff Smoke[SMOKE_MAX];
		Flash Flashes[FLASH_MAX];

		//Smoke / MuzzleFront / MuzzleSide 공유 Material (System 생명주기 동안 유지, 파티클마다 새로 만들지 않음)
		FPMaterialInterface* SmokeMaterial = nullptr;
		FPMaterialInterface* MuzzleFrontMaterial = nullptr;
		FPMaterialInterface* MuzzleSideMaterial = nullptr;

		//빈 칸 하나에 새 연기 (빈 칸 없으면 nullptr) : 부르는 쪽에서 속도 · 수명을 덮어씀
		Puff* EmitSmoke(const FPVector3& Pos);

	public:
		virtual void Initialize() override;
		virtual void Update(float DeltaTime) override;
		virtual void CollectRenderData(FPEffectRenderList& RenderList) override;
		virtual void Reset() override;

		//쏜 순간 한 번 : Pos = 총구(월드), Dir = 포신 방향(월드, 정규화). 연기 + 섬광 Billboard만 발생시킨다.
		void Fire(const FPVector3& Pos, const FPVector3& Dir);
};
