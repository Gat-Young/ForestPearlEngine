#include "CannonFireEffectSystem.h"
#include "ForestPearlEngine/FPEffectRenderList.h"
#include "ForestPearlEngine/FPMaterialInterface.h"
#include "ForestPearlEngine/FPAssetManager.h"
#include "ForestPearlEngine/FPGameInstance.h"
#include <cstdlib>
#include <algorithm>

//보면서 조절할 값들 (PROTO2 원본 CannonFireFX 값 기준)
namespace
{
	const float MUZZLE_TIME = 0.1f;		//총구 불꽃 보이는 시간 (초)
	const float FRONT_SIZE = 1.5f;		//정면 별 크기 (m)
	const float SIDE_LEN = 3.0f;		//옆 불꽃 길이 : 640x480 = 4 : 3
	const float SIDE_WIDTH = 2.25f;
	const float SIDE_BACK = 0.3f;		//옆 불꽃 왼쪽 꽃잎을 총구 뒤로 이만큼

	const int   SMOKE_BURST = 12;			//한 번 쏠 때 연기 수
	const float SMOKE_ALPHA = 0.6f;		//연기 진하기

	float Rand(float a, float b) { return a + (b - a) * (rand() / (float)RAND_MAX); }
}

void CannonFireEffectSystem::Initialize()
{
	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	//Smoke / MuzzleFront / MuzzleSide : System 당 하나씩만 생성해 모든 Puff/Flash가 공유한다.
	SmokeMaterial = AssetManager->MakeMaterial("FX_Smoke_Material");
	MuzzleFrontMaterial = AssetManager->MakeMaterial("FX_MuzzleFront_Material");
	MuzzleSideMaterial = AssetManager->MakeMaterial("FX_MuzzleSide_Material");
}

void CannonFireEffectSystem::Fire(const FPVector3& Pos, const FPVector3& Dir)
{
	//섬광 : 빈 칸 (없으면 가장 오래된 칸) 에 자리 · 방향 기억
	Flash* f = &Flashes[0];
	for (Flash& c : Flashes)
		if (c.T < f->T) f = &c;
	f->T = MUZZLE_TIME;
	f->Pos = Pos;
	f->Dir = Dir;
	f->Rot = Rand(0, 2 * PI);

	//연기 : 포신 방향으로 확 뿜어졌다가 공기 저항으로 멈추고 위로 퍼짐
	for (int i = 0; i < SMOKE_BURST; i++)
	{
		Puff* p = EmitSmoke(Pos + Dir * Rand(0.0f, 0.5f));
		if (p == nullptr) return;
		p->Vel = Dir * Rand(1.5f, 5.0f) + FPVector3(Rand(-0.4f, 0.4f), Rand(0.2f, 0.8f), Rand(-0.4f, 0.4f));
		p->Life = Rand(3.0f, 4.5f);
		p->Size = Rand(1.0f, 2.0f);
	}
}

CannonFireEffectSystem::Puff* CannonFireEffectSystem::EmitSmoke(const FPVector3& Pos)
{
	for (Puff& p : Smoke)
	{
		if (p.bLive) continue;
		p.Pos = Pos;
		p.Vel = FPVector3(Rand(-0.15f, 0.15f), Rand(0.8f, 1.2f), Rand(-0.15f, 0.15f));
		p.Age = 0;
		p.Life = Rand(3.5f, 5.5f);
		p.Size = Rand(0.4f, 0.6f);
		p.Rot = Rand(0, 2 * PI);			//저마다 다르게 돌려서 같은 그림 티 안 나게
		p.Spin = Rand(-0.5f, 0.5f);
		p.bLive = true;
		return &p;
	}
	return nullptr;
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
		p.Vel.x += 0.3f * DeltaTime;		//바람 : +X 로 조금씩 밀림
		p.Vel.y += 0.3f * DeltaTime;		//뜨거운 연기는 위로
		p.Rot += p.Spin * DeltaTime;
	}

	for (Flash& f : Flashes)
	{
		f.T = (std::max)(f.T - DeltaTime, 0.0f);
	}
}

void CannonFireEffectSystem::CollectRenderData(FPEffectRenderList& RenderList)
{
	for (const Puff& p : Smoke)
	{
		if (!p.bLive) continue;

		float t = p.Age / p.Life;							//0 -> 1
		float size = p.Size * (1 + 2.5f * t);				//점점 퍼짐
		float a = (std::min)(t * 5, 1.0f) * (1 - t);		//빨리 나타나서 천천히 사라짐
		float k = (std::min)(t * 1.5f, 1.0f);				//주황(불씨) -> 회색(연기)

		FPEffectRenderData Data;
		Data.Position = p.Pos;
		Data.Axis = FPVector4(0.0f, 0.0f, 1.0f, 0.0f);					//보통 빌보드
		Data.Size = FPVector4(size, size, p.Rot, 0.0f);
		Data.Color = FPVector4(1.0f + (0.6f - 1.0f) * k, 0.5f + (0.6f - 0.5f) * k, 0.1f + (0.6f - 0.1f) * k, a * SMOKE_ALPHA);
		Data.Material = SmokeMaterial;

		RenderList.Submit(Data);
	}

	for (const Flash& f : Flashes)
	{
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
	for (Flash& f : Flashes) f.T = 0.0f;
}
