#include "ShipModel.h"
#include "ForestPearlEngine/FPGameInstance.h"
#include "ForestPearlEngine/FPAssetManager.h"
#include "EnemyShip.h"
#include "CannonFireFX.h"
#include "CannonBall.h"
#include "ForestPearlEngine/FPStaticMeshComponent.h"
#include "ForestPearlEngine/FPStaticMesh.h"
#include "ForestPearlEngine/FPAssetManager.h"
#include "ForestPearlEngine/FPGameInstance.h"
#include "ForestPearlEngine/FPSceneComponent.h"
#include "ForestPearlEngine/FTransform.h"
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

	for (const nlohmann::json& J : Json["Ships"])
	{
		FShipType T;

		T.Id = J.get<std::string>();
		if (Json.contains("BuoyancyFiles") && Json["BuoyancyFiles"].is_object())
			T.BuoyancyFile = Json["BuoyancyFiles"].value(T.Id, T.BuoyancyFile);

		T.Id = J.value("Id", std::string());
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

void ShipModel::SetShown(bool bInShown)
{
	bShown = bInShown;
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

void ShipModel::LoadBuoyancyPoints()
{
	auto& V = Variants[Current];
	const auto& Type = GetShipTypes()[Current];
	auto* Assets = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
	const auto Mount = RootComponent->GetRelativeTransform();
	const auto ModelToShip = MatrixScaling(Mount.Scale) * MatrixRotationQuaternion(FromEuler(BaseRotation))
		* MatrtixTranslation(Mount.Location);
	FPBoxSphereBounds Box{};
	bool HasBounds = false;
	for (size_t i = 0; i < V.Meshes.size(); ++i)
	{
		const auto& Mesh = Assets->GetStaticMeshData_(Type.MeshNames[i]);
		const auto& LocalBox = Assets->GetMeshData(Mesh.NodeName).BoundingBox;
		const auto T = V.Meshes[i]->GetRelativeTransform();
		const auto MeshToShip = MatrixScaling(T.Scale) * MatrixRotationQuaternion(T.QuaternionRotation)
			* MatrtixTranslation(T.Location) * ModelToShip;
		const auto Bounds = TransformBounds(BoundsFromAABB(LocalBox), MeshToShip);
		Box = HasBounds ? CombineBounds(Box, Bounds) : Bounds;
		HasBounds = true;
	}
	if (!HasBounds) return;
	const auto Min = Box.Origin - Box.BoxExtent, Max = Box.Origin + Box.BoxExtent;
	auto& Hull = V.Hull;
	auto& Points = Hull.Points;
	Points[0].BaseLocalPosition = {Box.Origin.x, Min.y, Max.z};
	Points[1].BaseLocalPosition = Min;
	Points[2].BaseLocalPosition = {Max.x, Min.y, Min.z};
	const auto Json = ReadJson("Model/KM/" + Type.Id + "/" + Type.BuoyancyFile);
	const auto ReadAngleLimit = [&](const char* Key, float Default) {
		if (!Json.contains(Key) || !Json[Key].is_number()) return Default;
		const float Degrees = Json[Key].get<float>();
		return std::isfinite(Degrees) && Degrees >= 0 && Degrees <= 90 ? Degrees : Default;
	};
	Hull.MaxPitchDegrees = ReadAngleLimit("MaxPitchDegrees", Hull.MaxPitchDegrees);
	Hull.MaxRollDegrees = ReadAngleLimit("MaxRollDegrees", Hull.MaxRollDegrees);
	if (Json.contains("PointScale") && Json["PointScale"].is_number())
	{
		const float Scale = Json["PointScale"].get<float>();
		if (std::isfinite(Scale) && Scale > 0) Hull.PointScale = Scale;
	}
	if (Json.contains("ReferenceDraft") && Json["ReferenceDraft"].is_number())
	{
		const float Draft = Json["ReferenceDraft"].get<float>();
		if (std::isfinite(Draft) && Draft > 0) Hull.ReferenceDraft = Draft;
	}
	Hull.CenterOfMass = (Points[0].BaseLocalPosition + Points[1].BaseLocalPosition
		+ Points[2].BaseLocalPosition) * (1.0f / 3);
	Hull.CenterOfMass.y += Hull.ReferenceDraft * 0.5f;
	if (Json.contains("CenterOfMass"))
	{
		const auto& C = Json["CenterOfMass"];
		if (C.is_array() && C.size() == 3 && C[0].is_number() && C[1].is_number() && C[2].is_number())
			Hull.CenterOfMass = {C[0].get<float>(), C[1].get<float>(), C[2].get<float>()};
	}
	if (Json.contains("InertiaScale"))
	{
		const auto& S = Json["InertiaScale"];
		if (S.is_array() && S.size() == 2 && S[0].is_number() && S[1].is_number())
		{
			const float Pitch = S[0].get<float>(), Roll = S[1].get<float>();
			if (Pitch > 0 && Roll > 0 && std::isfinite(Pitch) && std::isfinite(Roll))
				Hull.InertiaScale = {Pitch, Roll};
		}
	}
	const char* Keys[] = {"Front", "BackLeft", "BackRight"};
	for (size_t i = 0; i < Points.size(); ++i)
	{
		if (!Json.contains(Keys[i]) || !Json[Keys[i]].is_object()) continue;
		const auto& J = Json[Keys[i]];
		auto& P = Points[i];
		if (J.contains("OffsetX") && J["OffsetX"].is_number()) P.OffsetX = J["OffsetX"].get<float>();
		if (J.contains("OffsetZ") && J["OffsetZ"].is_number()) P.OffsetZ = J["OffsetZ"].get<float>();
	}
	V.HasBuoyancyPoints = true;
}

const FPBuoyancyPoints* ShipModel::GetBuoyancyPoints() const
{
	const auto* Hull = GetBuoyancyHull();
	return Hull ? &Hull->Points : nullptr;
}

const FPBuoyancyHull* ShipModel::GetBuoyancyHull() const
{
	return !Variants.empty() && Cur().HasBuoyancyPoints ? &Cur().Hull : nullptr;
}

FPVector3 ShipModel::GetBuoyancyPivot() const
{
	return RootComponent->GetRelativeTransform().Location;
}

FPQuaternion ShipModel::GetSteeringRoll(float Degrees) const
{
	if (const auto* Hull = GetBuoyancyHull())
		Degrees = Clamp(Degrees, -Hull->MaxRollDegrees, Hull->MaxRollDegrees);
	const auto Base = FromEuler(BaseRotation);
	return Base * FromEuler({0, 0, Degrees}) * Conjugate(Base);
}

void ShipModel::SetRoll(float Degrees, FPQuaternion WaveTilt)
{
	auto Tilt = WaveTilt * GetSteeringRoll(Degrees);
	if (const auto* Hull = GetBuoyancyHull())
	{
		// Also bound steering when the ocean is inactive and the solver supplies no tilt.
		auto Euler = Tilt.ToEuler();
		if (std::abs(Euler.x) > Hull->MaxPitchDegrees || std::abs(Euler.z) > Hull->MaxRollDegrees)
		{
			Euler.x = Clamp(Euler.x, -Hull->MaxPitchDegrees, Hull->MaxPitchDegrees);
			Euler.z = Clamp(Euler.z, -Hull->MaxRollDegrees, Hull->MaxRollDegrees);
			Tilt = FromEuler(Euler);
		}
	}
	RootComponent->SetRelativeRotation((Tilt * FromEuler(BaseRotation)).ToEuler());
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
	if (FireFX != nullptr) FireFX->Fire(Pos, Dir, bLight);	//섬광 + 연기 (+ 빛)
	if (Balls != nullptr) Balls->Launch(Pos, Dir, MyTeam);
}
