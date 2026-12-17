#pragma once
#include <vector>
#include "ForestPearlEngine/FPEffectSystem.h"
#include "ForestPearlEngine/Define/FPMath.h"
#include "CannonBall.h"		//AmmoType, SurfaceType

class FPMaterialInterface;

//////////////////////////////////////////////////////////////////////////////
//
// CannonFireEffectSystem : 대포 연기 · 총구 섬광 Custom EffectSystem
//
//  - 연기 / 섬광 Billboard를 Component/Material 생성 없이 Pool + RenderData 제출 방식으로 그린다.
//  - 동적 광원(점광원)은 이 System이 아니라 CannonFireFX(Actor)가 Light Component로 관리한다.
//  - Smoke / MuzzleFront / MuzzleSide 는 각각 하나의 공유 Material만 사용한다.
//  - 퍼프 한 무리 = SmokeDesc : 발사 연기 · 착탄 먼지 · 물보라 · 포탄 꼬리 모두 같은 연기 풀에서 값만 바꿔 뿜는다 (값은 .cpp 의 표)
//
class CannonFireEffectSystem : public FPEffectSystem
{
public:
	struct SmokeDesc
	{
		int   Count;					//한 번에 뿜는 수 (0 = 아무것도 안 함)
		float SizeMin, SizeMax;			//크기 (m)
		float LifeMin, LifeMax;			//수명 (초)
		FPVector3 ColA, ColB;			//시작색 → 끝색
		float Gravity;					//아래로 끄는 힘 (m/s²) : 연기 0
		float WindScale;				//바람을 얼마나 타나 : 1 = 그대로, 0 = 안 탐
		float Alpha = 0.6f;				//진하기 (안 적으면 0.4 = 보통 연기). 불꽃처럼 진해야 하면 크게
	};

private:
	struct Puff
	{
		FPVector3 Pos, Vel;			//위치, 속도 (m/s)
		float Age = 0, Life = 1;		//지난 시간, 수명 (초)
		float Size = 1, Rot = 0, Spin = 0;
		FPVector3 ColA, ColB;		//시작색 → 끝색 (수명 동안 섞임)
		float Gravity = 0;			//아래로 끄는 힘 (m/s²)
		float WindScale = 0;		//바람을 얼마나 타나
		float Alpha = 0.4f;			//진하기
		bool  bLive = false;
	};

	struct Flash
	{
		FPVector3 Pos, Dir;
		float T = 0;			//남은 시간 : > 0 이면 그림
		float Glow = 0;			//빛번짐 남은 시간 (섬광보다 조금 오래)
		bool  bDrawn = false;	//한 번이라도 그렸나 : 프레임이 느려도 (FPS 7 이면 한 프레임 0.14초) 최소 한 번은 보이게
		float Rot = 0;			//정면 별 각도 : 쏠 때마다 다르게
	};

	static constexpr int SMOKE_MAX = 1024;	//발사 408 × 10초에 2번 + 착탄 408 + 꼬리 544 ≈ 1770 + 여유. 넘치면 거의 사라진 퍼프부터 뺏음
	static constexpr int FLASH_MAX = 40;	//포구 34 + 여유

	Puff Smoke[SMOKE_MAX];
	Flash Flashes[FLASH_MAX];
	FPVector3 Wind = { 1.f, 0.3f, -3.0f };		//바람 : 모든 퍼프를 이 방향 · 세기로 밂 (m/s²)

	//Smoke / MuzzleFront / MuzzleSide 공유 Material (System 생명주기 동안 유지, 파티클마다 새로 만들지 않음)
	FPMaterialInterface* SmokeMaterial = nullptr;
	FPMaterialInterface* MuzzleFrontMaterial = nullptr;
	FPMaterialInterface* MuzzleSideMaterial = nullptr;
	FPMaterialInterface* MuzzleGlowMaterial = nullptr;	//점광원 대신 빛번짐 판 (항상 맨 앞)

	struct ChargeGlow { FPVector3 Pos; float k; };
	std::vector<ChargeGlow> Charges;		//이번 프레임 발포 예고 빛 (그린 뒤 비움)

	//새 퍼프 한 칸 (빈 칸 없으면 거의 사라진 퍼프를 뺏음) : 모양은 Desc 대로, 속도는 부르는 쪽에서
	Puff* EmitSmoke(const FPVector3& Pos, const SmokeDesc& Desc);

public:
	virtual void Initialize() override;
	virtual void Update(float DeltaTime) override;
	virtual void CollectRenderData(FPEffectRenderList& RenderList) override;
	virtual void Reset() override;

	//쏜 순간 한 번 : Pos = 총구(월드), Dir = 포신 방향(월드, 정규화). 연기 + 섬광 Billboard
	void Fire(const FPVector3& Pos, const FPVector3& Dir);

	//발포 예고 : 매 프레임 부름 (안 부르면 사라짐). k = 0 → 1 (쏘기 직전) : 빨간 빛번짐이 점점 커지고 진해짐
	void Charge(const FPVector3& Pos, float k) { Charges.push_back({ Pos, k }); }

	//포탄이 사라진 순간 한 번 : 탄 종류 × 맞은 표면 → IMPACT 표대로 (표면마다 두 겹)
	void Impact(AmmoType Ammo, SurfaceType Surface, const FPVector3& Pos);

	//맞은 배에 붙은 불 : 불이 붙어 있는 동안 매 프레임 (자리는 배가 정함). k = 1 → 0 (꺼져 갈수록 덜 뿜음)
	void Burn(const FPVector3& Pos, float DeltaTime, float k);

	//가라앉는 배 연기 : 배 위 한 자리에서 매 프레임 (자리는 배가 정함). k = 1 → 0 (잦아들수록 덜 뿜음). 불 없이 검은 연기만
	void SinkSmoke(const FPVector3& Pos, float DeltaTime, float k);

	//날아가는 포탄 꼬리 : CannonBall 이 TrailStep(m) 마다 한 번 → TRAIL 표대로
	void Trail(AmmoType Ammo, const FPVector3& Pos);

	//바람 바꾸기 : 이미 떠 있는 연기도 다음 프레임부터 새 바람을 탐
	void SetWind(const FPVector3& W) { Wind = W; }
};
