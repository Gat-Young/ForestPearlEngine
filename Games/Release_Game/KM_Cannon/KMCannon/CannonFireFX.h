#pragma once
#include "ForestPearlEngine/Object/Actor.h"
#include "ForestPearlEngine/Define/FPMath.h"
#include "CannonBall.h"		//AmmoType, SurfaceType

class FPSceneComponent;
class FPStaticMeshComponent;
class FPPointLightComponent;

//////////////////////////////////////////////////////////////////////////////
//
// 대포 발사 이펙트 : 연기 + 총구 섬광   (Cena Particle.cpp 의 ParticleBurst · ParticleMuzzle · LightFlash)
//
//  - 레벨 JSON 에 한 개 놓는 월드 액터 (배에 안 붙음 → 쏜 뒤 배가 움직여도 연기는 그 자리에 남음)
//  - 대포가 Fire(총구 위치, 방향) 을 부름
//  - 판 1장 = FPStaticMeshComponent 1개 (Plane 메쉬 + 빌보드 셰이더), 판마다 머티리얼 따로 (색 · 크기가 다르므로)
//
//  1. 풀   : 연기 SMOKE_MAX 칸 · 섬광 FLASH_MAX 칸을 돌려씀 (수명 끝 → SetActive(false) → 다음 발사에 재사용)
//           일제 사격(배 포구 34개) 때도 포구마다 자기 자리 · 방향에 섬광 + 연기
//  2. 연기 : 알파 섞기 · 깊이 쓰기 끔, 주황 → 회색, 퍼지며 사라짐
//  3. 섬광 : 더하기 섞기, 0.1초 동안 정면 별(보통 빌보드) + 옆 불꽃(늘인 빌보드) → 어느 각도에서 봐도 한쪽은 보임
//  4. 빛   : 점광원 LIGHT_MAX 개를 돌려씀, 포구마다 1개 (총구 조금 앞), [FLASH_TIME]초 동안 세기 [FLASH_POWER] → 0
//           ponytail: 일제 사격 = 점광원 34개가 [FLASH_TIME]초 동안 모든 픽셀에서 계산됨 (무거움). 느리면 뱃전마다 1개로 묶기
//
class CannonFireFX : public FPActor
{
private:
	//퍼지는 연기
	struct Puff
	{
		FPStaticMeshComponent* Mesh = nullptr;
		FPVector3 Pos, Vel;			//위치, 속도 (m/s)
		float Age = 0, Life = 1;	//지난 시간, 수명 (초)
		float Size = 1, Rot = 0, Spin = 0;
		FPVector3 ColA, ColB;		//시작색 → 끝색 (수명 동안 섞임)
		float Gravity = 0;			//아래로 끄는 힘 (m/s²) : 연기 0, 흙 · 물보라 > 0
		float WindScale = 0;		//바람을 얼마나 타나 : 1 = 그대로, 0 = 안 탐
		bool  bLive = false;
	};

	//섬광
	struct Flash
	{
		FPStaticMeshComponent* Front = nullptr;	//정면 별
		FPStaticMeshComponent* Side = nullptr;	//옆 불꽃
		FPVector3 Pos, Dir;
		float T = 0;			//남은 시간 : > 0 이면 그림
		float Rot = 0;			//정면 별 각도 : 쏠 때마다 다르게
	};

	static constexpr int SMOKE_MAX = 2048;	//발사 408 × 10초에 2번 + 착탄 408 + 꼬리 544 ≈ 1770 + 여유. 넘치면 거의 사라진 퍼프부터 뺏음
	static constexpr int FLASH_MAX = 40;	//포구 34 + 여유

	FPSceneComponent* Root = nullptr;			//월드 원점 : 자식들의 상대 위치 = 월드 위치
	Puff Smoke[SMOKE_MAX];
	FPVector3 Wind = { 0.3f, 0.0f, 0.0f };		//바람 : 모든 퍼프를 이 방향 · 세기로 밂 (m/s²)

	Flash Flashes[FLASH_MAX];
	struct Light
	{
		FPPointLightComponent* Comp = nullptr;
		float T = 0;			//빛 남은 시간
	};

	static constexpr int LIGHT_MAX = 40;	//포구 34 + 여유 (엔진 한도 64, 꺼진 빛은 안 셈)

	Light Lights[LIGHT_MAX];

	FPStaticMeshComponent* MakeQuad(const char* MaterialName, int Priority);
public:
	//퍼프 한 무리의 모양 : 발사 연기 · 착탄 먼지 · 물보라 모두 같은 연기 풀에서 이 값만 바꿔 뿜음 (값은 .cpp 의 표)
	struct SmokeDesc
	{
		int   Count;					//한 번에 뿜는 수 (0 = 아무것도 안 함)
		float SizeMin, SizeMax;			//크기 (m)
		float LifeMin, LifeMax;			//수명 (초)
		FPVector3 ColA, ColB;			//시작색 → 끝색
		float Gravity;					//아래로 끄는 힘 (m/s²) : 연기 0
		float WindScale;				//바람을 얼마나 타나 : 연기 1, 흙먼지 0.5, 물보라 0.1 (빠뜨리면 0 = 안 탐)
	};

private:
	Puff* EmitSmoke(const FPVector3& Pos, const SmokeDesc& Desc);
	void UpdateSmoke(float dTime);
	void UpdateMuzzle(float dTime);

public:
	virtual void Initialize() override;
	virtual void BeginPlay() override;
	virtual void Tick() override;

	//쏜 순간 한 번 : Pos = 총구 (월드), Dir = 포신 방향 (월드, 정규화), bLight = 이 자리에 빛도 켬
	void Fire(const FPVector3& Pos, const FPVector3& Dir, bool bLight = true);

	//빛만 켬 (빈 칸, 없으면 가장 오래된 칸) : 일제 사격 때 뱃전 가운데에 한 번
	void FlashLight(const FPVector3& Pos);

	//포탄이 사라진 순간 한 번 : 탄 종류 × 맞은 표면 → IMPACT 표대로
	void Impact(AmmoType Ammo, SurfaceType Surface, const FPVector3& Pos);

	//날아가는 포탄 꼬리 : CannonBall 이 TrailStep(m) 마다 한 번 → TRAIL 표대로
	void Trail(AmmoType Ammo, const FPVector3& Pos);

	//바람 바꾸기 : 이미 떠 있는 연기도 다음 프레임부터 새 바람을 탐
	void SetWind(const FPVector3& W) { Wind = W; }
};
