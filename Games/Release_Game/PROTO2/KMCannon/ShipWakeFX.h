#pragma once
#include "ForestPearlEngine/Object/Actor.h"
#include "ForestPearlEngine/Define/FPMath.h"

class FPSceneComponent;
class ShipModel;

//////////////////////////////////////////////////////////////////////////////
//
// 배가 지나갈 때 수면 물거품 : 레벨 JSON 에 한 개 놓는 월드 액터 (CannonFireFX 처럼)
//
//  그리기는 ShipWakeEffectSystem 이 맡고, 이 액터는 배를 보고 언제 · 어디에 낼지만 정함
//  뱃머리 : 배마다 V자 판 하나 (FShipType 의 BowTexture) → 배 위치 · 요를 매 프레임 따라감 (롤 · 피치는 안 따라감)
//  고물   : 배가 STEP 만큼 갈 때마다 거품 조각 (SeaFoamParticle) 을 물 위에 남김
//           → 남은 자리에서 옆으로 퍼지고 커지며 흐려짐 = V자 항적, 배가 돌면 같이 휨
//  세기 = 배 속도 (멈추면 사라짐). 배 = 레벨의 모든 ShipModel (플레이어 · 적), 숨은 배는 안 그림
//
//  수면 높이 = 레벨의 AWater y
//
class ShipWakeFX : public FPActor
{
private:
	struct Bow
	{
		ShipModel* Model = nullptr;
		FPVector3 LastPos;			//지난 프레임 배 위치 (속도 계산)
		float Speed = 0;			//부드럽게 한 속도 (m/s)
		float Travel = 0;			//지난 거품 뒤로 간 거리
		bool bHasLast = false;
	};

	static constexpr int BOW_MAX = 32;		//배 모델 한도 (배 척수 × 배 종류)

	FPSceneComponent* Root = nullptr;
	Bow Bows[BOW_MAX];
	int BowCount = 0;
	float WaterY = 0;

	void SyncBows();
	void UpdateBow(Bow& B, float dt);

public:
	virtual void Initialize() override;
	virtual void BeginPlay() override;
	virtual void Tick() override;
};
