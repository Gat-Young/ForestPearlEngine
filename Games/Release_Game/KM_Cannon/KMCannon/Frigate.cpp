#include "Frigate.h"
#include "ForestPearlEngine/FPSceneComponent.h"
#include "ForestPearlEngine/FPStaticMeshComponent.h"
#include "ForestPearlEngine/Utility/FPGameplayStatics.h"
#include "ForestPearlEngine/Utility/FPPathManager.h"
#include "ForestPearlEngine/Libraries/nlohmann/json.hpp"
#include "CannonFireFX.h"
#include "CannonBall.h"
#include "../Ship.h"
#include "ForestPearlEngine/FPGameTimer.h"
#include "ForestPearlEngine/FPWorld.h"
#include <fstream>
#include <iostream>
#include <string>

static const char* MUZZLE_FILE = "Model/KM/frigate/Cannon_Muzzles.json";
static const char* CAMERA_FILE = "Model/KM/frigate/Camera.json";	//이 배의 카메라 위치 (V + 숫자). 값은 배(Ship) 기준
static const FPVector3 MUZZLE_FORWARD(0.0f, 1.0f, 0.0f);	//포구 앞 = 엔진 로컬 +Y (Blender 로컬 +Z)
static const float FIRE_ARC = 0.707f;		//FireAt : cos 45°. 포신과 목표 방향(수평)이 이 안쪽이면 그 포는 쏨 (작게 = 넓게)

void Frigate::Initialize()
{
	Root = new FPSceneComponent(this);
	SetRootComponent(Root);

	for (int i = MESH_FIRST; i <= MESH_LAST; ++i)
	{
		FPStaticMeshComponent* Mesh = new FPStaticMeshComponent(this, "Object_" + std::to_string(i) + "_StaticMesh");
		Mesh->SetupAttachment(Root);
		Meshes.push_back(Mesh);
	}

	LoadMuzzles();
}

//Blender (Z 위, 오른손) → 엔진 (Y 위, 왼손) : y · z 를 바꿈
//  위치   (x, y, z)        → (x, z, y)
//  회전   (w, x, y, z)     → (w, -x, -z, -y)   축을 바꾸면 손 방향이 뒤집혀 회전 방향도 반대
//  "world" 값 = 배 모델 기준 (FBX 메쉬와 같은 공간). "local" 은 부모(Object_8.002) 기준이라 안 씀
void Frigate::LoadMuzzles()
{
	std::ifstream File(FPPathManager::Get().GetAssetPath(MUZZLE_FILE));
	if (!File)
	{
		std::cout << "[Frigate] muzzle file not found : " << MUZZLE_FILE << "\n";
		return;
	}

	nlohmann::json Json = nlohmann::json::parse(File, nullptr, false);
	if (Json.is_discarded() || !Json.contains("objects"))
	{
		std::cout << "[Frigate] muzzle file parse failed : " << MUZZLE_FILE << "\n";
		return;
	}

	for (const nlohmann::json& Object : Json["objects"])
	{
		const nlohmann::json& P = Object["world"]["position"];
		const nlohmann::json& Q = Object["world"]["rotation_quaternion"];	//w, x, y, z

		Muzzle M;
		M.Pos = { P[0].get<float>(), P[2].get<float>(), P[1].get<float>() };
		M.Rot.w = Q[0].get<float>();
		M.Rot.x = -Q[1].get<float>();
		M.Rot.y = -Q[3].get<float>();
		M.Rot.z = -Q[2].get<float>();
		Muzzles.push_back(M);
	}
}

//Camera.json 의 "Presets" 배열 → FCameraPreset 목록 (n 번째 = V+n, 인칭 상관없음)
static std::vector<FCameraPreset> ReadCameraPresets(const nlohmann::json& Json)
{
	std::vector<FCameraPreset> Out;
	if (!Json.contains("Presets")) return Out;

	for (const nlohmann::json& J : Json["Presets"])
	{
		const nlohmann::json& P = J["Pivot"];
		const nlohmann::json& R = J["Rotation"];
		Out.push_back({ J["ArmLength"].get<float>(),
			{ P[0].get<float>(), P[1].get<float>(), P[2].get<float>() },
			{ R[0].get<float>(), R[1].get<float>(), R[2].get<float>() } });
	}
	return Out;
}

void Frigate::BeginPlay()
{
	FireFX = static_cast<CannonFireFX*>(FPGameplayStatics::GetActorOfClass(GetWorld(), "CannonFireFX"));
	Balls = static_cast<CannonBall*>(FPGameplayStatics::GetActorOfClass(GetWorld(), "CannonBall"));

	//적 배 : 레벨 JSON 이름이 "Enemy" 로 시작 → 제자리에 둠 (Ship 에 안 붙고, 카메라 값도 안 넘기고, 플레이어 사격 키로 안 쏨)
	if (GetName().rfind("Enemy", 0) == 0)
	{
		MyTeam = ETeam::Enemy;
		AI = std::make_unique<EnemyAI>(this);
		return;
	}

	FPActor* ShipActor = FPGameplayStatics::GetActorOfClass(GetWorld(), "Ship");
	if (ShipActor == nullptr) return;

	//레벨에 적은 월드 transform 을 유지한 채 Ship 에 붙임
	FTransform World = GetActorTransform();
	AttachToActor(ShipActor);
	SetActorLocation(World.Location);
	SetActorRotation(World.Rotation);
	SetActorScale3D(World.Scale);

	//이 배의 카메라 위치를 Ship 에 넘김 (파일이 없으면 Ship.h 기본값 그대로)
	std::ifstream File(FPPathManager::Get().GetAssetPath(CAMERA_FILE));
	nlohmann::json Json = File ? nlohmann::json::parse(File, nullptr, false) : nlohmann::json(nlohmann::json::value_t::discarded);
	if (Json.is_discarded())
	{
		std::cout << "[Frigate] camera file not found / parse failed : " << CAMERA_FILE << "\n";
		return;
	}
	static_cast<Ship*>(ShipActor)->SetCameraPresets(ReadCameraPresets(Json));
}

int Frigate::Fire(API_KMCannon::ESide Side, bool bLight)
{
	//배의 지금 월드 transform (Ship 에 붙어 있으면 Ship 이동 · 회전이 이미 반영됨)
	FTransform Ship = GetActorTransform();

	int Count = 0;
	for (const Muzzle& M : Muzzles)
	{
		if (Side == API_KMCannon::ESide::Left && M.Pos.x >= 0.0f) continue;
		if (Side == API_KMCannon::ESide::Right && M.Pos.x < 0.0f) continue;

		FPVector3 Pos, Dir;
		MuzzleWorld(Ship, M, Pos, Dir);
		Shoot(Pos, Dir, bLight);
		++Count;
	}

	return Count;
}

int Frigate::FireAt(const FPVector3& Target, bool bLight)
{
	FTransform Ship = GetActorTransform();

	int Count = 0;
	for (const Muzzle& M : Muzzles)
	{
		FPVector3 Pos, Dir;
		MuzzleWorld(Ship, M, Pos, Dir);

		//수평으로만 비교 : 포신이 조금 들려 있어도 같은 쪽이면 쏨
		FPVector3 To = Target - Pos;	To.y = 0;
		FPVector3 Flat = Dir;			Flat.y = 0;
		if (To.Length() < 0.001f || Flat.Length() < 0.001f) continue;
		if (Dot(Flat.Normalize(), To.Normalize()) < FIRE_ARC) continue;	//이 포는 그쪽을 못 봄

		Shoot(Pos, Dir, bLight);
		++Count;
	}

	return Count;
}

//월드 = 부모(배) * 로컬 : 엔진 FPSceneComponent 와 같은 순서
void Frigate::MuzzleWorld(const FTransform& Ship, const Muzzle& M, FPVector3& OutPos, FPVector3& OutDir) const
{
	FPVector3 Scaled(M.Pos.x * Ship.Scale.x, M.Pos.y * Ship.Scale.y, M.Pos.z * Ship.Scale.z);
	OutPos = Ship.Location + Rotate(Ship.QuaternionRotation, Scaled);
	OutDir = Rotate(Ship.QuaternionRotation * M.Rot, MUZZLE_FORWARD).Normalize();
}

void Frigate::Shoot(const FPVector3& Pos, const FPVector3& Dir, bool bLight)
{
	if (FireFX != nullptr) FireFX->Fire(Pos, Dir, bLight);	//섬광 + 연기 (+ 빛)
	if (Balls != nullptr) Balls->Launch(Pos, Dir, MyTeam);
}

void Frigate::Tick()
{
	if (AI) AI->Tick(GetWorld()->GetGameTimer()->DeltaTime());	//적 배만 : 머리가 판단 → FireAt 등 몸을 부름
	__super::Tick();
}
