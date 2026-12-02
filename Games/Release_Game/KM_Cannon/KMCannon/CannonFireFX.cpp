#include "CannonFireFX.h"
#include "ForestPearlEngine/FPSceneComponent.h"
#include "ForestPearlEngine/FPStaticMeshComponent.h"
#include "ForestPearlEngine/FPPointLightComponent.h"
#include "ForestPearlEngine/FPMaterialInterface.h"
#include "ForestPearlEngine/FPAssetManager.h"
#include "ForestPearlEngine/FPGameInstance.h"
#include "ForestPearlEngine/FPGameTimer.h"
#include "ForestPearlEngine/FPWorld.h"
#include <cstdlib>
#include <iostream>

//보면서 조절할 값들 (Cena 값 그대로 시작)
namespace
{
	const float MUZZLE_TIME = 0.1f;		//총구 불꽃 보이는 시간 (초)
	const float FRONT_SIZE = 1.5f;		//정면 별 크기 (m)
	const float SIDE_LEN = 3.0f;		//옆 불꽃 길이 : 640×480 = 4 : 3
	const float SIDE_WIDTH = 2.25f;
	const float SIDE_BACK = 0.3f;		//옆 불꽃 왼쪽 꽃잎을 총구 뒤로 이만큼

	const float FLASH_TIME = 0.2f;		//섬광 빛 시간
	const float FLASH_POWER = 15.0f;		//1 넘게 = 순간 과다 노출
	const FPVector3 FLASH_COL(1.0f, 0.6f, 0.2f);

	const float SMOKE_ALPHA = 0.6f;		//연기 진하기

	const int   PRIO_SMOKE = 100;			//불투명 물체(0) 다 그린 뒤
	const int   PRIO_FLASH = 110;			//연기 위에 더하기

	const float LIGHT_FORWARD = 1.0f;		//빛 자리 : 총구에서 쏘는 방향으로 이만큼 앞 (선체 · 포신 안에 묻히지 않게)

	float Rand(float a, float b) { return a + (b - a) * (rand() / (float)RAND_MAX); }

	//발사부
	const float SIZE_A = 1.f, SIZE_B = 2.f;
	const float LIFE_A = 5.7f, LIFE_B = 10.6f;
	const FPVector3 SMOKE_A(0.7f, 0.5f, 0.1f), SMOKE_B(0.6f, 0.6f, 0.6f);		//포구 연기 : 주황(불씨) → 회색
	//발사 연기 : 포신 방향으로 확 뿜어졌다가 공기 저항으로 멈추고 위로 퍼짐
	const CannonFireFX::SmokeDesc MUZZLE_SMOKE = { 12, SIZE_A,SIZE_B, LIFE_A, LIFE_B, SMOKE_A, SMOKE_B, 0.0f, 1.0f };

	//착탄 : 퍼프 모양 + 튀는 방향 + 빛
	struct ImpactDesc
	{
		CannonFireFX::SmokeDesc Smoke;
		float Up, Spread;		//위로 튀는 속도, 옆으로 퍼지는 속도 (m/s)
		bool  bLight;			//섬광 빛 켤지
	};

	//착탄부
	const FPVector3 DUST_A(0.45f, 0.35f, 0.25f), DUST_B(0.55f, 0.50f, 0.45f);	//흙먼지
	const FPVector3 WATER_A(0.9f, 0.95f, 1.0f), WATER_B(0.8f, 0.85f, 0.9f);		//물보라
	const ImpactDesc IMPACT[(int)AmmoType::COUNT][(int)SurfaceType::COUNT] =
	{
		//[탄 종류][표면] : 순서 = AmmoType × SurfaceType. 빠진 칸 = 0 = 아무것도 안 함

		/*AmmoType - Round*/
		{
			   { { 10, 0.4f, 0.8f, 1.2f, 1.8f, DUST_A, DUST_B, 4.0f, 0.5f },		3.0f, 1.5f, false }		/*SurfaceType - Ground*/
			 , { { 12, 0.35f, 0.65f, 1.0f, 1.45f, WATER_A, WATER_B, 9.8f, 0.1f },	6.0f, 1.0f, false }	/*SurfaceType - Water*/
			 , {} /*Air*/
		},
	};

	//꼬리부
	const float TRAIL_SIZE_A = 0.25f, TRAIL_SIZE_B = 0.35f;	//퍼지며 ×6.5 까지 커짐 (UpdateSmoke 의 1 + 5.5t)
	const float TRAIL_LIFE_A = 0.4f, TRAIL_LIFE_B = 0.6f;		//간격을 좁힌 만큼 짧게 (풀 : 34발 × 20m/s × 0.6초 / 0.4m ≈ 1020)
	const FPVector3 TRAIL_A(1.0f, 0.15f, 0.05f), TRAIL_B(0.5f, 0.08f, 0.04f);	//빨강 → 어두운 빨강

	//[탄 종류] : 순서 = AmmoType. Count = 한 칸(TrailStep)마다 뿜는 수, 0 = 꼬리 없음
	const CannonFireFX::SmokeDesc TRAIL[(int)AmmoType::COUNT] =
	{
		{ 1, TRAIL_SIZE_A, TRAIL_SIZE_B, TRAIL_LIFE_A, TRAIL_LIFE_B, TRAIL_A, TRAIL_B, 0.0f, 0.3f },	//Round
	};
}

//판 1장 : Plane 메쉬 + 이펙트 머티리얼 (판마다 새 머티리얼 = 색 · 크기를 따로 바꿀 수 있게)
FPStaticMeshComponent* CannonFireFX::MakeQuad(const char* MaterialName, int Priority)
{
	FPStaticMeshComponent* Mesh = new FPStaticMeshComponent(this, "Plane_StaticMesh");
	Mesh->SetupAttachment(Root);

	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
	FPMaterialInterface* Material = AssetManager->MakeMaterial(MaterialName);
	if (Material != nullptr) Mesh->SetMaterial(Material);
	else std::cout << "[CannonFireFX] MakeMaterial failed : " << MaterialName << "\n";

	Mesh->SetPriority(Priority);
	Mesh->SetActive(false);
	return Mesh;
}

void CannonFireFX::Initialize()
{
	Root = new FPSceneComponent(this);
	SetRootComponent(Root);

	for (Puff& p : Smoke) p.Mesh = MakeQuad("FX_Smoke_Material", PRIO_SMOKE);
	for (Flash& f : Flashes)
	{
		f.Front = MakeQuad("FX_MuzzleFront_Material", PRIO_FLASH);
		f.Side = MakeQuad("FX_MuzzleSide_Material", PRIO_FLASH);
	}

	//섬광 빛 : 평소 꺼짐 (횃불과 같은 감쇠 1 / (0.1d + 0.1d²))
	FPVector4 Attenuation = { 0.0f, 0.1f, 0.1f, 1.0f };
	for (Light& l : Lights)
	{
		l.Comp = new FPPointLightComponent(this);
		l.Comp->SetupAttachment(Root);
		l.Comp->SetAttenuation(Attenuation);
		l.Comp->SetRange(100.0f);
		l.Comp->SetActive(false);
	}
}

void CannonFireFX::BeginPlay()
{
	//레벨 JSON 의 위치와 상관없이 월드 원점에 둠 → 자식 상대 위치 = 월드 위치
	SetActorLocation({ 0.0f, 0.0f, 0.0f });
	SetActorRotation({ 0.0f, 0.0f, 0.0f });
	SetActorScale3D({ 1.0f, 1.0f, 1.0f });
}

void CannonFireFX::Fire(const FPVector3& Pos, const FPVector3& Dir, bool bLight)
{
	//섬광 : 빈 칸 (없으면 가장 오래된 칸) 에 자리 · 방향 기억
	Flash* f = &Flashes[0];
	for (Flash& c : Flashes)
		if (c.T < f->T) f = &c;
	f->T = MUZZLE_TIME;
	f->Pos = Pos;
	f->Dir = Dir;
	f->Rot = Rand(0, 2 * PI);

	if (bLight) FlashLight(Pos + Dir * LIGHT_FORWARD);

	for (int i = 0; i < MUZZLE_SMOKE.Count; i++)
	{
		Puff* p = EmitSmoke(Pos + Dir * Rand(0.0f, 0.5f), MUZZLE_SMOKE);
		if (p == nullptr) return;
		p->Vel = Dir * Rand(1.5f, 5.0f) + FPVector3(Rand(-0.4f, 0.4f), Rand(0.2f, 0.8f), Rand(-0.4f, 0.4f));
	}
}

void CannonFireFX::Impact(AmmoType Ammo, SurfaceType Surface, const FPVector3& Pos)
{
	const ImpactDesc& d = IMPACT[(int)Ammo][(int)Surface];
	if (d.Smoke.Count == 0) return;

	if (d.bLight) FlashLight(Pos + FPVector3(0.0f, 0.5f, 0.0f));	//땅에 묻히지 않게 조금 위

	for (int i = 0; i < d.Smoke.Count; i++)
	{
		Puff* p = EmitSmoke(Pos, d.Smoke);
		if (p == nullptr) return;		//풀이 꽉 참 → 나머지는 버림
		p->Vel = FPVector3(Rand(-d.Spread, d.Spread), Rand(0.5f, 1.0f) * d.Up, Rand(-d.Spread, d.Spread));
	}
}

void CannonFireFX::Trail(AmmoType Ammo, const FPVector3& Pos)
{
	const SmokeDesc& d = TRAIL[(int)Ammo];
	for (int i = 0; i < d.Count; i++)
	{
		Puff* p = EmitSmoke(Pos, d);
		if (p == nullptr)
		{
			std::cout << "//풀이 꽉 참 → 이번 퍼프는 버림" << "\n";
			return;		//풀이 꽉 참 → 이번 퍼프는 버림
		}
		p->Vel = FPVector3(Rand(-0.1f, 0.1f), Rand(0.0f, 0.2f), Rand(-0.1f, 0.1f));	//거의 제자리
	}
}

void CannonFireFX::FlashLight(const FPVector3& Pos)
{
	Light* l = &Lights[0];
	for (Light& c : Lights)
		if (c.T < l->T) l = &c;
	l->T = FLASH_TIME;
	l->Comp->SetRelativeLocation(Pos);
	l->Comp->SetActive(true);
}

//새 퍼프 한 칸 : 모양은 Desc 대로, 속도는 부르는 쪽에서 (발사 = 포신 방향, 착탄 = 위로)
//빈 칸 → 없으면 가장 많이 사라진 퍼프 (수명 비율이 제일 큰 것 = 거의 투명) 를 뺏음 → 새 이펙트가 항상 보임
CannonFireFX::Puff* CannonFireFX::EmitSmoke(const FPVector3& Pos, const SmokeDesc& Desc)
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
	p.Rot = Rand(0, 2 * PI);	//저마다 다르게 돌려서 같은 그림 티 안 나게
	p.Spin = Rand(-0.5f, 0.5f);
	p.ColA = Desc.ColA;
	p.ColB = Desc.ColB;
	p.Gravity = Desc.Gravity;
	p.WindScale = Desc.WindScale;
	p.bLive = true;
	p.Mesh->SetActive(true);
	return &p;
}

// ponytail: 연기끼리 먼 것부터 정렬 안 함 (우선순위 고정) → 겹친 퍼프 순서가 가끔 뒤바뀌어 보임.
//           티 나면 카메라 거리로 SetPriority 를 매 프레임 다시 주면 됨
void CannonFireFX::UpdateSmoke(float dTime)
{
	float drag = (std::max)(1 - 1.5f * dTime, 0.0f);		//v ← v × (1 − 1.5·dt) : 1초에 약 e⁻¹·⁵ ≈ 22% 로

	for (Puff& p : Smoke)
	{
		if (!p.bLive) continue;
		p.Age += dTime;
		if (p.Age > p.Life) { p.bLive = false;  p.Mesh->SetActive(false);  continue; }	//수명 끝 → 빈 칸

		p.Pos = p.Pos + p.Vel * dTime;
		p.Vel = p.Vel * drag;
		p.Vel = p.Vel + Wind * (p.WindScale * dTime);	//바람 : 방향 · 세기는 Wind, 타는 정도는 퍼프마다
		p.Vel.y += 0.3f * dTime;		//뜨거운 연기는 위로
		p.Vel.y -= p.Gravity * dTime;	//흙 · 물보라는 떨어짐
		p.Rot += p.Spin * dTime;

		float t = p.Age / p.Life;							//0 → 1
		float size = p.Size * (1 + 5.5f * t);				//점점 퍼짐
		float a = (std::min)(t * 5, 1.0f) * (1 - t);		//빨리 나타나서 천천히 사라짐
		float k = (std::min)(t * 1.5f, 1.0f);				//시작색 → 끝색 (포구 연기 = 주황 → 회색)
		FPVector3 c = p.ColA + (p.ColB - p.ColA) * k;
		FPVector4 Color = { c.x, c.y, c.z, a * SMOKE_ALPHA };
		FPVector4 Size = { size, size, p.Rot, 0.0f };

		p.Mesh->SetRelativeLocation(p.Pos);
		p.Mesh->GetMaterial().SetParameter(FPShaderType::VS, "FXVertexCB", "Size", Size);
		p.Mesh->GetMaterial().SetParameter(FPShaderType::PS, "FXPixelCB", "Color", Color);
	}
}

void CannonFireFX::UpdateMuzzle(float dTime)
{
	//★ 빛 · 섬광 모두 "이번 프레임 값으로 그리고 → 그 뒤에 시간 깎기"
	//   먼저 깎으면 한 프레임이 지속 시간보다 길 때 (연기 많아 느려질 때) 쏜 프레임에 바로 0 → 한 번도 안 그려짐

	//빛 : 남은 시간 비율만큼 세기 (power → 0), 다 되면 끔
	for (Light& l : Lights)
	{
		if (l.T <= 0) { l.Comp->SetActive(false); continue; }		//지난 프레임에 다 됨 → 끔
		float k = l.T / FLASH_TIME * FLASH_POWER;
		FPVector4 LightColor = { FLASH_COL.x * k, FLASH_COL.y * k, FLASH_COL.z * k, 1.0f };
		l.Comp->SetLightColor(LightColor);
		l.T -= dTime;
	}

	for (Flash& f : Flashes)
	{
		bool bOn = f.T > 0;			//깎기 전 값 : 쏜 프레임엔 반드시 그림
		f.Front->SetActive(bOn);
		f.Side->SetActive(bOn);
		if (!bOn) continue;

		float k = f.T / MUZZLE_TIME;			//1 → 0 : 확 켜졌다 꺼짐 (더하기라 색 = 세기)
		FPVector4 Color = { k, k, k, 1.0f };

		//정면 별 : 보통 빌보드, 빛나며 조금 커짐
		float front = FRONT_SIZE * (1.5f - 0.5f * k);
		FPVector4 FrontSize = { front, front, f.Rot, 0.0f };
		f.Front->SetRelativeLocation(f.Pos);
		f.Front->GetMaterial().SetParameter(FPShaderType::VS, "FXVertexCB", "Size", FrontSize);
		f.Front->GetMaterial().SetParameter(FPShaderType::PS, "FXPixelCB", "Color", Color);

		//옆 불꽃 : 늘인 빌보드, u 축 = 진행 방향. 판 가운데 = (총구 − 조금 뒤) + 반 길이
		FPVector3 Center = f.Pos + f.Dir * (SIDE_LEN * 0.5f - SIDE_BACK);
		FPVector4 Axis = { f.Dir.x, f.Dir.y, f.Dir.z, 1.0f };
		FPVector4 SideSize = { SIDE_LEN, SIDE_WIDTH, 0.0f, 0.0f };
		f.Side->SetRelativeLocation(Center);
		f.Side->GetMaterial().SetParameter(FPShaderType::VS, "FXVertexCB", "Axis", Axis);
		f.Side->GetMaterial().SetParameter(FPShaderType::VS, "FXVertexCB", "Size", SideSize);
		f.Side->GetMaterial().SetParameter(FPShaderType::PS, "FXPixelCB", "Color", Color);

		f.T = (std::max)(f.T - dTime, 0.0f);	//그린 뒤에 깎음
	}
}

void CannonFireFX::Tick()
{
	float dTime = GetWorld()->GetGameTimer()->DeltaTime();
	UpdateSmoke(dTime);
	UpdateMuzzle(dTime);

	__super::Tick();		//위치를 바꾼 뒤 : 루트 → 자식 행렬 계산
}