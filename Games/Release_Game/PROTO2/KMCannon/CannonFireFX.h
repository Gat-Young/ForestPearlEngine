#pragma once
#include "ForestPearlEngine/Object/Actor.h"
#include "ForestPearlEngine/Define/FPMath.h"
#include "CannonBall.h"		//AmmoType, SurfaceType

class FPSceneComponent;
class FPPointLightComponent;

//////////////////////////////////////////////////////////////////////////////
//
// 대포 발사 이펙트 중 동적 광원(점광원)만 담당하는 월드 액터
//
//  - 연기(Puff) · 총구 섬광(Flash) Billboard는 CannonFireEffectSystem(FPEffectSystem)으로 이전되었다.
//    (레벨 JSON에 한 개 놓는 월드 액터 → 쏜 뒤 배가 움직여도 빛은 그 자리에 남음)
//  - 대포가 Fire(총구 위치, 방향)를 부르면, 연기/섬광은 EffectSystem에 Emit만 위임하고
//    이 액터는 기존처럼 점광원 풀만 돌려쓴다.
//
//  빛 : 점광원 LIGHT_MAX개를 돌려씀, 포구마다 1개 (총구 조금 앞), FLASH_TIME초 동안 세기 FLASH_POWER -> 0
//       ponytail: 일제 사격 = 점광원 34개가 FLASH_TIME초 동안 모든 픽셀에서 계산됨 (무거움). 느리면 뱃전마다 1개로 묶기
//
class CannonFireFX : public FPActor
{
	private:
		struct Light
		{
			FPPointLightComponent* Comp = nullptr;
			float T = 0;			//빛 남은 시간
		};

		static constexpr int LIGHT_MAX = 40;	//포구 34 + 여유 (엔진 한도 64, 꺼진 빛은 안 셈)

		FPSceneComponent* Root = nullptr;			//월드 원점 : 자식들의 상대 위치 = 월드 위치
		Light Lights[LIGHT_MAX];

	public:
		virtual void Initialize() override;
		virtual void BeginPlay() override;
		virtual void Tick() override;

		//쏜 순간 한 번 : Pos = 총구 (월드), Dir = 포신 방향 (월드, 정규화), bLight = 이 자리에 빛도 켬
		void Fire(const FPVector3& Pos, const FPVector3& Dir, bool bLight = true);

		//발포 예고 빨간 빛 : 쏘기 전 매 프레임 (EffectSystem 에 위임). k = 0 → 1
		void Charge(const FPVector3& Pos, float k);

		//빛만 켬 (빈 칸, 없으면 가장 오래된 칸) : 일제 사격 때 뱃전 가운데에 한 번
		void FlashLight(const FPVector3& Pos);

		//포탄이 사라진 순간 한 번 : 탄 종류 × 맞은 표면 → 연기는 EffectSystem, 필요하면 빛
		void Impact(AmmoType Ammo, SurfaceType Surface, const FPVector3& Pos);

		//맞은 배에 붙은 불 : 불이 붙어 있는 동안 매 프레임 (EffectSystem 에 위임). k = 1 → 0
		void Burn(const FPVector3& Pos, float DeltaTime, float k);

		//날아가는 포탄 꼬리 : CannonBall 이 TrailStep(m) 마다 한 번 (EffectSystem 에 위임)
		void Trail(AmmoType Ammo, const FPVector3& Pos);

		//바람 바꾸기 : 이미 떠 있는 연기도 다음 프레임부터 새 바람을 탐 (EffectSystem 에 위임)
		void SetWind(const FPVector3& W);
};
