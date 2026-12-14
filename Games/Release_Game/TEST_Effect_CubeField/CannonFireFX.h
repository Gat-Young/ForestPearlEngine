#pragma once
#include "ForestPearlEngine/Object/Actor.h"
#include "ForestPearlEngine/Define/FPMath.h"

class FPSceneComponent;

//////////////////////////////////////////////////////////////////////////////
//
// 대포 발사 이펙트를 CannonFireEffectSystem(연기)에 위임만 하는 월드 액터
//
//  - 연기(Puff) Billboard는 CannonFireEffectSystem(FPEffectSystem)으로 이전되었다.
//  - 총구 섬광(Flash Billboard) · 동적 광원(점광원)은 제거되어, 연기만 남는다.
//
class CannonFireFX : public FPActor
{
	private:
		FPSceneComponent* Root = nullptr;			//월드 원점 : 자식들의 상대 위치 = 월드 위치

	public:
		virtual void Initialize() override;
		virtual void BeginPlay() override;

		//쏜 순간 한 번 : Pos = 총구 (월드), Dir = 포신 방향 (월드, 정규화)
		void Fire(const FPVector3& Pos, const FPVector3& Dir);
};
