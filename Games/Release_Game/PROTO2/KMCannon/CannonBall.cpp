#include "CannonBall.h"
#include "KMSound.h"
#include "CannonFireFX.h"
#include "ShipModel.h"
#include "KMGameMode.h"
#include "EnemyShip.h"
#include "../Ship.h"
#include "ForestPearlEngine/Utility/FPGameplayStatics.h"

#include "ForestPearlEngine/FPSceneComponent.h"
#include "ForestPearlEngine/FPStaticMeshComponent.h"
#include "ForestPearlEngine/FPMaterialInterface.h"
#include <Windows.h>		//GetAsyncKeyState
#include "ForestPearlEngine/FPAssetManager.h"
#include "ForestPearlEngine/FPGameInstance.h"
#include "ForestPearlEngine/FPGameTimer.h"
#include "ForestPearlEngine/FPWorld.h"
#include <algorithm>
#include <iostream>

//보면서 조절할 값들
namespace
{
	const float GRAVITY = 9.8f;		//중력 (m/s²)
	const float GROUND_Y = -2.5f;	//땅 높이 : 지금 레벨엔 땅이 없음 → 수면(WATER_Y) 아래로 둬서 물에 먼저 닿게
	const float WATER_Y = 0.0f;		//물 높이 (레벨의 AWater y) : 땅보다 높아 먼저 닿음 → 물보라
	const float LIFE = 10.0f;		//땅에 안 닿아도 이 시간 지나면 회수 (초)

	struct AmmoDesc
	{
		float Speed;		//포구 속도 (m/s)
		float Radius;		//반지름 (m) : Sphere_StaticMesh 크기 1 기준으로 스케일
		FPVector4 Color;
		float TrailStep;	//꼬리 퍼프 간격 (m), 0 = 꼬리 없음 (모양은 CannonFireFX.cpp 의 TRAIL 표)
		float StraightRange;	//직선 사거리 (m) : 화면 중심 모드에서 이보다 가까우면 바로 맞힘 (히트스캔), 멀면 포트리스 방식
	};

	//{ 속도 (m/s, 사거리 ≈ 속도² / 9.8 → 30 = 약 92 m. Shift 조준 구슬 최대 거리도 따라감), 반지름 (m), 색 RGBA, 꼬리 간격 (m), 직선 사거리 (m) }
	//AmmoType 순서 그대로
	const AmmoDesc AMMO[] =
	{
		{ 30.0f, 0.15f, { 0.08f, 0.08f, 0.08f, 1.0f }, 0.4f, 500.0f },	//Round : 철구 (거무스름한 쇠)
		//{ 18.0f, 0.12f, { 0.15f, 0.12f, 0.10f, 1.0f }, 1.0f },	//Chain : 사슬탄 (느림)
		//{ 22.0f, 0.06f, { 0.30f, 0.30f, 0.32f, 1.0f }, 1.0f },	//Grape : 산탄 (작고 빠름)
		//{ 16.0f, 0.18f, { 0.20f, 0.05f, 0.02f, 1.0f }, 1.0f },	//Shell : 작렬탄 (크고 붉음)
	};
	static_assert(sizeof(AMMO) / sizeof(AMMO[0]) == (int)AmmoType::COUNT, "AMMO 표 줄 수 = AmmoType 개수");

	//보이는 크기 배율 (맞는 판정 · 물 닿는 반지름 · 이펙트 크기는 AMMO 의 Radius 그대로)
	const float PLAYER_BALL_SCALE = 2.0f;	//내 포탄
	const float ENEMY_BALL_SCALE = 2.0f;	//적 포탄
}

void CannonBall::Initialize()
{
	Root = new FPSceneComponent(this);
	SetRootComponent(Root);

	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	for (Ball& b : Balls)
	{
		b.Mesh = new FPStaticMeshComponent(this, "Sphere_StaticMesh");
		b.Mesh->SetupAttachment(Root);

		//엔진 DefaultMaterial 을 그대로 고치면 다른 물체도 같이 바뀜 → 포탄마다 새로 만들어 씀 (색 · 크기는 Launch 에서)
		b.Material = AssetManager->MakeMaterial("DefaultMaterial");
		if (b.Material != nullptr) b.Mesh->SetMaterial(b.Material);
		else std::cout << "[CannonBall] MakeMaterial failed : DefaultMaterial\n";

		b.Mesh->SetActive(false);
	}
}

void CannonBall::BeginPlay()
{
	//레벨 JSON 의 위치와 상관없이 월드 원점에 둠 → 자식 상대 위치 = 월드 위치
	SetActorLocation({ 0.0f, 0.0f, 0.0f });
	SetActorRotation({ 0.0f, 0.0f, 0.0f });
	SetActorScale3D({ 1.0f, 1.0f, 1.0f });

	FireFX = static_cast<CannonFireFX*>(FPGameplayStatics::GetActorOfClass(GetWorld(), "CannonFireFX"));
	Sound = static_cast<KMSound*>(FPGameplayStatics::GetActorOfClass(GetWorld(), "KMSound"));

	std::vector<FPActor*> Found;
	FPGameplayStatics::GetAllActorsOfClass(GetWorld(), "ShipModel", Found);
	Ships.clear();
	for (FPActor* a : Found) Ships.push_back(static_cast<ShipModel*>(a));
	std::cout << "[CannonBall] ships = " << Ships.size() << std::endl;
}

ShipModel* CannonBall::FindHitShip(const Ball& b)
{
	float r = AMMO[(int)b.Type].Radius;
	for (ShipModel* s : Ships)
	{
		if (s->GetTeam() == b.Team) continue;	//자기 편은 안 맞음
		if (s->HitTest(b.Pos, r)) return s;
	}
	return nullptr;
}

float CannonBall::GetSpeed(AmmoType Type) { return AMMO[(int)Type].Speed; }
float CannonBall::GetGravity() { return GRAVITY; }
float CannonBall::GetMaxRange(AmmoType Type) { float V = GetSpeed(Type); return V * V / GRAVITY * 0.98f; }
float CannonBall::GetStraightRange(AmmoType Type) { return AMMO[(int)Type].StraightRange; }
float CannonBall::GetWaterY() { return WATER_Y; }

//y(t) = Pos.y + Vel.y t − ½ G t² = 물 높이 → 큰 근 (떨어지는 쪽). 실제 포탄과 같은 값이라 실제 착탄 자리와 같음
bool CannonBall::Landing(const FPVector3& Pos, const FPVector3& Vel, FPVector3& OutPos, float& OutTime)
{
	float H = Pos.y - WATER_Y;
	float D = Vel.y * Vel.y + 2.0f * GRAVITY * H;
	if (D < 0) return false;
	OutTime = (Vel.y + sqrtf(D)) / GRAVITY;
	if (OutTime <= 0) return false;
	OutPos = FPVector3(Pos.x + Vel.x * OutTime, WATER_Y, Pos.z + Vel.z * OutTime);
	return true;
}

FPVector3 CannonBall::ArcDir(const FPVector3& Pos, const FPVector3& Aim)
{
	const float V = GetSpeed(), G = GRAVITY;
	FPVector3 H = Aim - Pos;	H.y = 0;
	float X = H.Length(), Y = Aim.y - Pos.y;
	if (X < 0.001f) return FPVector3(0, 1, 0);
	float Disc = V * V * V * V - G * (G * X * X + 2.0f * Y * V * V);
	float Ang = Disc < 0 ? 0.7854f : atanf((V * V - sqrtf(Disc)) / (G * X));
	return H * (cosf(Ang) / X) + FPVector3(0, sinf(Ang), 0);
}

void CannonBall::Launch(const FPVector3& Pos, const FPVector3& Dir, ETeam Team, AmmoType Type, ShipModel* Shooter)
{
	const AmmoDesc& A = AMMO[(int)Type];

	for (Ball& b : Balls)
	{
		if (b.bLive) continue;
		b.Type = Type;
		b.Team = Team;
		b.Pos = Pos + Dir * A.Radius;		//포구 안쪽에서 생기지 않게 반지름만큼 앞
		b.Vel = Dir * A.Speed;
		b.Age = 0;
		b.TrailDist = 0;
		b.bLive = true;
		b.bScare = Team == ETeam::Player && IsScareShot();
		b.Shooter = Shooter;

		float R = A.Radius * (Team == ETeam::Player ? PLAYER_BALL_SCALE : ENEMY_BALL_SCALE);	//보이는 크기만 (판정은 A.Radius)
		b.Mesh->SetRelativeScale3D({ R, R, R });
		if (b.Material != nullptr)
		{
			b.Material->SetParameter(FPShaderType::PS, "MaterialConstBuffer", "Material.BaseColor", A.Color);
			b.Material->SetParameter(FPShaderType::PS, "MaterialConstBuffer", "Material.Diffuse", A.Color);
		}
		b.Mesh->SetRelativeLocation(b.Pos);
		b.Mesh->SetActive(true);
		b.Whoosh = (Team == ETeam::Enemy && Sound != nullptr) ? Sound->StartWhoosh(b.Pos) : -1;	//적 일제사격 첫 발만 칸을 얻음
		return;
	}
}

bool CannonBall::IsScareShot()
{
	return (GetAsyncKeyState(VK_SHIFT) & 0x8000) != 0;
}

void CannonBall::Impact(AmmoType Type, ETeam Team, const FPVector3& Pos, const FPVector3& Dir, ShipModel* HitShip, SurfaceType Surface, bool bScare, ShipModel* Shooter)
{
	if (HitShip != nullptr)	//배에 맞음
	{
		//플레이어 배가 맞음 : 흔들림 + 날아온 방향 표시 (날아온 쪽 = 진행 방향 반대)
		if (HitShip->GetTeam() == ETeam::Player)
		{
			Ship* Player = static_cast<Ship*>(FPGameplayStatics::GetActorOfClass(GetWorld(), "Ship"));
			if (Player != nullptr) Player->OnHitBy(Dir * -1.0f);
		}
		if (FireFX != nullptr) FireFX->Impact(Type, SurfaceType::Ship, Pos);
		HitShip->OnHit(Pos);	//맞은 자리에 불
		if (HitShip->GetTeam() != ETeam::Player && bScare)	//적 배 + Shift 누른 채 쏜 포탄 : 몸통에 알림 (여러 발 맞으면 도망)
		{
			std::vector<FPActor*> All;
			FPGameplayStatics::GetAllActorsOfClass(GetWorld(), "EnemyShip", All);
			for (FPActor* a : All)
				if (static_cast<EnemyShip*>(a)->GetModel() == HitShip) { static_cast<EnemyShip*>(a)->OnHit(); break; }
		}
		KMGameMode* Mode = dynamic_cast<KMGameMode*>(GetWorld()->GetAuthGameMode());
		if (Mode != nullptr) Mode->OnHit(Team, false, HitShip, Shooter);
		return;
	}
	if (FireFX != nullptr) FireFX->Impact(Type, Surface, Pos);
	if (Surface == SurfaceType::Water)
	{
		for (ShipModel* Near : Ships) Near->OnSplash(Pos);	//근처 배 = 파도에 흔들림
		if (Sound != nullptr && Team == ETeam::Enemy) Sound->PlaySplash(Pos);	//적 포탄만 퐁당
	}
}

void CannonBall::Kill(Ball& b)
{
	b.bLive = false;
	b.Mesh->SetActive(false);
	if (b.Whoosh >= 0) Sound->StopWhoosh(b.Whoosh);
	b.Whoosh = -1;
}

void CannonBall::KillAll()
{
	for (Ball& b : Balls)
		if (b.bLive) Kill(b);
}

void CannonBall::Tick()
{
	float dTime = GetWorld()->GetGameTimer()->DeltaTime();

	for (Ball& b : Balls)
	{
		if (!b.bLive) continue;

		b.Age += dTime;
		b.Vel.y -= GRAVITY * dTime;
		b.Pos = b.Pos + b.Vel * dTime;

		//배에 맞음 : 물 · 땅보다 먼저 봄 (배는 수면 위에 떠 있음)
		if (ShipModel* HitShip = FindHitShip(b))
		{
			Impact(b.Type, b.Team, b.Pos, b.Vel, HitShip, SurfaceType::Water, b.bScare, b.Shooter);
			Kill(b);
			continue;
		}

		float r = AMMO[(int)b.Type].Radius;
		bool bGround = b.Pos.y - r <= GROUND_Y;
		bool bWater = b.Pos.y - r <= WATER_Y;
		if (bGround || bWater || b.Age > LIFE)	//사라짐 : 어디서 사라졌나 → 착탄 이펙트
		{
			SurfaceType s = SurfaceType::Air;
			if (bGround && bWater) s = WATER_Y >= GROUND_Y ? SurfaceType::Water : SurfaceType::Ground;	//둘 다 = 더 높은 쪽에 먼저 닿음
			else if (bWater) s = SurfaceType::Water;
			else if (bGround) s = SurfaceType::Ground;

			FPVector3 Hit = b.Pos;
			if (s == SurfaceType::Ground) Hit.y = GROUND_Y;	//표면 높이에 딱 붙여서
			if (s == SurfaceType::Water) Hit.y = WATER_Y;
			Impact(b.Type, b.Team, Hit, b.Vel, nullptr, s);
			Kill(b);
			continue;
		}

		//연기 꼬리 (적 포탄만 : 플레이어는 발사 연기로 충분) : 시간이 아니라 날아간 거리로 뿜음 → 프레임이 달라도 간격 일정
		float Step = AMMO[(int)b.Type].TrailStep;
		if (b.Team == ETeam::Enemy && Step > 0 && FireFX != nullptr)
		{
			float Speed = b.Vel.Length();
			b.TrailDist += Speed * dTime;
			FPVector3 Back = b.Vel * (-1.0f / (std::max)(Speed, 0.001f));	//날아온 쪽 (단위 벡터)
			while (b.TrailDist >= Step)		//한 프레임에 여러 칸 갔으면 지나온 길에 고루 놓음
			{
				b.TrailDist -= Step;
				FireFX->Trail(b.Type, b.Pos + Back * b.TrailDist);
			}
		}

		b.Mesh->SetRelativeLocation(b.Pos);
		if (b.Whoosh >= 0) Sound->MoveWhoosh(b.Whoosh, b.Pos);
	}

	__super::Tick();		//위치를 바꾼 뒤 : 루트 → 자식 행렬 계산
}