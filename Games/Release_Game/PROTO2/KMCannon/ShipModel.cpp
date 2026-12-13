#include "ShipModel.h"
#include "EnemyShip.h"
#include "CannonFireFX.h"
#include "HitIndicator.h"
#include "ForestPearlEngine/FPEffectSystemManager.h"
#include "ForestPearlEngine/FPGameInstance.h"
#include "CannonBall.h"
#include "ForestPearlEngine/FPStaticMeshComponent.h"
#include "ForestPearlEngine/FPStaticMesh.h"
#include "ForestPearlEngine/FPAssetManager.h"
#include "ForestPearlEngine/FPGameInstance.h"
#include "ForestPearlEngine/FPSceneComponent.h"
#include "ForestPearlEngine/FTransform.h"
#include "ForestPearlEngine/FPGameTimer.h"
#include "ForestPearlEngine/FPWorld.h"
#include "ForestPearlEngine/Utility/FPGameplayStatics.h"
#include "ForestPearlEngine/Utility/FPPathManager.h"
#include "ForestPearlEngine/Libraries/nlohmann/json.hpp"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <cmath>

static const char* SHIPS_FILE = "Model/KM/Ships.json";
static const FPVector3 MUZZLE_FORWARD(0.0f, 1.0f, 0.0f);	//포구 앞 = 엔진 로컬 +Y (Blender 로컬 +Z)
static const float AIM_OVERLAP = 5.0f * 3.14159265f / 180.0f;	//FireAt : 방향 경계(뱃머리 · 고물 쪽) 에서 이만큼은 양쪽 포 다 쏨 (구분 어려운 곳)

//Assets 기준 json 읽기 : 없거나 깨지면 discarded
static nlohmann::json ReadJson(const std::string& AssetRelative)
{
	std::ifstream File(FPPathManager::Get().GetAssetPath(AssetRelative));
	if (!File) return nlohmann::json(nlohmann::json::value_t::discarded);
	return nlohmann::json::parse(File, nullptr, false);
}

const std::vector<FShipType>& ShipModel::GetShipTypes()
{
	static std::vector<FShipType> Types;
	static bool bLoaded = false;
	if (bLoaded) return Types;
	bLoaded = true;

	nlohmann::json Json = ReadJson(SHIPS_FILE);
	if (Json.is_discarded() || !Json.contains("Ships"))
	{
		std::cout << "[ShipModel] ship list not found / parse failed : " << SHIPS_FILE << std::endl;
		return Types;
	}

	for (const nlohmann::json& Entry : Json["Ships"])
	{
		FShipType T;

		const nlohmann::json J = Entry.is_string() ? nlohmann::json{ {"Id", Entry} } : Entry;
		if (!J.is_object()) continue;
		T.Id = J.value("Id", std::string());
		if (T.Id.empty()) continue;

		T.BowTexture = J.value("BowTexture", std::string("ShipBowWaveFoam"));
		T.BowWidth = J.value("BowWidth", T.BowWidth);
		T.BowAhead = J.value("BowAhead", T.BowAhead);
		T.FoamSideOn = J.value("FoamSideOn", T.FoamSideOn);
		T.FoamSide = J.value("FoamSide", T.FoamSide);
		T.FoamSideBack = J.value("FoamSideBack", T.FoamSideBack);
		T.FoamCenterBack = J.value("FoamCenterBack", T.FoamCenterBack);
		if (J.contains("Offset"))
		{
			const nlohmann::json& O = J["Offset"];
			T.Offset = { O[0].get<float>(), O[1].get<float>(), O[2].get<float>() };
		}

		//메쉬 = StaticMesh/KM/<id>/ 안의 json 전부. 머티리얼이 없는 보조 오브젝트(Icosphere 등)는 뺌
		std::filesystem::path Dir = FPPathManager::Get().GetAssetPath("StaticMesh/KM/" + T.Id);
		std::error_code Err;
		for (const auto& Entry : std::filesystem::directory_iterator(Dir, Err))
		{
			if (Entry.path().extension() != ".json") continue;
			std::ifstream File(Entry.path());
			nlohmann::json M = nlohmann::json::parse(File, nullptr, false);
			if (M.is_discarded() || !M.contains("Name")) continue;
			if (!M.contains("Material") || M["Material"].value("Name", std::string()).empty()) continue;

			std::string Name = M["Name"].get<std::string>();
			if (Name.rfind(T.Id + "_", 0) != 0)	//다른 배와 이름이 겹치지 않게 "<id>_" 로 시작해야 함
				std::cout << "[ShipModel] mesh name should start with \"" << T.Id << "_\" : " << Name << std::endl;
			T.MeshFiles.push_back(Entry.path().filename().string());
			T.MeshNames.push_back(Name);
		}
		if (Err || T.MeshNames.empty())
			std::cout << "[ShipModel] no meshes : StaticMesh/KM/" << T.Id << std::endl;

		Types.push_back(T);
	}
	return Types;
}

//Blender (Z 위, 오른손) → 엔진 (Y 위, 왼손) : y · z 를 바꿈
//  위치   (x, y, z)        → (x, z, y)
//  회전   (w, x, y, z)     → (w, -x, -z, -y)   축을 바꾸면 손 방향이 뒤집혀 회전 방향도 반대
//  "world" 값 = 배 모델 기준 (FBX 메쉬와 같은 공간). "local" 은 부모 기준이라 안 씀
void ShipModel::LoadMuzzles(const std::string& Id, Variant& Out)
{
	std::string Path = "Model/KM/" + Id + "/Cannon_Muzzles.json";
	nlohmann::json Json = ReadJson(Path);
	if (Json.is_discarded() || !Json.contains("objects"))
	{
		std::cout << "[ShipModel] muzzle file not found / parse failed : " << Path << std::endl;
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
		Out.Muzzles.push_back(M);
	}

	//FireAt 각도 : 포가 향한 쪽(앞 · 뒤 · 왼 · 오른) 개수로 360° 를 나눔 → 4방향 = 각 ±45°, 2방향(양 뱃전) = 각 ±90°
	//              + AIM_OVERLAP : 경계 근처(예 : 화면 정면이 뱃머리 쪽) 는 양쪽 다
	bool bUsed[4] = {};		//+x(오른) · -x(왼) · +z(앞) · -z(뒤)
	for (const Muzzle& M : Out.Muzzles)
	{
		FPVector3 D = Rotate(M.Rot, MUZZLE_FORWARD);
		if (fabsf(D.x) >= fabsf(D.z)) bUsed[D.x >= 0 ? 0 : 1] = true;
		else                          bUsed[D.z >= 0 ? 2 : 3] = true;
	}
	int Sides = bUsed[0] + bUsed[1] + bUsed[2] + bUsed[3];
	if (Sides > 0) Out.FireArc = cosf((std::min)(3.14159265f / Sides + AIM_OVERLAP, 3.14159265f));	//반각 = 180° / 방향 수 + 겹침
	std::cout << "[ShipModel] " << Id << " cannon sides : " << Sides << ", FireAt half angle = " << 180 / (Sides > 0 ? Sides : 4) << " deg" << std::endl;
}

//FCameraPreset 목록 → Camera.json (사람이 고치기 쉽게 한 줄에 하나)
void ShipModel::SaveCameraPresets(const std::vector<FCameraPreset>& Presets)
{
	Variants[Current].Camera = Presets;		//배를 바꿨다 돌아와도 유지

	std::string Path = FPPathManager::Get().GetAssetPath("Model/KM/" + GetShipType() + "/Camera.json");
	std::ofstream File(Path, std::ios::trunc);
	if (!File)
	{
		std::cout << "[ShipModel] camera save failed : " << Path << std::endl;
		return;
	}

	auto Vec = [](const FPVector3& V)
		{
			char Buf[96];
			snprintf(Buf, sizeof(Buf), "[%.2f, %.2f, %.2f]", V.x, V.y, V.z);
			return std::string(Buf);
		};
	File << "{\n  \"Presets\": [\n";
	for (size_t i = 0; i < Presets.size(); ++i)
	{
		char Len[32];
		snprintf(Len, sizeof(Len), "%.2f", Presets[i].ArmLength);
		File << "    { \"ArmLength\": " << Len << ", \"Pivot\": " << Vec(Presets[i].Pivot)
			<< ", \"Rotation\": " << Vec(Presets[i].Rotation) << " }" << (i + 1 < Presets.size() ? "," : "") << "\n";
	}
	File << "  ]\n}\n";
	std::cout << "[ShipModel] camera saved : " << Path << std::endl;
}

//Camera.json 의 "Presets" 배열 → FCameraPreset 목록 (n 번째 = V+n, 인칭 상관없음)
static std::vector<FCameraPreset> ReadCameraPresets(const std::string& Id)
{
	std::vector<FCameraPreset> Out;
	std::string Path = "Model/KM/" + Id + "/Camera.json";
	nlohmann::json Json = ReadJson(Path);
	if (Json.is_discarded() || !Json.contains("Presets"))
	{
		std::cout << "[ShipModel] camera file not found / parse failed : " << Path << std::endl;
		return Out;
	}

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

void ShipModel::Initialize()
{
	Root = new FPSceneComponent(this);
	SetRootComponent(Root);

	//모든 종류를 미리 만들고 숨김 → SelectVariant 가 하나만 켬
	for (const FShipType& T : GetShipTypes())
	{
		Variant V;
		for (const std::string& Name : T.MeshNames)
		{
			FPStaticMeshComponent* Mesh = new FPStaticMeshComponent(this, Name);
			Mesh->SetupAttachment(Root);
			Mesh->SetRelativeLocation(T.Offset);
			Mesh->SetActive(false);
			V.Meshes.push_back(Mesh);
		}
		LoadMuzzles(T.Id, V);
		for (Muzzle& M : V.Muzzles) M.Pos = M.Pos + T.Offset;	//포구도 메쉬와 같이 옮김
		V.Camera = ReadCameraPresets(T.Id);
		Variants.push_back(V);
	}

	if (!Variants.empty()) SelectVariant(0);	//처음 = Ships.json 첫 줄
}

void ShipModel::BeginPlay()
{
	FPActor* Owner = nullptr;

	//적 : 이름이 "EnemyShip01_" 처럼 어떤 EnemyShip 이름 + "_" 로 시작
	std::vector<FPActor*> Enemies;
	FPGameplayStatics::GetAllActorsOfClass(GetWorld(), "EnemyShip", Enemies);
	for (FPActor* e : Enemies)
	{
		if (GetName().rfind(e->GetName() + "_", 0) != 0) continue;
		Owner = e;
		MyTeam = ETeam::Enemy;
		static_cast<EnemyShip*>(e)->SetModel(this);
		break;
	}

	//플레이어 : 나머지는 Ship 에
	if (Owner == nullptr)
	{
		Owner = FPGameplayStatics::GetActorOfClass(GetWorld(), "Ship");
		if (Owner == nullptr) return;
		MyTeam = ETeam::Player;
		PlayerOwner = static_cast<Ship*>(Owner);
		PlayerOwner->SetModel(this);
	}

	//레벨에 적은 월드 transform 을 유지한 채 붙임
	FTransform World = GetActorTransform();
	AttachToActor(Owner);
	SetActorLocation(World.Location);
	SetActorRotation(World.Rotation);
	BaseRotation = RootComponent->GetRelativeRotation();	//주인 기준 회전 (SetRoll 이 이 위에 롤만 더함)
	SetActorScale3D(World.Scale);

	FireFX = static_cast<CannonFireFX*>(FPGameplayStatics::GetActorOfClass(GetWorld(), "CannonFireFX"));
	Balls = static_cast<CannonBall*>(FPGameplayStatics::GetActorOfClass(GetWorld(), "CannonBall"));

	if (!Variants.empty()) SelectVariant(Current);	//주인이 정해졌으니 플레이어면 카메라 값 넘김
}

void ShipModel::SelectVariant(int Index)
{
	for (FPStaticMeshComponent* m : Variants[Current].Meshes) m->SetActive(false);
	Current = Index;
	for (FPStaticMeshComponent* m : Variants[Current].Meshes) m->SetActive(bShown);
	HitBox = GetHullBounds();

	if (!Cur().HasBuoyancyPoints && RootComponent->GetAttachmentRoot() != RootComponent)
		LoadBuoyancyPoints();
	if (PlayerOwner != nullptr) PlayerOwner->SetCameraPresets(Cur().Camera);	//V+숫자 위치표 (비면 Ship 기본값 그대로)
}

bool ShipModel::SetShipType(const std::string& Id)
{
	const std::vector<FShipType>& Types = GetShipTypes();
	for (int i = 0; i < (int)Types.size() && i < (int)Variants.size(); ++i)
	{
		if (Types[i].Id != Id) continue;
		SelectVariant(i);
		return true;
	}
	std::cout << "[ShipModel] unknown ship type : " << Id << std::endl;
	return false;
}

void ShipModel::NextShipType(int Dir)
{
	int N = (int)Variants.size();
	if (N == 0) return;
	SelectVariant(((Current + Dir) % N + N) % N);
}

const std::string& ShipModel::GetShipType() const
{
	static const std::string None;
	const std::vector<FShipType>& Types = GetShipTypes();
	return Current < (int)Types.size() ? Types[Current].Id : None;
}

const FShipType& ShipModel::GetCurrentType() const
{
	static const FShipType None;
	const std::vector<FShipType>& Types = GetShipTypes();
	return Current < (int)Types.size() ? Types[Current] : None;
}

void ShipModel::OnHit(const FPVector3& WorldPoint)
{
	FPVector3 Local = ToLocal(WorldPoint);
	Burn.Add(Local);	//모델 기준 자리로 기억 → 배가 움직이고 돌아도 같은 자리에서 탐
	Rock.OnHit(Local, HitBox, GetWorld()->GetGameTimer()->TotalTime());	//롤 = 맞은 반대쪽으로 밀림
}

void ShipModel::OnSplash(const FPVector3& WorldPoint)
{
	if (!bShown || Variants.empty()) return;
	Rock.OnSplash(ToLocal(WorldPoint), HitBox, GetWorld()->GetGameTimer()->TotalTime());
}

void ShipModel::ApplyHitRock()
{
	Rock.Apply(RootComponent, BaseRotation, GetWorld()->GetGameTimer()->TotalTime());
}

void ShipModel::Tick()
{
	Burn.Tick(GetWorld()->GetGameTimer()->DeltaTime(), GetActorTransform(), FireFX);
	__super::Tick();
}

void ShipModel::SetShown(bool bInShown)
{
	bShown = bInShown;
	if (!bShown) { Burn.Clear(); Rock.Reset(); }	//숨기면 (전투 끝 · 다음 전투) 불 · 흔들림 정리
	if (!Variants.empty())
		for (FPStaticMeshComponent* m : Variants[Current].Meshes) m->SetActive(bShown);
}

FPBoxSphereBounds ShipModel::GetHullBounds() const
{
	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
	const std::vector<FShipType>& Types = GetShipTypes();
	FPBoxSphereBounds Out = { FPVector3(0, 0, 0), FPVector3(1, 1, 1), 1.0f };
	if (Current >= (int)Types.size()) return Out;

	bool bFirst = true;
	for (const std::string& Name : Types[Current].MeshNames)
	{
		FPStaticMesh* Mesh = AssetManager->GetStaticMeshData(Name);
		if (Mesh == nullptr) continue;
		FPBoxSphereBounds B = Mesh->GetBounds();
		B.Origin = B.Origin + Types[Current].Offset;	//메쉬 컴포넌트도 Offset 만큼 옮겨져 있음
		Out = bFirst ? B : CombineBounds(Out, B);
		bFirst = false;
	}
	return Out;
}

FPVector3 ShipModel::ToLocal(const FPVector3& WorldPoint)
{
	FTransform T = GetActorTransform();
	return Rotate(Conjugate(T.QuaternionRotation), WorldPoint - T.Location);
}

//포구 위치는 배 종류와 상관없이 같은 값이라 작은 배에서는 허공에 뜸 → 섬광 · 연기를 선체 겉면으로 당겨 옴
//  ponytail: 배 종류마다 Cannon_Muzzles.json 포구를 제대로 넣으면 필요 없음
FPVector3 ShipModel::HullPoint(const FPVector3& WorldPoint)
{
	FPVector3 L = ToLocal(WorldPoint);
	const FPVector3& C = HitBox.Origin;
	const FPVector3& E = HitBox.BoxExtent;
	FPVector3 D(C.x - L.x, 0.0f, C.z - L.z);		//상자 가운데 쪽 (수평)
	if (fabsf(L.x - C.x) <= E.x && fabsf(L.z - C.z) <= E.z) return WorldPoint;	//이미 안

	//선 L + D t (0 ~ 1) 가 x · z 판 사이로 들어오는 t 중 늦은 쪽 = 상자 겉면
	float tEnter = 0.0f;
	if (fabsf(D.x) > 0.0001f) tEnter = (std::max)(tEnter, (std::min)((C.x - E.x - L.x) / D.x, (C.x + E.x - L.x) / D.x));
	if (fabsf(D.z) > 0.0001f) tEnter = (std::max)(tEnter, (std::min)((C.z - E.z - L.z) / D.z, (C.z + E.z - L.z) / D.z));
	tEnter = (std::min)(tEnter, 1.0f);
	return WorldPoint + Rotate(GetActorTransform().QuaternionRotation, D * tEnter);
}

bool ShipModel::HitTest(const FPVector3& WorldPoint, float Radius)
{
	if (!bShown || Variants.empty()) return false;

	//월드 점 → 모델 기준 (상자는 모델 크기를 안 곱한 값이라 크기로 나눔)
	FPVector3 S = GetActorTransform().Scale;
	FPVector3 L = ToLocal(WorldPoint);
	L = FPVector3(L.x / S.x, L.y / S.y, L.z / S.z);
	float R = Radius / (std::max)(S.x, 0.0001f);	//ponytail: 크기가 축마다 같다고 봄. 다르면 축마다 나눠야 함

	FPVector3 D = L - HitBox.Origin;
	if (D.Length() > HitBox.SphereRadius + R) return false;	//구 밖 = 확실히 안 닿음 (대부분 여기서 끝)
	return fabsf(D.x) <= HitBox.BoxExtent.x + R
		&& fabsf(D.y) <= HitBox.BoxExtent.y + R
		&& fabsf(D.z) <= HitBox.BoxExtent.z + R;
}

//엔진 오일러 = 롤(z) 먼저 → 피치 → 요 : z 에 더하면 모델 자신의 앞뒤 축으로 기욺
//※ SetActorRotation 은 월드 회전 → 배가 돌거나 움직이면 모델이 따로 놂. 주인 기준(Relative) 으로 넣어야 같이 감
void ShipModel::SetRoll(float Degrees, float Pitch)
{
	RootComponent->SetRelativeRotation({ BaseRotation.x + Pitch, BaseRotation.y, BaseRotation.z + Degrees });
}

int ShipModel::Fire(API_KMCannon::ESide Side, bool bLight)
{
	if (Variants.empty()) return 0;

	//배의 지금 월드 transform (주인에 붙어 있으면 주인 이동 · 회전이 이미 반영됨)
	FTransform Ship = GetActorTransform();

	int Count = 0;
	for (const Muzzle& M : Cur().Muzzles)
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

int ShipModel::ChargeAt(const FPVector3& Target, float k)
{
	if (Variants.empty() || FireFX == nullptr) return 0;
	FTransform Ship = GetActorTransform();

	int Count = 0;
	for (const Muzzle& M : Cur().Muzzles)
	{
		FPVector3 Pos, Dir;
		if (!CanAim(Ship, M, Target, Pos, Dir)) continue;	//FireAt 과 같은 포만
		FireFX->Charge(HullPoint(Pos), k);					//섬광 뜨는 자리 (선체 겉면)
		if (MyTeam == ETeam::Enemy)							//떨어질 자리 원도 같이 커짐 (쏘면 AddShot 이 이어받음)
			static_cast<FPEffectSystemManager*>(FPGameInstance::Get().GetEffectSystemManager())->GetOrCreate<HitIndicator>()->Preview(Pos, Dir * CannonBall::GetSpeed(), k);
		++Count;
	}
	return Count;
}

int ShipModel::FireAt(const FPVector3& Target, bool bLight)
{
	if (Variants.empty()) return 0;
	FTransform Ship = GetActorTransform();

	int Count = 0;
	for (const Muzzle& M : Cur().Muzzles)
	{
		FPVector3 Pos, Dir;
		if (!CanAim(Ship, M, Target, Pos, Dir)) continue;	//이 포는 그쪽을 못 봄

		Shoot(Pos, Dir, bLight);
		++Count;
	}
	return Count;
}

namespace
{
	const float TARGET_SPREAD = 0.04f;	//타겟 모드 산포 : 거리 × 이 값 = 원 반지름 (30 m → 1.2 m)

	//Pos 에서 쏴서 Aim 에 떨어지는 방향 (낮은 쪽 포물선). 닿을 수 없으면 45° (가장 멀리)
	FPVector3 BallisticDir(const FPVector3& Pos, const FPVector3& Aim, float V, float G)
	{
		FPVector3 H = Aim - Pos;	H.y = 0;
		float X = H.Length(), Y = Aim.y - Pos.y;
		if (X < 0.001f) return FPVector3(0, 1, 0);
		float Disc = V * V * V * V - G * (G * X * X + 2.0f * Y * V * V);
		float Ang = Disc < 0 ? 0.7854f : atanf((V * V - sqrtf(Disc)) / (G * X));
		return H * (cosf(Ang) / X) + FPVector3(0, sinf(Ang), 0);
	}

	float Rand01() { return rand() / (float)RAND_MAX; }
}

int ShipModel::PickTargetMuzzles(const FPVector3& Target, std::vector<const Muzzle*>& Out)
{
	Out.clear();
	if (Variants.empty()) return 0;
	FPVector3 L = ToLocal(Target);
	float Deg = fabsf(atan2f(L.x, L.z)) * 180.0f / 3.14159265f;
	if (Deg > 135.0f) return -1;	//뒤 = 베럴 4개 (아직 없음)

	bool bLeft = L.x < 0.0f;		//앞 타겟도 타겟이 있는 쪽 뱃전
	for (const Muzzle& M : Cur().Muzzles)
		if ((M.Pos.x < 0.0f) == bLeft) Out.push_back(&M);
	if (Deg < 45.0f)
	{
		//앞 : 뱃머리(+z) 쪽 절반만
		std::sort(Out.begin(), Out.end(), [](const Muzzle* a, const Muzzle* b) { return a->Pos.z > b->Pos.z; });
		Out.resize((Out.size() + 1) / 2);
	}
	return (int)Out.size();
}

int ShipModel::CountTargetCannons(const FPVector3& Target)
{
	std::vector<const Muzzle*> Pick;
	return PickTargetMuzzles(Target, Pick);
}

bool ShipModel::GetTargetArc(const FPVector3& From, const FPVector3& Target, FPVector3& OutVel)
{
	std::vector<const Muzzle*> Pick;
	if (PickTargetMuzzles(Target, Pick) <= 0) return false;
	float V = CannonBall::GetSpeed();
	OutVel = BallisticDir(From, Target, V, CannonBall::GetGravity()) * V;
	return true;
}

int ShipModel::FireTarget(const FPVector3& Target, bool bLight)
{
	std::vector<const Muzzle*> Pick;
	int Count = PickTargetMuzzles(Target, Pick);
	if (Count <= 0) return Count;

	FTransform Ship = GetActorTransform();
	float V = CannonBall::GetSpeed(), G = CannonBall::GetGravity();
	for (const Muzzle* M : Pick)
	{
		FPVector3 Pos, Dir;
		MuzzleWorld(Ship, *M, Pos, Dir);

		//산포 : 타겟 둘레 원 안 무작위 점
		FPVector3 H = Target - Pos;	H.y = 0;
		float R = H.Length() * TARGET_SPREAD * sqrtf(Rand01()), A = Rand01() * 6.2832f;
		FPVector3 Aim = Target + FPVector3(cosf(A) * R, 0, sinf(A) * R);

		Shoot(Pos, BallisticDir(Pos, Aim, V, G), bLight);
	}
	return Count;
}

void ShipModel::GetAimSides(const FPVector3& Target, bool& bLeft, bool& bRight)
{
	bLeft = bRight = false;
	if (Variants.empty()) return;
	FTransform Ship = GetActorTransform();
	for (const Muzzle& M : Cur().Muzzles)
	{
		FPVector3 Pos, Dir;
		if (!CanAim(Ship, M, Target, Pos, Dir)) continue;
		if (M.Pos.x < 0.0f) bLeft = true; else bRight = true;	//Fire 의 Left / Right 와 같은 기준
	}
}

//수평으로만 비교 : 포신이 조금 들려 있어도 같은 쪽이면 쏨
bool ShipModel::CanAim(const FTransform& Ship, const Muzzle& M, const FPVector3& Target, FPVector3& OutPos, FPVector3& OutDir) const
{
	MuzzleWorld(Ship, M, OutPos, OutDir);
	FPVector3 To = Target - OutPos;	To.y = 0;
	FPVector3 Flat = OutDir;		Flat.y = 0;
	if (To.Length() < 0.001f || Flat.Length() < 0.001f) return false;
	return Dot(Flat.Normalize(), To.Normalize()) >= Cur().FireArc;
}

//월드 = 부모(배) * 로컬 : 엔진 FPSceneComponent 와 같은 순서
void ShipModel::MuzzleWorld(const FTransform& Ship, const Muzzle& M, FPVector3& OutPos, FPVector3& OutDir) const
{
	FPVector3 Scaled(M.Pos.x * Ship.Scale.x, M.Pos.y * Ship.Scale.y, M.Pos.z * Ship.Scale.z);
	OutPos = Ship.Location + Rotate(Ship.QuaternionRotation, Scaled);
	OutDir = Rotate(Ship.QuaternionRotation * M.Rot, MUZZLE_FORWARD).Normalize();
}

void ShipModel::Shoot(const FPVector3& Pos, const FPVector3& Dir, bool bLight)
{
	if (FireFX != nullptr) FireFX->Fire(HullPoint(Pos), Dir, bLight);	//섬광 + 연기 (+ 빛) : 선체 겉면에서. 포탄은 포구에서
	if (Balls != nullptr) Balls->Launch(Pos, Dir, MyTeam);
	if (MyTeam == ETeam::Enemy)	//적이 쏨 → 떨어질 자리에 빨간 원 (HitIndicator)
	{
		static_cast<FPEffectSystemManager*>(FPGameInstance::Get().GetEffectSystemManager())->GetOrCreate<HitIndicator>()->AddShot(Pos, Dir * CannonBall::GetSpeed());
	}
}