#include "CannonFireEffectSystem.h"
#include "ForestPearlEngine/FPEffectRenderList.h"
#include "ForestPearlEngine/FPMaterialInterface.h"
#include "ForestPearlEngine/FPAssetManager.h"
#include "ForestPearlEngine/FPGameInstance.h"
#include <cstdlib>
#include <algorithm>

//보면서 조절할 값들 (xRef KM_Cannon 의 CannonFireFX 값 그대로)
namespace
{
	const float MUZZLE_TIME = 0.1f;		//총구 불꽃 보이는 시간 (초)
	const float FRONT_SIZE = 1.5f;		//정면 별 크기 (m)
	const float SIDE_LEN = 3.0f;		//옆 불꽃 길이 : 640x480 = 4 : 3
	const float SIDE_WIDTH = 2.25f;
	const float SIDE_BACK = 0.3f;		//옆 불꽃 왼쪽 꽃잎을 총구 뒤로 이만큼

	//빛번짐 : 점광원 대신 빛 색 둥근 판 (FXGlowFrontPixelShader, 항상 맨 앞). 일제 사격이면 여러 장이 더해져 더 밝아짐
	const float GLOW_TIME = 0.25f;		//보이는 시간 (초) : 섬광(MUZZLE_TIME)보다 조금 오래
	const float GLOW_SIZE = 10.0f;		//지름 (m)
	const FPVector3 GLOW_COLOR(1.0f, 0.6f, 0.25f);	//주황 불빛
	const float GLOW_STRENGTH = 1.0f;

	//발포 예고 빛 (적이 쏘기 전) : 같은 빛번짐 판, 빨강. k (0 → 1) 에 따라 커지고 진해짐
	const FPVector3 CHARGE_COLOR(1.0f, 0.08f, 0.02f);
	const float CHARGE_SIZE_MIN = 0.2f, CHARGE_SIZE_MAX = 1.0f;	//지름 (m)
	const float CHARGE_STRENGTH = 1.2f;	//판 한 장 세기 (더하기라 겹치면 밝아짐)

	float Rand(float a, float b) { return a + (b - a) * (rand() / (float)RAND_MAX); }

	using SmokeDesc = CannonFireEffectSystem::SmokeDesc;

	//발사부 : 포신 방향으로 확 뿜어졌다가 공기 저항으로 멈추고 위로 퍼짐
	const FPVector3  SMOKE_A(1.f, 1.f, 1.f), SMOKE_B(1.4f, 1.4f, 1.4f);// SMOKE_A(0.7f, 0.5f, 0.1f), SMOKE_B(0.6f, 0.6f, 0.6f);	//포구 연기 : 주황(불씨) → 회색
	const SmokeDesc MUZZLE_SMOKE = { 6, 1.0f, 2.0f, 5.7f, 10.6f, SMOKE_A, SMOKE_B, 0.0f, 1.0f };

	//착탄부 : 퍼프 모양 + 튀는 방향
	struct ImpactDesc
	{
		SmokeDesc Smoke;
		float Up, Spread;		//위로 튀는 속도, 옆으로 퍼지는 속도 (m/s)
	};

	const FPVector3 DUST_A(0.45f, 0.35f, 0.25f), DUST_B(0.55f, 0.50f, 0.45f);	//흙먼지
	const FPVector3 WATER_A(0.9f, 0.95f, 1.0f), WATER_B(0.8f, 0.85f, 0.9f);		//물기둥 (흰 물보라)
	const FPVector3 MIST_A(0.85f, 0.88f, 0.9f), MIST_B(0.7f, 0.72f, 0.75f);		//물 위 옅은 연기
	const FPVector3 FIRE_A(1.0f, 0.55f, 0.1f), FIRE_B(0.6f, 0.08f, 0.02f);		//불 : 주황 → 빨강
	const FPVector3 BLACK_A(0.12f, 0.1f, 0.09f), BLACK_B(0.2f, 0.2f, 0.2f);		//배 검은 연기

	const int IMPACT_LAYERS = 2;	//표면마다 겹 수 (물 = 물기둥 + 연기, 배 = 불 + 검은 연기)
	const ImpactDesc IMPACT[(int)AmmoType::COUNT][(int)SurfaceType::COUNT][IMPACT_LAYERS] =
	{
		//[탄 종류][표면][겹] : 순서 = AmmoType × SurfaceType. 빠진 칸 = 0 = 아무것도 안 함
		//{ { 개수, 최소크기, 최대크기, 최소수명, 최대수명, 시작색, 끝색, 중력, 바람, (진하기) }, 위로튐, 옆퍼짐 }
		/*AmmoType - Round*/
		{
			/*Ground*/ { { { 5, 0.4f, 0.8f, 1.2f, 1.8f, DUST_A, DUST_B, 4.0f, 0.5f },			3.0f, 1.5f }, {} },
			/*Water*/  { { { 8, 0.5f, 0.9f, 1.0f, 1.4f, WATER_A, WATER_B, 9.8f, 0.1f, 0.6f },	10.0f, 0.6f },	//물기둥 : 위로 빠르게 솟고 떨어짐
			{ {  3, 0.6f, 1.0f, 1.8f, 2.6f, MIST_A, MIST_B, 0.0f, 0.6f, 0.25f },		1.5f, 0.8f } },	//옅은 연기
			/*Air*/    { {}, {} },
			/*Ship*/   { { {  4, 0.4f, 0.7f, 0.5f, 0.9f, FIRE_A, FIRE_B, 0.0f, 0.2f, 0.9f },		2.0f, 1.2f },		//불
						 { { 10, 0.7f, 1.2f, 3.0f, 4.5f, BLACK_A, BLACK_B, 0.0f, 0.8f, 0.6f },		1.2f, 0.8f } },	//검은 연기 (오래 남음)
			},
	};

	//맞은 배에 붙은 불 : 초당 뿜는 수 × 모양 (불 = 짧고 진함, 연기 = 길고 검음)
	const float BURN_FIRE_RATE = 14.0f, BURN_SMOKE_RATE = 4.0f;		//초당 퍼프 수
	const SmokeDesc BURN_FIRE = { 1, 0.5f, 0.9f, 0.4f, 0.7f, FIRE_A, FIRE_B, 0.0f, 0.3f, 0.9f };
	const SmokeDesc BURN_SMOKE = { 1, 0.8f, 1.4f, 2.5f, 3.5f, BLACK_A, BLACK_B, 0.0f, 0.8f, 0.5f };

	//가라앉는 배 연기 : 불 없이 굵고 오래 가는 검은 연기 (한 자리에서 초당 SINK_SMOKE_RATE 개)
	const float SINK_SMOKE_RATE = 6.0f;
	const SmokeDesc SINK_SMOKE = { 1, 1.2f, 2.2f, 3.5f, 5.0f, BLACK_A, BLACK_B, 0.0f, 0.8f, 0.55f };

	//초당 Rate 개를 이번 프레임에 몇 개 : 소수점 아래는 확률로 (느린 프레임에도 평균이 맞게)
	int EmitCount(float Rate, float DeltaTime)
	{
		float n = Rate * DeltaTime;
		int c = (int)n;
		return c + (Rand(0.0f, 1.0f) < n - c ? 1 : 0);
	}

	//꼬리부 : [탄 종류] 순서 = AmmoType. Count = 한 칸(TrailStep)마다 뿜는 수, 0 = 꼬리 없음
	const FPVector3 TRAIL_A(0.7f, 0.5f, 0.1f), TRAIL_B(0.6f, 0.6f, 0.6f);	//TRAIL_A(1.0f, 0.15f, 0.05f), TRAIL_B(0.5f, 0.08f, 0.04f);	//빨강 → 어두운 빨강
	const SmokeDesc TRAIL[(int)AmmoType::COUNT] =
	{
		{ 1, 0.25f, 0.35f, 0.4f, 0.6f, TRAIL_A, TRAIL_B, 0.0f, 0.3f },	//Round
	};
}

void CannonFireEffectSystem::Initialize()
{
	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	//Smoke / MuzzleFront / MuzzleSide : System 당 하나씩만 생성해 모든 Puff/Flash가 공유한다.
	SmokeMaterial = AssetManager->MakeMaterial("FX_Smoke_Material");
	MuzzleFrontMaterial = AssetManager->MakeMaterial("FX_MuzzleFront_Material");
	MuzzleSideMaterial = AssetManager->MakeMaterial("FX_MuzzleSide_Material");
	MuzzleGlowMaterial = AssetManager->MakeMaterial("FX_MuzzleGlow_Material");
}

void CannonFireEffectSystem::Fire(const FPVector3& Pos, const FPVector3& Dir)
{
	//섬광 : 빈 칸 (없으면 가장 오래된 칸) 에 자리 · 방향 기억
	Flash* f = &Flashes[0];
	for (Flash& c : Flashes)
		if (c.Glow < f->Glow) f = &c;
	f->T = MUZZLE_TIME;
	f->Glow = GLOW_TIME;
	f->bDrawn = false;
	f->Pos = Pos;
	f->Dir = Dir;
	f->Rot = Rand(0, 2 * PI);

	for (int i = 0; i < MUZZLE_SMOKE.Count; i++)
	{
		Puff* p = EmitSmoke(Pos + Dir * Rand(0.0f, 0.5f), MUZZLE_SMOKE);
		p->Vel = Dir * Rand(1.5f, 5.0f) + FPVector3(Rand(-0.4f, 0.4f), Rand(0.2f, 0.8f), Rand(-0.4f, 0.4f));
	}
}

void CannonFireEffectSystem::Impact(AmmoType Ammo, SurfaceType Surface, const FPVector3& Pos)
{
	for (const ImpactDesc& d : IMPACT[(int)Ammo][(int)Surface])
	{
		for (int i = 0; i < d.Smoke.Count; i++)
		{
			Puff* p = EmitSmoke(Pos, d.Smoke);
			p->Vel = FPVector3(Rand(-d.Spread, d.Spread), Rand(0.5f, 1.0f) * d.Up, Rand(-d.Spread, d.Spread));
		}
	}
}

void CannonFireEffectSystem::Burn(const FPVector3& Pos, float DeltaTime, float k)
{
	for (int i = EmitCount(BURN_FIRE_RATE * k, DeltaTime); i > 0; i--)
	{
		Puff* p = EmitSmoke(Pos, BURN_FIRE);
		p->Vel = FPVector3(Rand(-0.4f, 0.4f), Rand(1.5f, 3.0f), Rand(-0.4f, 0.4f));	//위로 날름
	}
	for (int i = EmitCount(BURN_SMOKE_RATE * k, DeltaTime); i > 0; i--)
	{
		Puff* p = EmitSmoke(Pos + FPVector3(0.0f, 0.5f, 0.0f), BURN_SMOKE);
		p->Vel = FPVector3(Rand(-0.3f, 0.3f), Rand(1.0f, 2.0f), Rand(-0.3f, 0.3f));
	}
}

void CannonFireEffectSystem::SinkSmoke(const FPVector3& Pos, float DeltaTime, float k)
{
	for (int i = EmitCount(SINK_SMOKE_RATE * k, DeltaTime); i > 0; i--)
	{
		Puff* p = EmitSmoke(Pos, SINK_SMOKE);
		p->Vel = FPVector3(Rand(-0.4f, 0.4f), Rand(1.2f, 2.5f), Rand(-0.4f, 0.4f));	//위로 피어오름
	}
}

void CannonFireEffectSystem::Trail(AmmoType Ammo, const FPVector3& Pos)
{
	const SmokeDesc& d = TRAIL[(int)Ammo];
	for (int i = 0; i < d.Count; i++)
	{
		Puff* p = EmitSmoke(Pos, d);
		p->Vel = FPVector3(Rand(-0.1f, 0.1f), Rand(0.0f, 0.2f), Rand(-0.1f, 0.1f));	//거의 제자리
	}
}

//빈 칸 → 없으면 가장 많이 사라진 퍼프 (수명 비율이 제일 큰 것 = 거의 투명) 를 뺏음 → 새 이펙트가 항상 보임
CannonFireEffectSystem::Puff* CannonFireEffectSystem::EmitSmoke(const FPVector3& Pos, const SmokeDesc& Desc)
{
	Puff* pick = &Smoke[0];
	float most = -1.0f;
	for (Puff& c : Smoke)
	{
		if (!c.bLive) { pick = &c; break; }
		float t = c.Age / c.Life;
		if (t > most) { most = t; pick = &c; }
	}

	Puff& p = *pick;
	p.Pos = Pos;
	p.Vel = FPVector3(0.0f, 0.0f, 0.0f);
	p.Age = 0;
	p.Life = Rand(Desc.LifeMin, Desc.LifeMax);
	p.Size = Rand(Desc.SizeMin, Desc.SizeMax);
	p.Rot = Rand(0, 2 * PI);			//저마다 다르게 돌려서 같은 그림 티 안 나게
	p.Spin = Rand(-0.5f, 0.5f);
	p.ColA = Desc.ColA;
	p.ColB = Desc.ColB;
	p.Gravity = Desc.Gravity;
	p.WindScale = Desc.WindScale;
	p.Alpha = Desc.Alpha;
	p.bLive = true;
	return &p;
}

//Simulation만 수행 : 위치 · 속도 · 수명 갱신. 렌더링 파라미터(크기/색) 계산은 CollectRenderData에서 한다.
void CannonFireEffectSystem::Update(float DeltaTime)
{
	float drag = (std::max)(1 - 1.5f * DeltaTime, 0.0f);		//v <- v x (1 - 1.5*dt) : 1초에 약 e^-1.5 ~= 22% 로

	for (Puff& p : Smoke)
	{
		if (!p.bLive) continue;
		p.Age += DeltaTime;
		if (p.Age > p.Life) { p.bLive = false; continue; }	//수명 끝 -> 빈 칸

		p.Pos = p.Pos + p.Vel * DeltaTime;
		p.Vel = p.Vel * drag;
		p.Vel = p.Vel + Wind * (p.WindScale * DeltaTime);	//바람 : 방향 · 세기는 Wind, 타는 정도는 퍼프마다
		p.Vel.y += 0.3f * DeltaTime;		//뜨거운 연기는 위로
		p.Vel.y -= p.Gravity * DeltaTime;	//흙 · 물보라는 떨어짐
		p.Rot += p.Spin * DeltaTime;
	}

	for (Flash& f : Flashes)
	{
		if (!f.bDrawn) continue;	//아직 한 번도 안 그림 → 줄이지 않음
		f.T = (std::max)(f.T - DeltaTime, 0.0f);
		f.Glow = (std::max)(f.Glow - DeltaTime, 0.0f);
	}
}

void CannonFireEffectSystem::CollectRenderData(FPEffectRenderList& RenderList)
{
	//발포 예고 빛 : 이번 프레임에 들어온 것만 그리고 비움
	if (MuzzleGlowMaterial != nullptr)
	{
		for (const ChargeGlow& c : Charges)
		{
			float g = c.k * c.k * CHARGE_STRENGTH;		//처음엔 거의 안 보이다가 쏘기 직전에 확
			float size = CHARGE_SIZE_MIN + (CHARGE_SIZE_MAX - CHARGE_SIZE_MIN) * c.k;
			FPEffectRenderData Data;
			Data.Position = c.Pos;
			Data.Axis = FPVector4(0.0f, 0.0f, 1.0f, 0.0f);
			Data.Size = FPVector4(size, size, 0.0f, 0.0f);
			Data.Color = FPVector4(CHARGE_COLOR.x * g, CHARGE_COLOR.y * g, CHARGE_COLOR.z * g, 1.0f);
			Data.Material = MuzzleGlowMaterial;
			RenderList.Submit(Data);
		}
	}
	Charges.clear();

	for (const Puff& p : Smoke)
	{
		if (!p.bLive) continue;

		float t = p.Age / p.Life;							//0 -> 1
		float size = p.Size * (1 + 5.5f * t);				//점점 퍼짐
		float a = (std::min)(t * 5, 1.0f) * (1 - t);		//빨리 나타나서 천천히 사라짐
		float k = (std::min)(t * 1.5f, 1.0f);				//시작색 -> 끝색
		FPVector3 c = p.ColA + (p.ColB - p.ColA) * k;

		FPEffectRenderData Data;
		Data.Position = p.Pos;
		Data.Axis = FPVector4(0.0f, 0.0f, 1.0f, 0.0f);					//보통 빌보드
		Data.Size = FPVector4(size, size, p.Rot, 0.0f);
		Data.Color = FPVector4(c.x, c.y, c.z, a * p.Alpha);
		Data.Material = SmokeMaterial;

		RenderList.Submit(Data);
	}

	for (Flash& f : Flashes)
	{
		if (f.Glow <= 0 && f.T <= 0) continue;
		f.bDrawn = true;

		//빛번짐 : 확 켜졌다 서서히 꺼짐
		if (f.Glow > 0 && MuzzleGlowMaterial != nullptr)
		{
			float g = f.Glow / GLOW_TIME * GLOW_STRENGTH;
			FPEffectRenderData GlowData;
			GlowData.Position = f.Pos + f.Dir * 0.5f;	//포구 조금 앞
			GlowData.Axis = FPVector4(0.0f, 0.0f, 1.0f, 0.0f);
			GlowData.Size = FPVector4(GLOW_SIZE, GLOW_SIZE, 0.0f, 0.0f);
			GlowData.Color = FPVector4(GLOW_COLOR.x * g, GLOW_COLOR.y * g, GLOW_COLOR.z * g, 1.0f);
			GlowData.Material = MuzzleGlowMaterial;
			RenderList.Submit(GlowData);
		}
		if (f.T <= 0) continue;

		float k = f.T / MUZZLE_TIME;			//1 -> 0 : 확 켜졌다 꺼짐 (더하기라 색 = 세기)
		FPVector4 Color = { k, k, k, 1.0f };

		//정면 별 : 보통 빌보드, 빛나며 조금 커짐
		float front = FRONT_SIZE * (1.5f - 0.5f * k);
		FPEffectRenderData FrontData;
		FrontData.Position = f.Pos;
		FrontData.Axis = FPVector4(0.0f, 0.0f, 1.0f, 0.0f);
		FrontData.Size = FPVector4(front, front, f.Rot, 0.0f);
		FrontData.Color = Color;
		FrontData.Material = MuzzleFrontMaterial;
		RenderList.Submit(FrontData);

		//옆 불꽃 : 늘인 빌보드, u 축 = 진행 방향. 판 가운데 = (총구 - 조금 뒤) + 반 길이
		FPVector3 Center = f.Pos + f.Dir * (SIDE_LEN * 0.5f - SIDE_BACK);
		FPEffectRenderData SideData;
		SideData.Position = Center;
		SideData.Axis = FPVector4(f.Dir.x, f.Dir.y, f.Dir.z, 1.0f);
		SideData.Size = FPVector4(SIDE_LEN, SIDE_WIDTH, 0.0f, 0.0f);
		SideData.Color = Color;
		SideData.Material = MuzzleSideMaterial;
		RenderList.Submit(SideData);
	}
}

void CannonFireEffectSystem::Reset()
{
	for (Puff& p : Smoke) p.bLive = false;
	for (Flash& f : Flashes) f.T = f.Glow = 0.0f;
	Charges.clear();
}