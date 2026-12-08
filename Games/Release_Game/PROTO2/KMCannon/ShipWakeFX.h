#pragma once
#include "ForestPearlEngine/Object/Actor.h"
#include "ForestPearlEngine/Define/FPMath.h"
#include <string>

class FPSceneComponent;
class FPStaticMeshComponent;
class FPMaterialInterface;
class ShipModel;

//////////////////////////////////////////////////////////////////////////////
//
// 배가 지나갈 때 수면 물거품 : 레벨 JSON 에 한 개 놓는 월드 액터 (CannonFireFX 처럼)
//
//  뱃머리 : 배마다 V자 판 하나 (ShipBowWaveFoam) → 배 위치 · 요를 매 프레임 따라감 (롤 · 피치는 안 따라감)
//  고물   : 배가 STEP 만큼 갈 때마다 거품 조각 (SeaFoamParticle) 을 물 위에 남김
//           → 남은 자리에서 옆으로 퍼지고 커지며 흐려짐 = V자 항적, 배가 돌면 같이 휨
//  세기 = 배 속도 (멈추면 사라짐). 배 = 레벨의 모든 ShipModel (플레이어 · 적), 숨은 배는 안 그림
//
//  수면 높이 = 레벨의 AWater y. 물 반사에는 안 찍힘 (AWater 가 이 액터를 숨김)
//
//  ponytail: 거품 조각 = 메쉬 컴포넌트 FOAM_MAX 개 (조각마다 draw call 하나). 많이 필요하면 EffectSystem 에 눕힌 빌보드 모드 추가
//
class ShipWakeFX : public FPActor
{
private:
	struct Bow
	{
		ShipModel* Model = nullptr;
		FPStaticMeshComponent* Plane = nullptr;
		FPMaterialInterface* Material = nullptr;
		FPVector3 LastPos;			//지난 프레임 배 위치 (속도 계산)
		float Speed = 0;			//부드럽게 한 속도 (m/s)
		float Travel = 0;			//지난 거품 뒤로 간 거리
		bool bHasLast = false;
		std::string Texture;		//지금 판에 붙은 텍스처 (배 종류가 바뀌면 다시 붙임)
	};

	struct Foam
	{
		FPStaticMeshComponent* Plane = nullptr;
		FPMaterialInterface* Material = nullptr;
		FPVector3 Pos;				//월드
		FPVector3 Drift;			//옆으로 퍼지는 속도 (월드, m/s)
		float Yaw = 0;				//도
		float Size0 = 1, Size1 = 1;	//처음 · 끝 지름
		float Power = 0;			//처음 세기 (낼 때 배 속도)
		float Age = 0, Life = 0;	//Life = 0 → 빈 칸
	};

	static constexpr int BOW_MAX = 8;		//배 척수 한도 (판은 Initialize 에서 미리 만듦)
	static constexpr int FOAM_MAX = 120;

	FPSceneComponent* Root = nullptr;		//월드 원점 : 자식 상대 위치 = 월드 위치
	Bow Bows[BOW_MAX];
	int BowCount = 0;
	Foam Foams[FOAM_MAX];
	int NextFoam = 0;						//다음에 쓸 칸 (돌려씀 : 다 차면 가장 오래된 것)
	float WaterY = 0;

	void UpdateBow(Bow& B, float dt);
	void Emit(const FPVector3& Pos, const FPVector3& Drift, float Size0, float Size1, float Power);
	void UpdateFoams(float dt);

public:
	virtual void Initialize() override;
	virtual void BeginPlay() override;
	virtual void Tick() override;
};
