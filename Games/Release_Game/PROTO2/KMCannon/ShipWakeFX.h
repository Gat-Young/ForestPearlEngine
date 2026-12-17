#pragma once
#include "ForestPearlEngine/Object/Actor.h"
#include "ForestPearlEngine/Define/FPMath.h"

class FPSceneComponent;
class FPDecalComponent;
class FPMaterialInterface;
class ShipModel;

//////////////////////////////////////////////////////////////////////////////
//
// 배가 지나갈 때 수면 물거품 : 레벨 JSON 에 한 개 놓는 월드 액터 (CannonFireFX 처럼)
//
//  그리기는 ShipWakeEffectSystem 이 맡고, 이 액터는 배를 보고 언제 · 어디에 낼지만 정함
//  뱃머리 : 배마다 V자 판 하나 (FShipType 의 BowTexture) → ShipModel 의 "BowWave" 소켓 자리 · 요를 매 프레임 따라감 (기존 EffectSystem 방식)
//  고물   : 배가 STEP 만큼 갈 때마다 거품 조각 (SeaFoamParticle) 을 물 위에 남김 = Screen Space Decal
//           ShipWakeFX 가 FPDecalComponent Pool(FOAM_MAX 개)을 소유하고 재사용 : 기존 Decal 시스템(FPDecalRenderProxyList · DecalRenderPass · GPU Instancing)이 그림
//           Decal 은 Ocean 이 Scene Depth 에 기록한 실제 수면 형상(Gerstner Wave)에 투영되고, Water Stencil 이 기록된 Pixel(수면)에만 나타남 (Foam 전용 Pixel Shader 가 직접 판별)
//           → 남은 자리에서 옆으로 퍼지고 커지며 흐려짐 = V자 항적, 배가 돌면 같이 휨. 이미 낸 거품은 배를 따라가지 않음
//  세기 = 배 속도. 정지 상태에서도 IDLE_* 값만큼은 조금씩 나옴. 배 = 레벨의 모든 ShipModel (플레이어 · 적), 숨은 배는 안 그림
//
//  수면 높이 = 레벨의 AOcean y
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

	//고물 거품 하나 (FPDecalComponent Pool 의 한 칸) : 수명 · 위치 · 크기는 ShipWakeFX 가 관리하고 Decal 은 표시만 맡음
	struct SternFoam
	{
		FPDecalComponent* Decal = nullptr;	//Pool 이 소유 (ShipWakeFX 의 RootComponent 에 붙음, 생성 후 삭제하지 않고 재사용)
		FPVector3 Position;					//월드 (Y = 기준 수면 높이)
		FPVector3 Drift;					//옆으로 퍼지는 속도 (월드, m/s)
		float Rotation = 0.0f;				//수평 회전 (도) : 조각마다 달라서 같은 무늬 반복 안 보임
		float Size0 = 1.0f, Size1 = 1.0f;	//처음 · 끝 지름
		float Power = 0.0f;					//처음 세기
		float Age = 0.0f, Life = 0.0f;
		bool bActive = false;
	};

	static constexpr int FOAM_MAX = 256;	//배 한 척 5 m/s ≈ 50 개 + 회전 · 여러 척 여유. 넘치면 가장 오래된 것부터 뺏음

	SternFoam Foams[FOAM_MAX];
	int NextFoam = 0;						//다음에 쓸 칸 (돌려씀)
	FPMaterialInterface* FoamDecalMaterial = nullptr;	//Pool 의 모든 Decal 이 공유하는 Material (ShipWake_FoamDecal_Material)

	FPSceneComponent* Root = nullptr;
	Bow Bows[BOW_MAX];
	int BowCount = 0;
	float WaterY = 0;						//수면 높이 (AOcean 의 FPOceanComponent 월드 Y)
	bool bHasOcean = false;					//AOcean 을 찾았는지 : false 면 Wake 를 만들지 않음

	void FindOcean();
	void SyncBows();
	void UpdateBow(Bow& B, float dt);

	//고물 거품 : Pool 초기화 · 발생 · 갱신
	void InitSternFoamPool();
	void EmitSternFoam(const FPVector3& Position, const FPVector3& Drift, float Size0, float Size1, float Power);
	void UpdateSternFoams(float DeltaTime);

public:
	virtual void Initialize() override;
	virtual void BeginPlay() override;
	virtual void Tick() override;

	//이미 낸 고물 거품을 모두 지움 (처음부터 다시 · 레벨 재시작 : 이전 전투 자리에 거품이 남지 않게). Component 는 지우지 않고 Pool 에 반환만 함
	void ResetSternFoams();
};
