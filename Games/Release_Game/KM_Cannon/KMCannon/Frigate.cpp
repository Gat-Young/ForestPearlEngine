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
#include <cmath>

static const char* MUZZLE_FILE = "Model/KM/frigate/Cannon_Muzzles.json";
static const char* CAMERA_FILE = "Model/KM/frigate/Camera.json";	//이 배의 카메라 위치 (V + 숫자). 값은 배(Ship) 기준
static const FPVector3 MUZZLE_FORWARD(0.0f, 1.0f, 0.0f);	//포구 앞 = 엔진 로컬 +Y (Blender 로컬 +Z)
static const float AIM_OVERLAP = 5.0f * 3.14159265f / 180.0f;	//FireAt : 방향 경계(뱃머리 · 고물 쪽) 에서 이만큼은 양쪽 포 다 쏨 (구분 어려운 곳)

void Frigate::Initialize()
{
	Root = new FPSceneComponent(this);
	SetRootComponent(Root);

	for (int i = MESH_FIRST; i <= MESH_LAST; ++i)
	{
		FPStaticMeshComponent* Mesh = new FPStaticMeshComponent(this, "Object_" + std::to_string(i) + "_StaticMesh");
		Mesh->SetupAttachment(Root);
		Meshes.push_back(Mesh);

		//std::cout << "Frigate name (" << i << ") : " << Mesh->GetOwner()->GetName() << "\n";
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

	//FireAt 각도 : 포가 향한 쪽(앞 · 뒤 · 왼 · 오른) 개수로 360° 를 나눔 → 4방향 = 각 ±45°, 2방향(양 뱃전) = 각 ±90°
	//              + AIM_OVERLAP : 경계 근처(예 : 화면 정면이 뱃머리 쪽) 는 양쪽 다
	bool bUsed[4] = {};		//+x(오른) · -x(왼) · +z(앞) · -z(뒤)
	for (const Muzzle& M : Muzzles)
	{
		FPVector3 D = Rotate(M.Rot, MUZZLE_FORWARD);
		if (fabsf(D.x) >= fabsf(D.z)) bUsed[D.x >= 0 ? 0 : 1] = true;
		else                          bUsed[D.z >= 0 ? 2 : 3] = true;
	}
	int Sides = bUsed[0] + bUsed[1] + bUsed[2] + bUsed[3];
	if (Sides > 0) FireArc = cosf((std::min)(3.14159265f / Sides + AIM_OVERLAP, 3.14159265f));	//반각 = 180° / 방향 수 + 겹침
	std::cout << "[Frigate] cannon sides : " << Sides << ", FireAt half angle = " << 180 / (Sides > 0 ? Sides : 4) << " deg" << std::endl;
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
	__super::BeginPlay();	//주인(Ship / EnemyShip) 찾아 붙기 + 팀 (ShipModel)

	FireFX = static_cast<CannonFireFX*>(FPGameplayStatics::GetActorOfClass(GetWorld(), "CannonFireFX"));
	Balls = static_cast<CannonBall*>(FPGameplayStatics::GetActorOfClass(GetWorld(), "CannonBall"));

	if (MyTeam == ETeam::Enemy) return;	//카메라 값은 플레이어 배만

	FPActor* ShipActor = FPGameplayStatics::GetActorOfClass(GetWorld(), "Ship");
	if (ShipActor == nullptr) return;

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
		if (!CanAim(Ship, M, Target, Pos, Dir)) continue;	//이 포는 그쪽을 못 봄

		Shoot(Pos, Dir, bLight);
		++Count;
	}

	return Count;
}

//월드 = 부모(배) * 로컬 : 엔진 FPSceneComponent 와 같은 순서
void Frigate::GetAimSides(const FPVector3& Target, bool& bLeft, bool& bRight)
{
	bLeft = bRight = false;
	FTransform Ship = GetActorTransform();
	for (const Muzzle& M : Muzzles)
	{
		FPVector3 Pos, Dir;
		if (!CanAim(Ship, M, Target, Pos, Dir)) continue;
		if (M.Pos.x < 0.0f) bLeft = true; else bRight = true;	//Fire 의 Left / Right 와 같은 기준
	}
}

//수평으로만 비교 : 포신이 조금 들려 있어도 같은 쪽이면 쏨
bool Frigate::CanAim(const FTransform& Ship, const Muzzle& M, const FPVector3& Target, FPVector3& OutPos, FPVector3& OutDir) const
{
	MuzzleWorld(Ship, M, OutPos, OutDir);
	FPVector3 To = Target - OutPos;	To.y = 0;
	FPVector3 Flat = OutDir;		Flat.y = 0;
	if (To.Length() < 0.001f || Flat.Length() < 0.001f) return false;
	return Dot(Flat.Normalize(), To.Normalize()) >= FireArc;
}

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