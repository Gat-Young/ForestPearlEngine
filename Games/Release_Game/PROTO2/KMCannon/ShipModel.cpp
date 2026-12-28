#include "ShipModel.h"
#include "../Ship.h"
#include "CannonFireFX.h"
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
#include <algorithm>
#include <cfloat>
#include <iostream>
#include <cmath>
#include <cstdlib>

static const FPVector3 MUZZLE_FORWARD(0.0f, 0.0f, 1.0f);	//포구 소켓의 로컬 앞 방향
static const float AIM_OVERLAP = 5.0f * 3.14159265f / 180.0f;	//FireAt : 방향 경계(뱃머리 · 고물 쪽) 에서 이만큼은 양쪽 포 다 쏨 (구분 어려운 곳)

namespace
{
	std::vector<const FShipType*>& Registry()
	{
		static std::vector<const FShipType*> Types;
		return Types;
	}
}

void ShipModel::RegisterType(const FShipType& Type)
{
	if (TypeOrder(Type.Id) >= 0) return;	//이미 등록됨
	if (Type.MeshNames.empty())
		std::cout << "[ShipModel] no meshes : " << Type.Id << std::endl;
	for (const std::string& Name : Type.MeshNames)
		if (Name.rfind(Type.Id + "_", 0) != 0)	//다른 배와 이름이 겹치지 않게 "<id>_" 로 시작해야 함
			std::cout << "[ShipModel] mesh name should start with \"" << Type.Id << "_\" : " << Name << std::endl;
	Registry().push_back(&Type);
}

const std::vector<const FShipType*>& ShipModel::GetShipTypes()
{
	return Registry();
}

int ShipModel::TypeOrder(const std::string& Id)
{
	const std::vector<const FShipType*>& Types = Registry();
	for (int i = 0; i < (int)Types.size(); ++i)
		if (Types[i]->Id == Id) return i;
	return -1;
}

//GetAllActorsOfClass 는 클래스 이름이 정확히 같은 것만 찾아서, 자식 클래스는 dynamic_cast 로 모음
void ShipModel::GetAll(FPWorld* World, std::vector<ShipModel*>& Out)
{
	for (FPActor* Actor : World->GetGameActorList())
		if (ShipModel* Model = dynamic_cast<ShipModel*>(Actor))
			Out.push_back(Model);
}

//FireAt 각도 : 포가 향한 쪽(앞 · 뒤 · 왼 · 오른) 개수로 360° 를 나눔 → 4방향 = 각 ±45°, 2방향(양 뱃전) = 각 ±90°
//              + AIM_OVERLAP : 경계 근처(예 : 화면 정면이 뱃머리 쪽) 는 양쪽 다
float ShipModel::CalcFireArc(const std::vector<Muzzle>& Muzzles, const std::string& Id)
{
	float Arc = 0.707f;
	bool bUsed[4] = {};		//+x(오른) · -x(왼) · +z(앞) · -z(뒤)
	for (const Muzzle& M : Muzzles)
	{
		FPVector3 D = Rotate(M.Rot, MUZZLE_FORWARD);
		if (fabsf(D.x) >= fabsf(D.z)) bUsed[D.x >= 0 ? 0 : 1] = true;
		else                          bUsed[D.z >= 0 ? 2 : 3] = true;
	}
	int Sides = bUsed[0] + bUsed[1] + bUsed[2] + bUsed[3];
	if (Sides > 0) Arc = cosf((std::min)(3.14159265f / Sides + AIM_OVERLAP, 3.14159265f));	//반각 = 180° / 방향 수 + 겹침
	//배가 만들어질 때마다 반복해서 찍혀 콘솔이 어지러워져 주석 처리함
	//std::cout << "[ShipModel] " << Id << " cannon sides : " << Sides << ", FireAt half angle = " << 180 / (Sides > 0 ? Sides : 4) << " deg" << std::endl;
	return Arc;
}

//FCameraPreset 목록 → 이 종류의 카메라 위치표 교체 (배를 바꿨다 돌아와도 유지)
//  json 파일은 안 씀 → 콘솔에 나온 줄을 ShipModel_<Id>.cpp 의 "<id>_Camera" 에 붙여넣어야 다음 실행에도 남음
void ShipModel::SaveCameraPresets(const std::vector<FCameraPreset>& Presets)
{
	Camera = Presets;

	std::cout << "[ShipModel] camera presets : " << GetShipType() << "_Camera 에 붙여넣기 (ShipModel_<Id>.cpp)" << std::endl;
	for (const FCameraPreset& P : Presets)
	{
		char Line[192];
		snprintf(Line, sizeof(Line), "\t{ %.2ff, { %.2ff, %.2ff, %.2ff }, { %.2ff, %.2ff, %.2ff } },",
			P.ArmLength, P.Pivot.x, P.Pivot.y, P.Pivot.z, P.Rotation.x, P.Rotation.y, P.Rotation.z);
		std::cout << Line << std::endl;
	}
}

void ShipModel::Initialize()
{
	Root = new FPSceneComponent(this);
	SetRootComponent(Root);

	//이 종류의 메쉬를 만들고 숨김 → Setup 이 보임 여부를 정함
	const FShipType& T = GetType();
	std::vector<FPStaticMeshComponent*> HullParts;
	for (const std::string& Name : T.MeshNames)
	{
		FPStaticMeshComponent* Mesh = new FPStaticMeshComponent(this, Name);
		Mesh->SetupAttachment(Root);
		Mesh->SetRelativeLocation(T.Offset);
		Mesh->SetActive(false);
		Meshes.push_back(Mesh);
		HullParts.push_back(Mesh);
		AttachCannons(Mesh, Name);

		//부력 기준점 · 뱃머리 물결 자리는 선체 StaticMesh 의 소켓에서 가져옴 (소켓을 가진 메쉬 하나만 기억)
		auto* Assets = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
		for (const auto& Socket : Assets->GetStaticMeshData(Name).Sockets)
		{
			if (Socket.SocketName == "BuoyancyPivot" && PivotMeshName.empty()) PivotMeshName = Name;
			if (Socket.SocketName == "BowWave" && BowWaveMesh == nullptr) BowWaveMesh = Mesh;
		}
	}
	FireArc = CalcFireArc(Muzzles, T.Id);
	for (Muzzle& M : Muzzles) M.Pos = M.Pos + T.Offset;	//포구도 메쉬와 같이 옮김
	CacheAimRibbonSockets(HullParts);
	Camera = T.Camera;
}

void ShipModel::CacheAimRibbonSockets(const std::vector<FPStaticMeshComponent*>& HullParts)
{
	auto* Assets = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
	const auto& Type = GetType();
	const char* Names[] = { "None", "Front", "Left", "Right", "Rear" };
	for (auto Side : { EPlayerAttackDirection::Front, EPlayerAttackDirection::Left,
		EPlayerAttackDirection::Right, EPlayerAttackDirection::Rear })
	{
		const int Index = static_cast<int>(Side);
		float Highest = -FLT_MAX;
		for (const auto& M : Muzzles)
			if (GetMuzzleAttackDirection(M) == Side) Highest = (std::max)(Highest, M.Pos.y);
		if (Highest == -FLT_MAX) continue;

		const std::string Prefix = std::string("AimRibbon_") + Names[Index] + "_";
		const std::string Keys[] = { Prefix + "Origin", Prefix + "StartLeft", Prefix + "StartRight" };
		RibbonSockets S;
		FPVector3* Points[] = { &S.Origin, &S.Left, &S.Right };
		int Mask = 0;
		bool Valid = true;
		for (size_t Part = 0; Part < Type.MeshNames.size(); ++Part)
		{
			const auto& Name = Type.MeshNames[Part];
			for (const auto& Socket : Assets->GetStaticMeshData(Name).Sockets)
			{
				for (int i = 0; i < 3; ++i)
				{
					if (Socket.SocketName != Keys[i]) continue;
					if ((Mask & (1 << i)) || (S.Mesh && S.Mesh != HullParts[Part])) Valid = false;
					S.Mesh = HullParts[Part];
					Mask |= 1 << i;
					*Points[i] = { Socket.Location_x, Socket.Location_y, Socket.Location_z };
				}
			}
		}
		auto Axis = S.Right - S.Left;
		Axis.y = 0;
		float Width = Axis.Length();
		const bool Broadside = Side == EPlayerAttackDirection::Left || Side == EPlayerAttackDirection::Right;
		const float Span = Broadside ? Axis.z : Side == EPlayerAttackDirection::Front ? -Axis.x : Axis.x;
		Valid = Valid && Mask == 7 && Width > 0.001f && Span > 0 && fabsf(Span - Width) < 0.001f
			&& fabsf(S.Left.y + Type.Offset.y - Highest) < 0.01f
			&& fabsf(S.Right.y - S.Left.y) < 0.01f && (S.Origin - (S.Left + S.Right) * 0.5f).Length() < 0.01f;
		for (const auto& M : Muzzles)
		{
			if (!Valid || GetMuzzleAttackDirection(M) != Side) continue;
			float Along = Dot(M.Pos - Type.Offset - S.Left, Axis) / Width;
			Valid = Along >= -0.001f && Along <= Width + 0.001f;
		}
		if (!Valid)
		{
			std::cerr << "[ShipModel] " << Type.Id << " invalid or missing " << Prefix << " sockets\n";
			continue;
		}
		Ribbons[Index] = S;
	}
}

bool ShipModel::GetAimRibbonSockets(EPlayerAttackDirection Direction, FPVector3& Origin, FPVector3& Left, FPVector3& Right) const
{
	if (Direction <= EPlayerAttackDirection::None || Direction > EPlayerAttackDirection::Rear) return false;
	const auto& S = Ribbons[static_cast<int>(Direction)];
	if (!S.Mesh) return false;
	const auto T = S.Mesh->GetComponentTransform();
	auto World = [&](const FPVector3& P) { return T.Location + Rotate(T.QuaternionRotation, P * T.Scale); };
	Origin = World(S.Origin);
	Left = World(S.Left);
	Right = World(S.Right);
	auto Axis = Right - Left;
	Axis.y = 0;
	if (Axis.Length() > 0.001f) return true;
	if (!S.bWarned) std::cerr << "[ShipModel] " << GetType().Id << " invalid horizontal ribbon width\n";
	S.bWarned = true;
	return false;
}

void ShipModel::AttachCannons(FPStaticMeshComponent* HullMesh, const std::string& MeshName)
{
	auto* Assets = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
	for (const auto& Mount : Assets->GetStaticMeshData(MeshName).Sockets)
	{
		const std::string Model = Mount.SocketName.substr(0, Mount.SocketName.find('_'));
		if (Model != "WesternCannon" && Model != "EasternCannon") continue;

		// 같은 FBX의 부품들은 공통 원점을 사용하므로 하나의 선체 소켓에 붙인다.
		auto AttachPart = [&](const std::string& Part)
		{
			auto* Component = new FPStaticMeshComponent(this, Model + Part + "_StaticMesh");
			Component->SetupAttachment(HullMesh, Mount.SocketName);
			Component->SetActive(false);
			Meshes.push_back(Component);
		};
		AttachPart("");
		// 용머리 안에는 포신만 들어간다.
		if (Model == "EasternCannon" && Mount.SocketName != "EasternCannon_Head")
		{
			AttachPart("_Box");
			AttachPart("_Cylinder");
			AttachPart("_Rope");
		}

		// 선체가 월드에 배치되기 전이므로 모델 좌표계에서 두 소켓을 합성한다.
		const FPVector3 Position(Mount.Location_x, Mount.Location_y, Mount.Location_z);
		const FPVector3 Scale(Mount.Scale_x, Mount.Scale_y, Mount.Scale_Z);
		const FPQuaternion Rotation = FromEuler({ Mount.Rotation_x, Mount.Rotation_y, Mount.Rotation_z });
		for (const auto& Tip : Assets->GetStaticMeshData(Model + "_StaticMesh").Sockets)
		{
			if (Tip.SocketName != "MuzzlePoint") continue;
			const FPVector3 Local(Tip.Location_x, Tip.Location_y, Tip.Location_z);
			const FPQuaternion Orientation = FromEuler({ Tip.Rotation_x, Tip.Rotation_y, Tip.Rotation_z });
			Muzzles.push_back({ Position + Rotate(Rotation, Local * Scale), Rotation * Orientation });
			break;
		}
	}
}

void ShipModel::BeginPlay()
{
	FireFX = static_cast<CannonFireFX*>(FPGameplayStatics::GetActorOfClass(GetWorld(), "CannonFireFX"));
	Balls = static_cast<CannonBall*>(FPGameplayStatics::GetActorOfClass(GetWorld(), "CannonBall"));
}

void ShipModel::Setup(FPActor* Owner, Ship* Player, const FPVector3& Location, float Yaw)
{
	PlayerOwner = Player;
	MyTeam = (Player != nullptr) ? ETeam::Player : ETeam::Enemy;

	//주인 RootComponent 에 붙고 주인 기준 자리 · 앞 방향을 정함
	AttachToActor(Owner);
	RootComponent->SetRelativeLocation(Location);
	BaseLocation = Location;
	BaseRotation = { 0.0f, Yaw, 0.0f };	//SetRoll 이 이 위에 롤만 더함
	RootComponent->SetRelativeRotation(BaseRotation);

	bShown = false;			//보임은 Ship::ApplyShipModelVisibility 가 정함
	RefreshMeshes();
	HitBox = GetHullBounds();
	LoadBuoyancyPoints();	//붙은 뒤에 (주인 기준 transform 이 정해져야 함)
}

void ShipModel::RefreshMeshes()
{
	for (FPStaticMeshComponent* m : Meshes) m->SetActive(IsShown());
}

void ShipModel::OnHit(const FPVector3& WorldPoint)
{
	FPVector3 Local = ToLocal(WorldPoint);
	Burn.Add(Local);	//모델 기준 자리로 기억 → 배가 움직이고 돌아도 같은 자리에서 탐
	Rock.OnHit(Local, HitBox, GetWorld()->GetGameTimer()->TotalTime());	//롤 = 맞은 반대쪽으로 밀림
}

void ShipModel::SetDepthOffset(float Depth)
{
	RootComponent->SetRelativeLocation(BaseLocation - FPVector3(0.0f, Depth, 0.0f));
}

void ShipModel::BeginSinking()
{
	bSinking = true;
	constexpr int SmokeSpotCount = 7;
	constexpr float DeckClearance = 2.0f;
	auto RandomBetween = [](float Min, float Max)
	{
		return Min + (Max - Min) * (std::rand() / static_cast<float>(RAND_MAX));
	};

	SinkSmokeSpots.clear();
	for (int i = 0; i < SmokeSpotCount; ++i)
	{
		SinkSmokeSpots.emplace_back(
			HitBox.Origin.x + HitBox.BoxExtent.x * RandomBetween(-0.8f, 0.8f),
			HitBox.Origin.y + HitBox.BoxExtent.y * RandomBetween(0.0f, 1.0f),
			HitBox.Origin.z + HitBox.BoxExtent.z * RandomBetween(-0.9f, 0.9f));
	}
	SinkDepth = (std::max)(HitBox.Origin.y + HitBox.BoxExtent.y + DeckClearance, 4.0f);
}

void ShipModel::UpdateSinking(float Elapsed, float DeltaTime, float WaterY)
{
	constexpr float SmokeFadeStart = 0.6f;
	const float Progress = std::clamp(Elapsed / SinkDuration, 0.0f, 1.0f);
	SetDepthOffset(SinkDepth * (Progress * Progress * (3.0f - 2.0f * Progress)));
	const float Fade = 1.0f - std::clamp((Progress - SmokeFadeStart) / (1.0f - SmokeFadeStart), 0.0f, 1.0f);
	if (Fade > 0.0f)
	{
		for (const FPVector3& Spot : SinkSmokeSpots) SinkSmoke(Spot, DeltaTime, Fade, WaterY);
	}
}

void ShipModel::SinkSmoke(const FPVector3& Local, float DeltaTime, float K, float WaterY)
{
	if (FireFX == nullptr || !IsShown()) return;
	const FTransform T = GetActorTransform();
	const FPVector3 World = T.Location + Rotate(T.QuaternionRotation, Local);
	if (World.y < WaterY) return;	//물에 잠긴 자리는 연기 없음
	FireFX->SinkSmoke(World, DeltaTime, K);
}

void ShipModel::OnSplash(const FPVector3& WorldPoint)
{
	if (!IsShown()) return;
	Rock.OnSplash(ToLocal(WorldPoint), HitBox, GetWorld()->GetGameTimer()->TotalTime());
}

void ShipModel::ApplyHitRock()
{
	Rock.Apply(RootComponent, BaseRotation, GetWorld()->GetGameTimer()->TotalTime());
}

void ShipModel::Tick()
{
	float dTime = GetWorld()->GetGameTimer()->DeltaTime();
	if (dTime <= 0.0f) { __super::Tick(); return; }
	Burn.Tick(dTime, GetActorTransform(), FireFX);

	//속도 : 위치가 바뀐 양 ÷ 시간. 높이(부력 출렁임)는 빼고 수평만. 한 번에 크게 뛰면 (전투 시작 배치 등) 순간이동으로 보고 0
	const float TELEPORT_DIST = 20.0f;	//한 프레임에 이보다 많이 움직이면 순간이동 (m)
	FPVector3 Pos = GetActorTransform().Location;
	FPVector3 D = Pos - LastPos;	D.y = 0.0f;
	if (bHasLastPos && dTime > 0.0001f && D.Length() < TELEPORT_DIST) Velocity = D * (1.0f / dTime);
	else Velocity = FPVector3(0, 0, 0);
	LastPos = Pos;
	bHasLastPos = true;
	__super::Tick();
}

void ShipModel::SetShown(bool bInShown)
{
	if (!bInShown) ClearDamage();	//숨기면 (전투 끝 · 다음 전투) 불 · 흔들림 정리
	if (bShown == bInShown) return;
	bShown = bInShown;
	RefreshMeshes();
}

FPBoxSphereBounds ShipModel::GetHullBounds() const
{
	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
	const FShipType& Type = GetType();
	FPBoxSphereBounds Out = { FPVector3(0, 0, 0), FPVector3(1, 1, 1), 1.0f };

	bool bFirst = true;
	for (const std::string& Name : Type.MeshNames)
	{
		FPStaticMesh* Mesh = AssetManager->GetStaticMesh(Name);
		if (Mesh == nullptr) continue;
		FPBoxSphereBounds B = Mesh->GetBounds();
		B.Origin = B.Origin + Type.Offset;	//메쉬 컴포넌트도 Offset 만큼 옮겨져 있음
		Out = bFirst ? B : CombineBounds(Out, B);
		bFirst = false;
		delete Mesh;	//Bounds 만 읽고 해제 (GetStaticMesh 는 부를 때마다 새로 만듦)
	}
	return Out;
}

FPVector3 ShipModel::ToLocal(const FPVector3& WorldPoint)
{
	FTransform T = GetActorTransform();
	return Rotate(Conjugate(T.QuaternionRotation), WorldPoint - T.Location);
}

//포구 위치는 배 종류와 상관없이 같은 값이라 작은 배에서는 허공에 뜸 → 섬광 · 연기를 선체 겉면으로 당겨 옴
//  ponytail: 배 종류마다 포구를 제대로 넣으면 필요 없음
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
	if (!IsShown()) return false;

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

namespace
{
	EPlayerAttackDirection ClassifyAttackDirection(float Forward, float Right)
	{
		if (std::abs(Right) > std::abs(Forward))
			return Right > 0.0f ? EPlayerAttackDirection::Right : EPlayerAttackDirection::Left;
		return Forward >= 0 ? EPlayerAttackDirection::Front : EPlayerAttackDirection::Rear;
	}
}

EPlayerAttackDirection ShipModel::GetAttackDirection(const FPVector3& WorldDirection)
{
	//선수 방향은 선체와 BowWave 소켓이 향하는 모델의 -Z축이다.
	const FPVector3 Bow = Rotate(GetActorTransform().QuaternionRotation, FPVector3(0.0f, 0.0f, -1.0f));
	const FPVector3 Direction(WorldDirection.x, 0.0f, WorldDirection.z);
	if (Direction.Length() < 0.0001f) return EPlayerAttackDirection::None;
	const FPVector3 Forward(Bow.x, 0.0f, Bow.z);
	const FPVector3 Right(Bow.z, 0.0f, -Bow.x);
	return ClassifyAttackDirection(Dot(Direction, Forward), Dot(Direction, Right));
}

EPlayerAttackDirection ShipModel::GetMuzzleAttackDirection(const Muzzle& M) const
{
	const FPVector3 Direction = Rotate(M.Rot, MUZZLE_FORWARD);
	return ClassifyAttackDirection(-Direction.z, -Direction.x);
}

const FShipCannonConfig& ShipModel::CannonConfig(EPlayerAttackDirection Side) const
{
	const auto& C = GetType().CannonSettings;
	switch (Side)
	{
	case EPlayerAttackDirection::Front: return C.Front;
	case EPlayerAttackDirection::Left: return C.Left;
	case EPlayerAttackDirection::Right: return C.Right;
	default: return C.Rear;
	}
}

float ShipModel::GetDamageMultiplier(EShipHitFace Face) const
{
	const auto& D = GetType().DamageSettings;
	switch (Face)
	{
	case EShipHitFace::Front: return D.Front;
	case EShipHitFace::Rear: return D.Rear;
	case EShipHitFace::Left: return D.Left;
	case EShipHitFace::Right: return D.Right;
	case EShipHitFace::Top: return D.Top;
	case EShipHitFace::Bottom: return D.Bottom;
	default: return 1;
	}
}

FCannonStatus ShipModel::GetCannonStatus(EPlayerAttackDirection Side)
{
	FCannonStatus S;
	float Now = GetWorld()->GetGameTimer()->TotalTime();
	for (const auto& M : Muzzles)
	{
		if (GetMuzzleAttackDirection(M) != Side) continue;
		++S.TotalCount;
		float Wait = M.NextFireTime - Now;
		if (Wait <= 0 && !M.bReserved) ++S.ReadyCount;
		if (Wait <= 0) continue;
		S.AllReadyTime = (std::max)(S.AllReadyTime, Wait);
		if (S.NextReadyTime == 0 || Wait < S.NextReadyTime) S.NextReadyTime = Wait;
	}
	S.NextReadyProgress = 1 - S.NextReadyTime / (std::max)(0.001f, CannonConfig(Side).Cooldown);
	return S;
}

bool ShipModel::Ready(int Index)
{
	return IsCombatTarget() && Index >= 0 && Index < (int)Muzzles.size() && !Muzzles[Index].bReserved
		&& Muzzles[Index].NextFireTime <= GetWorld()->GetGameTimer()->TotalTime();
}

bool ShipModel::Reserve(int Index)
{
	if (!Ready(Index)) return false;
	Muzzles[Index].bReserved = true;
	return true;
}

void ShipModel::Release(int Index)
{
	if (Index >= 0 && Index < (int)Muzzles.size()) Muzzles[Index].bReserved = false;
}

void ShipModel::ResetCannons()
{
	for (auto& M : Muzzles) { M.NextFireTime = 0; M.bReserved = false; }
}

bool ShipModel::Solve(int Index, const FPVector3& Target, FPVector3& Pos, FPVector3& Dir)
{
	if (!Ready(Index)) return false;
	const auto& M = Muzzles[Index];
	const auto& C = CannonConfig(GetMuzzleAttackDirection(M));
	if (!CanAim(GetActorTransform(), M, Target, Pos, Dir)) return false;
	FPVector3 H = Target - Pos;
	H.y = 0;
	if (Pos.y < CannonBall::GetWaterY() || H.Length() > C.MaxRange || H.Length() < 0.001f || C.ProjectileSpeed <= 0 ||
		!CannonBall::CanReach(Pos, Target, C.ProjectileSpeed)) return false;
	Dir = CannonBall::ArcDir(Pos, Target, C.ProjectileSpeed);
	return true;
}

bool ShipModel::TryFireMuzzle(int Index, const FPVector3* Target, bool Reserved, unsigned Mark)
{
	if (Index < 0 || Index >= (int)Muzzles.size() || !Balls) return false;
	auto& M = Muzzles[Index];
	if (M.bReserved != Reserved) return false;
	Release(Index);
	if (!Ready(Index)) return false;
	const auto& C = CannonConfig(GetMuzzleAttackDirection(M));
	FPVector3 Pos, Dir;
	if (Target)
	{
		if (!Solve(Index, *Target, Pos, Dir)) return false;
	}
	else MuzzleWorld(GetActorTransform(), M, Pos, Dir);
	if (!Balls->Launch(Pos, Dir, MyTeam, C, Mark)) return false;
	M.NextFireTime = GetWorld()->GetGameTimer()->TotalTime() + C.Cooldown;
	if (FireFX) FireFX->Fire(HullPoint(Pos), Dir);
	return true;
}

int ShipModel::FireAttackDirection(EPlayerAttackDirection Direction)
{
	int Count = 0;
	for (int i = 0; i < (int)Muzzles.size(); ++i)
		if (GetMuzzleAttackDirection(Muzzles[i]) == Direction && TryFireMuzzle(i)) ++Count;
	return Count;
}

int ShipModel::Fire(API_KMCannon::ESide Side)
{
	if (Side == API_KMCannon::ESide::Left) return FireAttackDirection(EPlayerAttackDirection::Left);
	if (Side == API_KMCannon::ESide::Right) return FireAttackDirection(EPlayerAttackDirection::Right);
	int Count = 0;
	for (int i = 0; i < (int)Muzzles.size(); ++i) if (TryFireMuzzle(i)) ++Count;
	return Count;
}

void ShipModel::ChargeGlow(const FPVector3& MuzzlePos, float k)
{
	if (FireFX != nullptr) FireFX->Charge(HullPoint(MuzzlePos), k);
}

int ShipModel::FireAt(const FPVector3& Target)
{
	int Count = 0;
	auto Side = GetAttackDirection(Target - GetActorTransform().Location);
	for (int i = 0; i < (int)Muzzles.size(); ++i)
		if (GetMuzzleAttackDirection(Muzzles[i]) == Side && TryFireMuzzle(i, &Target)) ++Count;
	return Count;
}

bool ShipModel::RayHit(const FPVector3& From, const FPVector3& Dir, float& OutT)
{
	if (!IsShown()) return false;

	FPVector3 S = GetActorTransform().Scale;
	FPVector3 A = ToLocal(From), B = ToLocal(From + Dir);
	A = FPVector3(A.x / S.x, A.y / S.y, A.z / S.z) - HitBox.Origin;
	B = FPVector3(B.x / S.x, B.y / S.y, B.z / S.z) - HitBox.Origin;
	const float O[3] = { A.x, A.y, A.z };
	const float D[3] = { B.x - A.x, B.y - A.y, B.z - A.z };
	const float E[3] = { HitBox.BoxExtent.x, HitBox.BoxExtent.y, HitBox.BoxExtent.z };

	float tMin = 0.0f, tMax = FLT_MAX;
	for (int i = 0; i < 3; i++)
	{
		if (fabsf(D[i]) < 1e-6f)	//이 축과 나란함 : 상자 폭 밖이면 안 닿음
		{
			if (fabsf(O[i]) > E[i]) return false;
			continue;
		}
		float t1 = (-E[i] - O[i]) / D[i], t2 = (E[i] - O[i]) / D[i];
		if (t1 > t2) std::swap(t1, t2);
		tMin = (std::max)(tMin, t1);
		tMax = (std::min)(tMax, t2);
		if (tMin > tMax) return false;
	}
	OutT = tMin;
	return true;
}

bool ShipModel::NearestMuzzle(const FPVector3& P, const FPVector3* RayDir, FPVector3& OutPos)
{
	FTransform Ship = GetActorTransform();
	float Best = FLT_MAX;
	for (const Muzzle& M : Muzzles)
	{
		FPVector3 Pos, Dir;
		MuzzleWorld(Ship, M, Pos, Dir);
		FPVector3 D = Pos - P;
		if (RayDir != nullptr) D = D - *RayDir * (std::max)(0.0f, Dot(D, *RayDir));	//시선까지 수직 거리
		float L = D.Length();
		if (L < Best) { Best = L; OutPos = Pos; }
	}
	return Best < FLT_MAX;
}

void ShipModel::GetAimSides(const FPVector3& Target, bool& bLeft, bool& bRight)
{
	bLeft = bRight = false;
	auto Side = GetAttackDirection(Target - GetActorLocation());
	for (int i = 0; i < (int)Muzzles.size(); ++i)
	{
		FPVector3 Pos, Dir;
		if (GetMuzzleAttackDirection(Muzzles[i]) != Side || !Solve(i, Target, Pos, Dir)) continue;
		bLeft = Side == EPlayerAttackDirection::Left;
		bRight = Side == EPlayerAttackDirection::Right;
		return;
	}
}

//수평으로만 비교 : 포신이 조금 들려 있어도 같은 쪽이면 쏨
bool ShipModel::CanAim(const FTransform& Ship, const Muzzle& M, const FPVector3& Target, FPVector3& OutPos, FPVector3& OutDir) const
{
	MuzzleWorld(Ship, M, OutPos, OutDir);
	FPVector3 To = Target - OutPos;	To.y = 0;
	FPVector3 Flat = OutDir;		Flat.y = 0;
	if (To.Length() < 0.001f || Flat.Length() < 0.001f) return false;
	return Dot(Flat.Normalize(), To.Normalize()) >= FireArc;
}

//월드 = 부모(배) * 로컬 : 엔진 FPSceneComponent 와 같은 순서
void ShipModel::MuzzleWorld(const FTransform& Ship, const Muzzle& M, FPVector3& OutPos, FPVector3& OutDir) const
{
	FPVector3 Scaled(M.Pos.x * Ship.Scale.x, M.Pos.y * Ship.Scale.y, M.Pos.z * Ship.Scale.z);
	OutPos = Ship.Location + Rotate(Ship.QuaternionRotation, Scaled);
	OutDir = Rotate(Ship.QuaternionRotation * M.Rot, MUZZLE_FORWARD).Normalize();
}

//////////////////////////////////////////////////////////////////////////////
//
// 부력 : 설정은 JSON 이 아니라 각 ShipModel_<Id>.cpp 의 FShipType::Buoyancy 에 하드 코딩됨
//
//////////////////////////////////////////////////////////////////////////////

void ShipModel::LoadBuoyancyPoints()
{
	const auto& Type = GetType();
	const FShipBuoyancy& Config = Type.Buoyancy;
	const auto Mount = RootComponent->GetRelativeTransform();
	const auto ModelToShip = MatrixScaling(Mount.Scale) * MatrixRotationQuaternion(FromEuler(BaseRotation))
		* MatrtixTranslation(Mount.Location);

	//하드 코딩된 모델 기준 삼각형이 이루는 평평한 상자의 네 모서리를 배 기준으로 옮겨 최소 · 최대를 구함 (메쉬 경계는 계산하지 않음)
	//Yaw 가 180 이면 앞뒤 · 좌우가 뒤집히므로, 옮긴 뒤 다시 최소 · 최대로 앞 · 뒤왼쪽 · 뒤오른쪽을 고름
	const FPVector3 Corners[4] =
	{
		{ Config.BackLeft.x, Config.BackLeft.y, Config.BackLeft.z },
		{ Config.BackLeft.x, Config.BackLeft.y, Config.Front.z },
		{ Config.BackRight.x, Config.BackLeft.y, Config.BackLeft.z },
		{ Config.BackRight.x, Config.BackLeft.y, Config.Front.z },
	};
	FPVector3 Min = TransformCoord(Corners[0], ModelToShip);
	FPVector3 Max = Min;
	for (int i = 1; i < 4; ++i)
	{
		const FPVector3 P = TransformCoord(Corners[i], ModelToShip);
		Min = { (std::min)(Min.x, P.x), (std::min)(Min.y, P.y), (std::min)(Min.z, P.z) };
		Max = { (std::max)(Max.x, P.x), (std::max)(Max.y, P.y), (std::max)(Max.z, P.z) };
	}
	const float CenterX = (Min.x + Max.x) * 0.5f;

	auto& Points = BuoyancyPoints;
	Points[0].BaseLocalPosition = {CenterX, Min.y, Max.z};
	Points[1].BaseLocalPosition = Min;
	Points[2].BaseLocalPosition = {Max.x, Min.y, Min.z};

	//무게 중심 : 하드 코딩된 값이 없으면 부력 점 세 개의 평균 + 흘수 절반 (나머지 설정은 SetupBuoyancy 가 Config 에서 바로 넘김)
	BuoyancyCenterOfMass = (Points[0].BaseLocalPosition + Points[1].BaseLocalPosition
		+ Points[2].BaseLocalPosition) * (1.0f / 3);
	BuoyancyCenterOfMass.y += Config.ReferenceDraft * 0.5f;
	if (Config.bCustomCenterOfMass) BuoyancyCenterOfMass = Config.CenterOfMass;

	Points[0].OffsetX = Config.FrontOffset.x;		Points[0].OffsetZ = Config.FrontOffset.y;
	Points[1].OffsetX = Config.BackLeftOffset.x;	Points[1].OffsetZ = Config.BackLeftOffset.y;
	Points[2].OffsetX = Config.BackRightOffset.x;	Points[2].OffsetZ = Config.BackRightOffset.y;

	//부력 기준점 : 선체 StaticMesh 의 "BuoyancyPivot" 소켓 (StaticMesh 의 GetSocketTransform 과 같은 Mesh 기준 Transform)
	//메쉬 기준 소켓 위치에 메쉬가 모델 Root 에서 떨어진 만큼(Type.Offset)을 더한 뒤 배 기준으로 옮김
	//월드 Transform 이 아니라 메쉬 기준 값을 쓰는 이유 : BeginPlay 시점에는 주인과 모델 계층의 월드 Transform 이 아직 서로 맞지 않고, 기울기가 걸린 뒤에는 월드 값이 같이 움직이기 때문
	BuoyancyPivot = Mount.Location;
	bool bFoundPivot = false;
	if (!PivotMeshName.empty())
	{
		auto* PivotAssets = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
		for (const auto& Socket : PivotAssets->GetStaticMeshData(PivotMeshName).Sockets)
		{
			if (Socket.SocketName != "BuoyancyPivot") continue;
			const FPVector3 InModel = FPVector3(Socket.Location_x, Socket.Location_y, Socket.Location_z) + Type.Offset;
			BuoyancyPivot = TransformCoord(InModel, ModelToShip);
			bFoundPivot = true;
			break;
		}
	}
	if (!bFoundPivot) std::cout << "[ShipModel] BuoyancyPivot 소켓이 없어 모델 원점을 부력 기준점으로 사용 : " << Type.Id << std::endl;

	bHasBuoyancyPoints = true;
}

void ShipModel::SetupBuoyancy(FPBuoyancyComponent& Buoyancy) const
{
	if (!bHasBuoyancyPoints)
	{
		Buoyancy.ClearBuoyancyPoints();
		return;
	}

	const FShipBuoyancy& Config = GetType().Buoyancy;
	Buoyancy.SetBuoyancyPoints(BuoyancyPoints);
	Buoyancy.SetBuoyancyPivot(BuoyancyPivot);
	Buoyancy.SetReferenceDraft(Config.ReferenceDraft);
	Buoyancy.SetCenterOfMass(BuoyancyCenterOfMass);
	Buoyancy.SetInertiaScale(Config.InertiaScale);
	Buoyancy.SetPointScale(Config.PointScale);
	Buoyancy.SetMaxPitchDegrees(Config.MaxPitchDegrees);
	Buoyancy.SetMaxRollDegrees(Config.MaxRollDegrees);
	Buoyancy.ResetMotion();
}

bool ShipModel::GetBowWaveSocket(FTransform& OutWorld) const
{
	if (BowWaveMesh == nullptr) return false;
	OutWorld = BowWaveMesh->GetSocketTransform("BowWave");
	return true;
}

void ShipModel::ApplyBuoyancyTilt(float Roll, float Pitch, const FPVector3& BuoyancyRotation)
{
	//시각적 기울기 한계는 이 배 종류의 하드 코딩 설정 (부력 컴포넌트의 물리 한계와 같은 값). 부력점이 없으면 제한하지 않음
	const FShipBuoyancy& Limit = GetType().Buoyancy;
	if (bHasBuoyancyPoints) Roll = Clamp(Roll, -Limit.MaxRollDegrees, Limit.MaxRollDegrees);
	const auto WaveTilt = FromEuler(BuoyancyRotation);	//Euler 를 더하지 않고 회전으로 바꿔 기존 순서대로 곱함
	const auto Base = FromEuler(BaseRotation);
	//입력만으로 SetRoll 했을 때의 자세를 모델 장착 기준 좌표계에서 그대로 맞춤
	const auto InputPose = FromEuler({BaseRotation.x + Pitch, BaseRotation.y, BaseRotation.z + Roll});
	auto Tilt = WaveTilt * (InputPose * Conjugate(Base));
	if (bHasBuoyancyPoints)
	{
		//바다가 꺼져 있어 풀이기가 기울기를 주지 않을 때도 조향 기울기를 제한함
		auto Euler = Tilt.ToEuler();
		if (std::abs(Euler.x) > Limit.MaxPitchDegrees || std::abs(Euler.z) > Limit.MaxRollDegrees)
		{
			Euler.x = Clamp(Euler.x, -Limit.MaxPitchDegrees, Limit.MaxPitchDegrees);
			Euler.z = Clamp(Euler.z, -Limit.MaxRollDegrees, Limit.MaxRollDegrees);
			Tilt = FromEuler(Euler);
		}
	}
	RootComponent->SetRelativeRotation((Tilt * Base).ToEuler());
}

bool ShipModel::IsRamming() const
{
	return PlayerOwner && PlayerOwner->IsRamming();
}

namespace
{
	struct HullBox
	{
		FPVector3 Center, Axis[3], Extent;
		explicit HullBox(ShipModel& Model)
		{
			auto T = Model.GetActorTransform();
			const auto& Bounds = Model.GetHitBox();
			Center = T.Location + Rotate(T.QuaternionRotation, Bounds.Origin * T.Scale);
			Extent = Bounds.BoxExtent * T.Scale;
			Axis[0] = Rotate(T.QuaternionRotation, FPVector3(1, 0, 0));
			Axis[1] = Rotate(T.QuaternionRotation, FPVector3(0, 1, 0));
			Axis[2] = Rotate(T.QuaternionRotation, FPVector3(0, 0, 1));
		}

		float Radius(const FPVector3& N) const
		{
			return fabsf(Dot(N, Axis[0]) * Extent.x) + fabsf(Dot(N, Axis[1]) * Extent.y)
				+ fabsf(Dot(N, Axis[2]) * Extent.z);
		}

		EShipHitFace Face(const FPVector3& N) const
		{
			float X = Dot(N, Axis[0]), Y = Dot(N, Axis[1]), Z = Dot(N, Axis[2]);
			if (fabsf(Y) > (std::max)(fabsf(X), fabsf(Z))) return Y > 0 ? EShipHitFace::Top : EShipHitFace::Bottom;
			if (fabsf(X) > fabsf(Z)) return X > 0 ? EShipHitFace::Left : EShipHitFace::Right;
			return Z < 0 ? EShipHitFace::Front : EShipHitFace::Rear;
		}
	};
}

// 두 선체의 면 법선 6개와 모서리 외적 9개에서 겹치는 시간 구간의 교집합을 구한다.
bool ShipModel::SweepHull(ShipModel& Target, const FPVector3& Delta, Contact& Hit, float Margin)
{
	HullBox A(*this), B(Target);
	FPVector3 Gap = B.Center - A.Center;
	if (Gap.Length() > A.Extent.Length() + B.Extent.Length() + Delta.Length() + Margin) return false;
	float Enter = 0, Exit = 1, Depth = 1e9f;
	FPVector3 Nearest, Normal;
	auto Test = [&](FPVector3 N)
	{
		if (N.Length() < 0.0001f) return true;
		N = N.Normalize();
		float R = A.Radius(N) + B.Radius(N) + Margin;
		float P = Dot(Gap, N), Speed = Dot(Delta, N);
		float D = R - fabsf(P);
		if (D < Depth) { Depth = D; Nearest = N * (P < 0 ? -1.0f : 1.0f); }
		if (fabsf(Speed) < 0.000001f) return D >= 0;
		float Start = (P - R) / Speed, End = (P + R) / Speed;
		if (Start > End) std::swap(Start, End);
		if (Start > Enter) { Enter = Start; Normal = N * (Speed > 0 ? 1.0f : -1.0f); }
		Exit = (std::min)(Exit, End);
		return Enter <= Exit;
	};
	for (int i = 0; i < 3; ++i)
	{
		if (!Test(A.Axis[i]) || !Test(B.Axis[i])) return false;
		for (const auto& Axis : B.Axis) if (!Test(Cross(A.Axis[i], Axis))) return false;
	}
	Hit.Time = Enter;
	Hit.Overlap = Depth >= 0;
	Hit.Normal = Hit.Overlap ? Nearest : Normal;
	Hit.Own = A.Face(Hit.Normal);
	Hit.Other = B.Face(Hit.Normal * -1.0f);
	return true;
}

bool ShipModel::SweepHitTest(const FPVector3& From, const FPVector3& To, float Radius, FShipHitResult& OutHit)
{
	if (!IsCombatTarget()) return false;
	auto Scale = GetActorTransform().Scale;
	const auto& Box = HitBox;
	FPVector3 A = ToLocal(From) - Box.Origin * Scale;
	FPVector3 D = ToLocal(To) - Box.Origin * Scale - A;
	FPVector3 E = Box.BoxExtent * Scale;
	float Enter = 0, Exit = 1;
	auto Side = EShipHitFace::Unknown;
	auto Slab = [&](float P, float V, float Extent, EShipHitFace Negative, EShipHitFace Positive)
	{
		float R = fabsf(Extent) + Radius;
		if (fabsf(V) < 0.000001f) return fabsf(P) <= R;
		float Near = (-R - P) / V, Far = (R - P) / V;
		if (Near > Far) std::swap(Near, Far);
		if (Near >= Enter) { Enter = Near; Side = V > 0 ? Negative : Positive; }
		Exit = (std::min)(Exit, Far);
		return Enter <= Exit;
	};
	if (!Slab(A.z, D.z, E.z, EShipHitFace::Front, EShipHitFace::Rear)
		|| !Slab(A.x, D.x, E.x, EShipHitFace::Right, EShipHitFace::Left)
		|| !Slab(A.y, D.y, E.y, EShipHitFace::Bottom, EShipHitFace::Top)) return false;
	OutHit = { From + (To - From) * Enter, Side, Enter };
	return true;
}
