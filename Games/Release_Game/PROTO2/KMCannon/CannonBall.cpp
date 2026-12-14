#include "CannonBall.h"
#include "CannonFireFX.h"
#include "ShipModel.h"
#include "KMGameMode.h"
#include "../Ship.h"
#include "ForestPearlEngine/Utility/FPGameplayStatics.h"

#include "ForestPearlEngine/FPSceneComponent.h"
#include "ForestPearlEngine/FPStaticMeshComponent.h"
#include "ForestPearlEngine/FPMaterialInterface.h"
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
		float StraightRange;	//직선탄 사거리 (m) : 화면 중심 모드에서 이보다 가까우면 직선, 멀면 포트리스 방식. 넘게 날아가면 사라짐
		float StraightSpeed;	//직선탄 속도 (m/s) : 클수록 빨리 맞음 (도착 시간 = 거리 ÷ 이 값)
	};

	//AmmoType 순서 그대로
	const AmmoDesc AMMO[] =
	{
		{ 20.0f, 0.15f, { 0.08f, 0.08f, 0.08f, 1.0f }, 0.4f, 60.0f, 60.0f },	//Round : 철구 (거무스름한 쇠)
		//{ 18.0f, 0.12f, { 0.15f, 0.12f, 0.10f, 1.0f }, 1.0f },	//Chain : 사슬탄 (느림)
		//{ 22.0f, 0.06f, { 0.30f, 0.30f, 0.32f, 1.0f }, 1.0f },	//Grape : 산탄 (작고 빠름)
		//{ 16.0f, 0.18f, { 0.20f, 0.05f, 0.02f, 1.0f }, 1.0f },	//Shell : 작렬탄 (크고 붉음)
	};
	static_assert(sizeof(AMMO) / sizeof(AMMO[0]) == (int)AmmoType::COUNT, "AMMO 표 줄 수 = AmmoType 개수");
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
float CannonBall::GetStraightRange(AmmoType Type) { return AMMO[(int)Type].StraightRange; }

float CannonBall::GetStraightSpeed(AmmoType Type) { return AMMO[(int)Type].StraightSpeed; }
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

void CannonBall::Launch(const FPVector3& Pos, const FPVector3& Dir, ETeam Team, AmmoType Type, bool bStraight)
{
	const AmmoDesc& A = AMMO[(int)Type];

	for (Ball& b : Balls)
	{
		if (b.bLive) continue;
		b.Type = Type;
		b.Team = Team;
		b.Pos = Pos + Dir * A.Radius;		//포구 안쪽에서 생기지 않게 반지름만큼 앞
		b.Vel = Dir * (bStraight ? A.StraightSpeed : A.Speed);
		b.Age = 0;
		b.bStraight = bStraight;
		b.TrailDist = 0;
		b.bLive = true;

		b.Mesh->SetRelativeScale3D({ A.Radius, A.Radius, A.Radius });
		if (b.Material != nullptr)
		{
			b.Material->SetParameter(FPShaderType::PS, "MaterialConstBuffer", "Material.BaseColor", A.Color);
			b.Material->SetParameter(FPShaderType::PS, "MaterialConstBuffer", "Material.Diffuse", A.Color);
		}
		b.Mesh->SetRelativeLocation(b.Pos);
		b.Mesh->SetActive(true);
		return;
	}
}

void CannonBall::Tick()
{
	float dTime = GetWorld()->GetGameTimer()->DeltaTime();

	for (Ball& b : Balls)
	{
		if (!b.bLive) continue;

		b.Age += dTime;
		if (!b.bStraight) b.Vel.y -= GRAVITY * dTime;	//직선탄 = 중력 없음
		b.Pos = b.Pos + b.Vel * dTime;

		//배에 맞음 : 물 · 땅보다 먼저 봄 (배는 수면 위에 떠 있음)
		if (ShipModel* HitShip = FindHitShip(b))
		{
			//플레이어 배가 맞음 : 흔들림 + 날아온 방향 표시 (날아온 쪽 = 속도 반대)
			if (HitShip->GetTeam() == ETeam::Player)
			{
				Ship* Player = static_cast<Ship*>(FPGameplayStatics::GetActorOfClass(GetWorld(), "Ship"));
				if (Player != nullptr) Player->OnHitBy(b.Vel * -1.0f);
			}
			if (FireFX != nullptr) FireFX->Impact(b.Type, SurfaceType::Ship, b.Pos);
			HitShip->OnHit(b.Pos);	//맞은 자리에 불
			KMGameMode* Mode = dynamic_cast<KMGameMode*>(GetWorld()->GetAuthGameMode());
			if (Mode != nullptr) Mode->OnHit(b.Team, false);
			b.bLive = false;
			b.Mesh->SetActive(false);
			continue;
		}

		float r = AMMO[(int)b.Type].Radius;
		bool bGround = b.Pos.y - r <= GROUND_Y;
		bool bWater = b.Pos.y - r <= WATER_Y;
		const AmmoDesc& A = AMMO[(int)b.Type];
		float Life = b.bStraight ? A.StraightRange / A.StraightSpeed : LIFE;	//직선탄 = 사거리만큼 날면 끝 (Air = 이펙트 없음)
		if (bGround || bWater || b.Age > Life)	//사라짐 : 어디서 사라졌나 → 착탄 이펙트
		{
			SurfaceType s = SurfaceType::Air;
			if (bGround && bWater) s = WATER_Y >= GROUND_Y ? SurfaceType::Water : SurfaceType::Ground;	//둘 다 = 더 높은 쪽에 먼저 닿음
			else if (bWater) s = SurfaceType::Water;
			else if (bGround) s = SurfaceType::Ground;

			FPVector3 Hit = b.Pos;
			if (s == SurfaceType::Ground) Hit.y = GROUND_Y;	//표면 높이에 딱 붙여서
			if (s == SurfaceType::Water) Hit.y = WATER_Y;
			if (FireFX != nullptr) FireFX->Impact(b.Type, s, Hit);
			if (s == SurfaceType::Water)
				for (ShipModel* Near : Ships) Near->OnSplash(Hit);	//근처 배 = 파도에 흔들림

			b.bLive = false;
			b.Mesh->SetActive(false);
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
	}

	__super::Tick();		//위치를 바꾼 뒤 : 루트 → 자식 행렬 계산
}