#pragma once
#include "ForestPearlEngine/Object/Actor.h"
#include "ForestPearlEngine/Define/FPMath.h"
#include <string>
#include <unordered_map>

class FPSceneComponent;
class FPDecalComponent;
class FPMaterialInterface;
class ShipModel;

//////////////////////////////////////////////////////////////////////////////
//
// 배가 지나갈 때 수면 물거품 : 레벨 JSON 에 한 개 놓는 월드 액터 (CannonFireFX 처럼)
//
//  이 액터는 배를 보고 언제 · 어디에 낼지만 정하고, 그리기는 기존 Screen Space Decal 시스템(FPDecalComponent)이 맡음
//  뱃머리 : 배마다 V자 판 하나 (FShipType 의 BowTexture) = Screen Space Decal. ShipModel 의 "BowWave" 소켓 Transform(위치 · 앞 방향 · 폭 · 길이)을 매 프레임 따라감
//           Decal 은 배마다 Pool(BowDecals)에서 하나씩 빌려 쓰고, 고물 거품과 같은 Material(ShipWake_FoamDecal_Material)에 텍스처만 뱃머리 것으로 바꿔 씀
//  고물   : 배가 STEP 만큼 갈 때마다 거품 조각 (SeaFoamParticle) 을 물 위에 남김 = Screen Space Decal
//           ShipWakeFX 가 FPDecalComponent Pool(FOAM_MAX 개)을 소유하고 재사용 : 기존 Decal 시스템(FPDecalRenderProxyList · DecalRenderPass · GPU Instancing)이 그림
//           Decal 은 Ocean 이 Scene Depth 에 기록한 실제 수면 형상(Gerstner Wave)에 투영되고, Ocean 이 Stencil 을 기록한 Pixel(수면)에만 나타남 (DecalRenderPass 의 Hardware Stencil Test)
//           → 남은 자리에서 옆으로 퍼지고 커지며 흐려짐 = V자 항적, 배가 돌면 같이 휨. 이미 낸 거품은 배를 따라가지 않음
//  정지   : 배가 서 있으면 선체 아래 수면 전면(길이 × 폭 타원 안)에서 거품이 조금씩 계속 생김. 속도가 붙을수록 줄고 고물 항적이 대신함
//  세기 = 배 속도. 배 = 레벨의 모든 ShipModel (플레이어 · 적), 숨은 배는 안 그림
//
//  수면 높이 = AOcean 의 OceanMaterial 의 SurfaceLevel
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
		float IdleAccum = 0;		//정지 거품 발생 누적 (1 이 될 때마다 한 조각)
		int DecalSlot = -1;			//뱃머리 Decal Pool(BowDecals)에서 빌려 쓰는 칸 (-1 = 없음)
		std::string DecalTexture;	//지금 Decal 에 붙은 뱃머리 텍스처 이름 (바뀔 때만 Material 교체)
		bool bHasLast = false;
	};

	static constexpr int BOW_MAX = 32;		//배 모델 한도 (배 척수 × 배 종류) = 뱃머리 Decal Pool 크기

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

	//뱃머리 판 Decal Pool : 배 한 척당 하나를 빌려 쓰고 모델이 사라지면 반환 (Component 는 만들고 지우지 않고 재사용)
	FPDecalComponent* BowDecals[BOW_MAX] = {};
	bool bBowDecalUsed[BOW_MAX] = {};
	std::unordered_map<std::string, FPMaterialInterface*> BowMaterials;	//뱃머리 텍스처 이름 → Material (같은 텍스처의 배는 Material 공유)

	FPSceneComponent* Root = nullptr;
	Bow Bows[BOW_MAX];
	int BowCount = 0;
	float WaterY = 0;						//수면 높이 (AOcean 의 OceanMaterial 의 SurfaceLevel)
	bool bHasOcean = false;					//OceanMaterial 을 찾았는지 : false 면 Wake 를 만들지 않음

	void FindOcean();
	void InitBowDecalPool();
	int AcquireBowDecal();
	void ReleaseBowDecal(Bow& B);
	FPMaterialInterface* GetBowMaterial(const std::string& Texture);
	void SyncBows();
	void UpdateBow(Bow& B, float dt);

	//고물 거품 : Pool 초기화 · 발생 · 갱신
	void InitSternFoamPool();
	void EmitSternFoam(const FPVector3& Position, const FPVector3& Drift, float Size0, float Size1, float Power);
	void EmitHullFoam(const FPVector3& Center, const FPVector3& AxisZ, const FPVector3& AxisX, float Length, float Width);	//정지 거품 : 선체 아래 수면 아무 데나
	void UpdateSternFoams(float DeltaTime);

public:
	virtual void Initialize() override;
	virtual void BeginPlay() override;
	virtual void Tick() override;

	//이미 낸 고물 거품을 모두 지움 (처음부터 다시 · 레벨 재시작 : 이전 전투 자리에 거품이 남지 않게). Component 는 지우지 않고 Pool 에 반환만 함
	void ResetSternFoams();
#if defined(_DEBUG)
	void ResetShipTravel(const ShipModel* Model);
#endif
};
