#pragma once
#include "ForestPearlEngine/Object/Actor.h"
#include "ForestPearlEngine/Define/FPMath.h"
#include "CannonBall.h"		//AmmoType, SurfaceType

class FPSceneComponent;

//////////////////////////////////////////////////////////////////////////////
//
// 대포 발사 이펙트를 CannonFireEffectSystem 에 넘기는 월드 액터 (레벨 JSON 에 한 개)
//
//  - 연기(Puff) · 총구 섬광(Flash) Billboard는 CannonFireEffectSystem(FPEffectSystem)으로 이전되었다.
//  - 대포 · 배 · 포탄은 이 액터의 함수를 부르고, 이 액터는 EffectSystem 에 위임만 한다
//  - 점광원 (섬광 빛) 은 없앰 : 일제 사격 때 무거워서 끔
//
class CannonFireFX : public FPActor
{
private:
	FPSceneComponent* Root = nullptr;			//월드 원점

public:
	virtual void Initialize() override;
	virtual void BeginPlay() override;

	//쏜 순간 한 번 : Pos = 총구 (월드), Dir = 포신 방향 (월드, 정규화)
	void Fire(const FPVector3& Pos, const FPVector3& Dir);

	//발포 예고 빨간 빛 : 쏘기 전 매 프레임 (EffectSystem 에 위임). k = 0 → 1
	void Charge(const FPVector3& Pos, float k);

	//포탄이 사라진 순간 한 번 : 탄 종류 × 맞은 표면 → 연기는 EffectSystem
	void Impact(AmmoType Ammo, SurfaceType Surface, const FPVector3& Pos);

	//맞은 배에 붙은 불 : 불이 붙어 있는 동안 매 프레임 (EffectSystem 에 위임). k = 1 → 0
	void Burn(const FPVector3& Pos, float DeltaTime, float k);

	//가라앉는 배 연기 : 매 프레임 (EffectSystem 에 위임). k = 1 → 0
	void SinkSmoke(const FPVector3& Pos, float DeltaTime, float k);

	//날아가는 포탄 꼬리 : CannonBall 이 TrailStep(m) 마다 한 번 (EffectSystem 에 위임)
	void Trail(AmmoType Ammo, const FPVector3& Pos);

	//바람 바꾸기 : 이미 떠 있는 연기도 다음 프레임부터 새 바람을 탐 (EffectSystem 에 위임)
	void SetWind(const FPVector3& W);
};
