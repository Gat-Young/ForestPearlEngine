#include "CannonBall.h"
#include "HitIndicator.h"
#include "../AOcean.h"
#include "ForestPearlEngine/FPOceanMaterial.h"
#include "KMSound.h"
#include "CannonFireFX.h"
#include "ShipModel.h"
#include "KMGameMode.h"
#include "../Ship.h"
#include "ForestPearlEngine/Utility/FPGameplayStatics.h"

#include "ForestPearlEngine/FPSceneComponent.h"
#include "ForestPearlEngine/FPStaticMeshComponent.h"
#include "ForestPearlEngine/FPRibbonMeshComponent.h"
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

	float WATER_Y = 0.0f;		//물 높이 (레벨의 AOcean y) : 땅보다 높아 먼저 닿음 → 물보라
	const float LIFE = 10.0f;		//땅에 안 닿아도 이 시간 지나면 회수 (초)

	struct AmmoDesc
	{
		float Radius;		//충돌 반경 (m)
		FPVector4 Color;
		float TrailStep;	//꼬리 퍼프 간격 (m), 0 = 꼬리 없음 (모양은 CannonFireFX.cpp 의 TRAIL 표)
	};

	//AmmoType 순서 그대로
	const AmmoDesc AMMO[] =
	{
		{ 0.15f, { 0.08f, 0.08f, 0.08f, 1.0f }, 0.4f },	//Round : 철구 (거무스름한 쇠)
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

		b.FlameRibbon = new FPRibbonMeshComponent(this, "CannonFlightRibbonMaterial");
		b.FlameRibbon->SetupAttachment(Root);
		b.FlameRibbon->SetGravity({ 0.0f, -GRAVITY, 0.0f });
		b.FlameRibbon->SetColor({ 1.0f, 0.45f, 0.10f, 1.0f });	//불꽃 색 : 붉은 기를 줄여 주황에 가깝게
	}
}

void CannonBall::BeginPlay()
{
	auto* Ocean = AOcean::FindOceanMaterial(GetWorld());
	WATER_Y = Ocean ? Ocean->GetSurfaceReference().SurfaceLevel : 0.0f;
	Marks = static_cast<HitIndicator*>(FPGameplayStatics::GetActorOfClass(GetWorld(), "HitIndicator"));
	//레벨 JSON 의 위치와 상관없이 월드 원점에 둠 → 자식 상대 위치 = 월드 위치
	SetActorLocation({ 0.0f, 0.0f, 0.0f });
	SetActorRotation({ 0.0f, 0.0f, 0.0f });
	SetActorScale3D({ 1.0f, 1.0f, 1.0f });

	FireFX = static_cast<CannonFireFX*>(FPGameplayStatics::GetActorOfClass(GetWorld(), "CannonFireFX"));
	Sound = static_cast<KMSound*>(FPGameplayStatics::GetActorOfClass(GetWorld(), "KMSound"));

}

//모델은 주인의 BeginPlay 에서 만들어지므로(CannonBall 의 BeginPlay 보다 늦을 수 있음) 프레임마다 처음 쓸 때 모음
void CannonBall::EnsureShips()
{
	float Now = GetWorld()->GetGameTimer()->TotalTime();
	if (Now == ShipsStamp) return;
	ShipsStamp = Now;
	Ships.clear();
	ShipModel::GetAll(GetWorld(), Ships);
}

FPVector3 CannonBall::Position(const FPVector3& Start, const FPVector3& Velocity, float Time)
{
	return Start + Velocity * Time + FPVector3(0, -0.5f * GRAVITY * Time * Time, 0);
}

ShipModel* CannonBall::Sweep(const std::vector<ShipModel*>& Models, ETeam Team, const FPVector3& From,
	const FPVector3& To, float& Fraction, EShipHitFace& Face)
{
	ShipModel* Hit = nullptr;
	Fraction = 1;
	Face = EShipHitFace::Unknown;
	for (auto* Model : Models)
	{
		if (!Model->IsCombatTarget() || Model->GetTeam() == Team) continue;
		FShipHitResult Result;
		if (!Model->SweepHitTest(From, To, AMMO[0].Radius, Result) || Result.HitT > Fraction) continue;
		Hit = Model;
		Fraction = Result.HitT;
		Face = Result.Face;
	}
	return Hit;
}

float CannonBall::GetGravity() { return GRAVITY; }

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

bool CannonBall::CanReach(const FPVector3& Pos, const FPVector3& Aim, float V)
{
	const float G = GRAVITY;
	FPVector3 H = Aim - Pos;	H.y = 0;
	float X = H.Length(), Y = Aim.y - Pos.y;
	return V * V * V * V - G * (G * X * X + 2.0f * Y * V * V) >= 0.0f;	//ArcDir 의 판별식 : 음수 = 가장 높은 각(45°) 으로도 못 닿음
}

FPVector3 CannonBall::ArcDir(const FPVector3& Pos, const FPVector3& Aim, float V)
{
	const float G = GRAVITY;
	FPVector3 H = Aim - Pos;	H.y = 0;
	float X = H.Length(), Y = Aim.y - Pos.y;
	if (X < 0.001f) return FPVector3(0, 1, 0);
	float Disc = V * V * V * V - G * (G * X * X + 2.0f * Y * V * V);
	if (Disc < 0) return {};
	float Ang = atanf((V * V - sqrtf(Disc)) / (G * X));
	return H * (cosf(Ang) / X) + FPVector3(0, sinf(Ang), 0);
}

bool CannonBall::Launch(const FPVector3& Pos, const FPVector3& Dir, ETeam Team, const FShipCannonConfig& Config, unsigned Mark, AmmoType Type)
{
	if (Config.ProjectileSpeed <= 0 || Config.MaxRange <= 0 || Dir.Length() < 0.001f) return false;
	FPVector3 Velocity = Dir * Config.ProjectileSpeed;
	FPVector3 Spot;
	float Time = 0;
	float Limit = (std::min)(LIFE, Config.MaxRange / (std::max)(0.001f, FPVector3(Velocity.x, 0, Velocity.z).Length()));
	bool Water = Landing(Pos, Velocity, Spot, Time) && Time <= Limit + 0.00001f;
	if (Pos.y < WATER_Y || (Pos.y == WATER_Y && Velocity.y <= 0) || (Mark && !Water)) return false;
	const AmmoDesc& A = AMMO[(int)Type];

	for (Ball& b : Balls)
	{
		if (b.bLive) continue;
		b.Type = Type;
		b.Team = Team;
		b.Start = b.Pos = Pos;
		b.InitialVelocity = b.Vel = Velocity;
		b.Config = Config;
		b.bWater = Water;
		b.Duration = Water ? (std::min)(Time, Limit) : Limit;
		b.Mark = Mark;
		if (Marks && b.Mark)
		{
			Marks->Retain(b.Mark);
			Marks->UpdateMark(b.Mark, 0, true);
		}
		b.Age = 0;
		b.TrailDist = 0;
		b.bLive = true;

		const float VisualScale = A.Radius * 2.0f;
		b.Mesh->SetRelativeScale3D({ VisualScale, VisualScale, VisualScale });
		if (b.Material != nullptr)
		{
			b.Material->SetParameter(FPShaderType::PS, "MaterialConstBuffer", "Material.BaseColor", A.Color);
			b.Material->SetParameter(FPShaderType::PS, "MaterialConstBuffer", "Material.Diffuse", A.Color);
		}
		b.Mesh->SetRelativeLocation(b.Pos);
		b.Mesh->SetActive(true);
		b.Whoosh = (Team == ETeam::Enemy && Sound != nullptr) ? Sound->StartWhoosh(b.Pos) : -1;
		return true;
	}
	return false;
}

void CannonBall::Impact(AmmoType Type, ETeam Team, const FPVector3& Pos, const FPVector3& Dir, ShipModel* HitShip, SurfaceType Surface, float Damage, EShipHitFace Face)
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
		KMGameMode* Mode = dynamic_cast<KMGameMode*>(GetWorld()->GetAuthGameMode());
		if (Mode != nullptr)
		{
			Mode->OnHit(Team, false);
			Mode->ApplyHitDamage(HitShip, Damage * HitShip->GetDamageMultiplier(Face));	//맞은 배 체력 깎기
		}
		return;
	}
	if (FireFX != nullptr) FireFX->Impact(Type, Surface, Pos);
	if (Surface == SurfaceType::Water)
	{
		EnsureShips();
		for (ShipModel* Near : Ships) Near->OnSplash(Pos);	//근처 배 = 파도에 흔들림
		if (Sound != nullptr && Team == ETeam::Enemy) Sound->PlaySplash(Pos);	//적 포탄만 퐁당
	}
}

void CannonBall::Kill(Ball& b)
{
	if (Marks) Marks->Release(b.Mark);
	b.Mark = 0;
	b.bLive = false;
	b.Mesh->SetActive(false);
	b.FlameRibbon->SetActive(false);
	if (b.Whoosh >= 0) Sound->StopWhoosh(b.Whoosh);
	b.Whoosh = -1;
}

void CannonBall::KillAll()
{
	for (Ball& b : Balls)
		if (b.bLive) Kill(b);
}

void CannonBall::UpdateFlightRibbons()
{
	const auto* Mode = dynamic_cast<KMGameMode*>(GetWorld()->GetAuthGameMode());
	const Ship* Player = Mode ? Mode->GetPlayer() : nullptr;
	for (Ball& b : Balls)
	{
		if (!b.bLive || b.Age <= 0.0f) continue;
		const float Speed = b.Vel.Length();
		if (Speed <= 0.001f)
		{
			b.FlameRibbon->SetActive(false);
			continue;
		}

		//현재 위치에서 시간을 거꾸로 따라간다. 중력 가속도는 역시간에서도 동일하다.
		constexpr float TailLength = 7.5f;
		const float Duration = (std::min)(b.Age, TailLength / Speed);
		const FPVector3 Back = b.Vel * -1.0f;
		const FPVector3 View = Player && Player->GetPlayerCamera()
			? Player->GetCameraLocation() - b.Pos : FPVector3(0.0f, 1.0f, 0.0f);
		FPVector3 Side = Cross(b.Vel, View);
		if (Side.Length() < 0.001f) Side = Cross(b.Vel, FPVector3(0.0f, 1.0f, 0.0f));
		if (Side.Length() < 0.001f) Side = Cross(b.Vel, FPVector3(1.0f, 0.0f, 0.0f));
		Side = Side.Normalize();
		const FPVector3 HeadOffset = Side * 0.50f;
		const FPVector3 Taper = Side * (0.45f / Duration);

		b.FlameRibbon->SetWorldLocation(Position(b.Start, b.InitialVelocity, b.Age - Duration * 0.5f));
		b.FlameRibbon->SetEdges({ b.Pos - HeadOffset, Back + Taper, Duration },
			{ b.Pos + HeadOffset, Back - Taper, Duration });
		b.FlameRibbon->SetActive(true);
	}
}

void CannonBall::Tick()
{
	float dTime = GetWorld()->GetGameTimer()->DeltaTime();
	if (dTime <= 0.0f)
	{
		UpdateFlightRibbons();
		return;
	}

	for (Ball& b : Balls)
	{
		if (!b.bLive) continue;

		EnsureShips();
		float End = (std::min)(b.Duration, b.Age + dTime);
		while (b.Age < End)
		{
			float Next = (std::min)(End, b.Age + 1.0f / 60);
			FPVector3 P = Position(b.Start, b.InitialVelocity, Next);
			float Fraction;
			EShipHitFace Face;
			auto* Hit = Sweep(Ships, b.Team, b.Pos, P, Fraction, Face);
			b.Pos = b.Pos + (P - b.Pos) * Fraction;
			b.Age = Hit ? b.Age + (Next - b.Age) * Fraction : Next;
			b.Vel = b.InitialVelocity + FPVector3(0, -GRAVITY * b.Age, 0);
			if (Hit)
			{
				Impact(b.Type, b.Team, b.Pos, b.Vel, Hit, SurfaceType::Ship, b.Config.Damage, Face);
				Kill(b);
				break;
			}
		}
		if (!b.bLive) continue;
		if (b.Age >= b.Duration)
		{
			if (b.bWater) Impact(b.Type, b.Team, b.Pos, b.Vel, nullptr, SurfaceType::Water, 0, EShipHitFace::Unknown);
			Kill(b);
			continue;
		}
		if (Marks && b.Mark) Marks->UpdateMark(b.Mark, b.Age / b.Duration, true);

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

	UpdateFlightRibbons();
	__super::Tick();		//위치를 바꾼 뒤 : 루트 → 자식 행렬 계산
}