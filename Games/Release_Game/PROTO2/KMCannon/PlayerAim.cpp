#include "PlayerAim.h"
#include "../Ship.h"
#include "ShipModel.h"
#include "TargetFire.h"
#include "CannonBall.h"
#include "ForestPearlEngine/Utility/FPGameplayStatics.h"
#include "ForestPearlEngine/FPStaticMeshComponent.h"
#include "ForestPearlEngine/FPMaterialInterface.h"
#include "ForestPearlEngine/FPAssetManager.h"
#include "ForestPearlEngine/FPGameInstance.h"
#include <Windows.h>
#include <vector>
#include <cmath>

namespace
{
	//키 (키 JSON 없이 여기 한 곳에 모음)
	const int KEY_MODE_CYCLE = 0;		//발사 모드 순환 : 키 비움 (기능은 남김, 다른 키를 넣으면 다시 동작). 0 = 안 씀
	const int KEY_SCREEN_HOLD = VK_TAB;	//누르는 동안 화면 중심 모드 (Tab + Space = 화면 중심 발사)
	const int KEY_AIM = VK_LSHIFT;		//누르는 동안 조준 상태 (타겟 모드에서만)
	const int KEY_SNAP_ENEMY = 'F';		//조준 중 왼Shift + F : 고른 타겟을 보는 쪽 적 뱃머리로

	//타겟
	const bool  TARGET_ALWAYS_SHOW = true;	//테스트용 : 조준 안 할 때도 타겟 4개 보이기. 나중에 false = 조준할 때 그쪽 하나만
	const float TARGET_DEFAULT_DIST = 20.0f;	//처음 위치 : 배 피벗에서 앞 · 뒤 · 왼쪽 · 오른쪽으로 이만큼 (m)
	//배 피벗에서 이보다 멀리 못 감 = 포탄 최대 사거리 (속도² / 중력). 사거리는 CannonBall.cpp AMMO 의 Speed 로 바꿈
	float MaxDist() { float V = CannonBall::GetSpeed(); return V * V / CannonBall::GetGravity() * 0.98f; }
	const float TARGET_Y = 0.0f;				//타겟 높이 = 수면 (CannonBall 의 WATER_Y)
	const float TARGET_MOVE_SPEED = 15.0f;		//왼Shift + WASD 이동 속도 (m/s)
	const float TARGET_SIZE = 0.8f;				//구슬 크기 (지름, m)
	const float TARGET_SIZE_ACTIVE = 1.4f;		//고른 타겟은 크게
	const float ENEMY_FIND_COS = 0.866f;		//카메라 앞 ±30° 안의 적만 "보는 쪽 적"
	//타겟 색 : 0 = 평소 흰색, 1 = 적 배 상자와 겹침 빨강, 2 = 사거리 끝이라 더 못 감 노랑, 3 = 적과 겹쳤지만 그쪽을 쏠 포가 없음 진한 회색 (적과 겹치면 빨강 · 회색이 먼저)
	enum { COLOR_NORMAL, COLOR_ON_ENEMY, COLOR_MAX_RANGE, COLOR_CANT_FIRE };
	const float TARGET_ALPHA = 0.7f;	//구슬 불투명도 (0 = 안 보임 ~ 1 = 불투명). AimMarkMaterial 이 반투명(BS_FX_ALPHA)이라 BaseColor.a 가 그대로 쓰임
	const float TARGET_ALPHA_CANT_FIRE = 0.9f;	//진한 회색 구슬은 바다 위에서 잘 보이게 더 불투명
	const FPVector4 MARK_COLORS[] = { { 1.0f, 1.0f, 1.0f, TARGET_ALPHA }, { 1.0f, 0.05f, 0.05f, TARGET_ALPHA }, { 1.0f, 0.85f, 0.0f, TARGET_ALPHA }, { 0.15f, 0.15f, 0.15f, TARGET_ALPHA_CANT_FIRE } };

	//포물선 점선 (배 피벗 → 고른 타겟)
	const float ARC_DOT_ALPHA = 0.5f;	//구슬 불투명도 (0 = 안 보임 ~ 1 = 불투명). AimMarkMaterial 이 반투명(BS_FX_ALPHA)이라 BaseColor.a 가 그대로 쓰임
	const float ARC_DOT_SIZE = 0.25f;			//보통 점 지름 (m)
	const float ARC_DOT_SIZE_HIT = 0.45f;		//적 배 상자 안 점은 크게
	const FPVector4 ARC_COLOR = { 1.0f, 0.6f, 0.5f, ARC_DOT_ALPHA };		//보통 : 옅은 빨강
	const FPVector4 ARC_COLOR_HIT = { 0.75f, 0.0f, 0.0f, ARC_DOT_ALPHA };	//적 배 상자 안 : 진한 빨강

	bool IsKeyHeld(int VKey)
	{
		return VKey != 0 && (GetAsyncKeyState(VKey) & 0x8000) != 0;	//0 = 비운 키 → 항상 안 눌림
	}

	FPVector3 Flat(FPVector3 v) { v.y = 0; return v; }
}

void PlayerAim::Init(Ship* InOwner, FPSceneComponent* Root)
{
	Owner = InOwner;
	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	//앞 · 뒤 · 왼쪽 · 오른쪽 (처음 배는 +z 를 봄)
	const FPVector3 DIR[TARGET_COUNT] = { { 0, 0, 1 }, { 0, 0, -1 }, { -1, 0, 0 }, { 1, 0, 0 } };
	for (int i = 0; i < TARGET_COUNT; i++)
	{
		Offsets[i] = DIR[i] * TARGET_DEFAULT_DIST;
		Marks[i] = new FPStaticMeshComponent(Owner, "Sphere_StaticMesh");
		Marks[i]->SetupAttachment(Root);
		Marks[i]->SetActive(false);

		//구슬마다 따로 : 색이 하나씩 바뀜. AimMarkMaterial = 조명 없이 한 색 + 항상 맨 앞 (AimMarkPixelShader)
		Mats[i] = AssetManager->MakeMaterial("AimMarkMaterial");
		if (Mats[i] != nullptr)
		{
			Marks[i]->SetMaterial(Mats[i]);
			SetMarkColor(i, COLOR_NORMAL);
		}
	}

	//포물선 점 : 색 두 가지만 있으면 돼서 머티리얼 두 개를 점끼리 같이 씀
	ArcLight = AssetManager->MakeMaterial("AimMarkMaterial");
	ArcDark = AssetManager->MakeMaterial("AimMarkMaterial");
	if (ArcLight != nullptr) ArcLight->SetParameter(FPShaderType::PS, "MaterialConstBuffer", "Material.BaseColor", ARC_COLOR);
	if (ArcDark != nullptr) ArcDark->SetParameter(FPShaderType::PS, "MaterialConstBuffer", "Material.BaseColor", ARC_COLOR_HIT);
	for (FPStaticMeshComponent*& d : ArcDots)
	{
		d = new FPStaticMeshComponent(Owner, "Sphere_StaticMesh");
		d->SetupAttachment(Root);
		d->SetActive(false);
	}
}

void PlayerAim::Update(float dTime, const FPVector3& CamPos, const FPVector3& CamForward)
{
	//KEY_MODE_CYCLE : 누른 순간 한 번 모드 바꾸기 (지금은 키 비움)
	bool bHeld = IsKeyHeld(KEY_MODE_CYCLE);
	if (bHeld && !bCycleHeld)
	{
		Mode = (EFireMode)(((int)Mode + 1) % (int)EFireMode::COUNT);
	}
	bCycleHeld = bHeld;
	if (Owner == nullptr) return;

	//조준 상태 : 타겟 · 혼합 모드에서 왼Shift 누르는 동안. 누른 순간 처음 위치는 PlaceOnAimStart
	EFireMode M = GetMode();
	bool bWasAiming = bAiming;
	bAiming = (M == EFireMode::Target || M == EFireMode::Mixed) && IsKeyHeld(KEY_AIM);
	if (!bAiming) Active = PickByCamera(CamForward);
	if (bAiming && !bWasAiming) PlaceOnAimStart(CamForward);	//왼Shift 누른 순간 : 처음 위치 정하기

	//왼Shift + F : 누른 순간 한 번, 보는 쪽 적이 있으면 그 뱃머리로 (없으면 그대로)
	bool bSnap = bAiming && IsKeyHeld(KEY_SNAP_ENEMY);
	if (bSnap && !bSnapHeld)
	{
		FPVector3 Bow;
		if (FindEnemyBow(CamForward, Bow)) Offsets[Active] = Bow;
	}
	bSnapHeld = bSnap;

	//왼Shift + WASD : 카메라 기준으로 고른 타겟 이동
	if (bAiming)
	{
		FPVector3 F = Flat(CamForward);
		if (F.Length() > 0.001f)
		{
			F = F.Normalize();
			FPVector3 R(F.z, 0, -F.x);	//카메라 오른쪽
			float Fw = (IsKeyHeld('W') ? 1.0f : 0.0f) - (IsKeyHeld('S') ? 1.0f : 0.0f);
			float Rt = (IsKeyHeld('D') ? 1.0f : 0.0f) - (IsKeyHeld('A') ? 1.0f : 0.0f);
			FPVector3& O = Offsets[Active];
			O = O + (F * Fw + R * Rt) * (TARGET_MOVE_SPEED * dTime);
			if (O.Length() > MaxDist()) O = O.Normalize() * MaxDist();
		}
	}

	//같은 적을 다시 조준할 때 쓰도록 : 그 적 기준 구슬 위치를 기억
	if (bAiming && LastEnemy != nullptr)
		LastEnemyOffset = Flat(Owner->GetActorTransform().Location + Offsets[Active] - LastEnemy->GetActorTransform().Location);

	//구슬 놓기 : 배 회전을 안 따라가게 월드 위치 → 배 기준 위치로 되돌려서 넣음
	FTransform T = Owner->GetActorTransform();
	FPQuaternion Inv = Conjugate(T.QuaternionRotation);
	//보이기 : 조준 중 = 고른 하나. 아니면 타겟 모드만 4개 (혼합 모드는 Space 가 보는 쪽으로 쏘니 숨김)
	bool bModeShow = M == EFireMode::Target || bAiming;
	std::vector<ShipModel*> Enemies;
	if (bModeShow) CollectEnemies(Enemies);
	ShipModel* Model = Owner->GetModel();
	for (int i = 0; i < TARGET_COUNT; i++)
	{
		bool bShow = bModeShow && (bAiming ? i == Active : TARGET_ALWAYS_SHOW);
		Marks[i]->SetActive(bShow);
		if (!bShow) continue;

		FPVector3 World = T.Location + Offsets[i];
		World.y = TARGET_Y;
		FPVector3 L = Rotate(Inv, World - T.Location);
		L = FPVector3(L.x / T.Scale.x, L.y / T.Scale.y, L.z / T.Scale.z);
		float Size = (i == Active ? TARGET_SIZE_ACTIVE : TARGET_SIZE) / T.Scale.x;
		Marks[i]->SetRelativeLocation(L);
		Marks[i]->SetRelativeScale3D({ Size, Size, Size });

		//적 배 상자와 겹치면 빨강 (구슬 반지름 = 지름 / 2)
		float Radius = (i == Active ? TARGET_SIZE_ACTIVE : TARGET_SIZE) * 0.5f;
		bool bMaxRange = Offsets[i].Length() >= MaxDist() - 0.01f;
		//적과 겹쳐도 포구 방향 때문에 그쪽을 쏠 포가 없으면 회색 (실제 발사와 같은 판정 TargetFire::Count)
		bool bCanFire = Model != nullptr && TargetFire::Count(*Model, World) > 0;
		int Color = IsOnEnemy(World, Radius, Enemies) ? (bCanFire ? COLOR_ON_ENEMY : COLOR_CANT_FIRE) : bMaxRange ? COLOR_MAX_RANGE : COLOR_NORMAL;
		SetMarkColor(i, Color);
	}

	UpdateArc(bModeShow, Enemies);
}

//배 회전을 안 따라가게 : 월드 위치 → 배 기준 위치로 되돌려서 넣음
void PlayerAim::Place(FPStaticMeshComponent* Mesh, const FPVector3& World, float Size)
{
	FTransform T = Owner->GetActorTransform();
	FPVector3 L = Rotate(Conjugate(T.QuaternionRotation), World - T.Location);
	L = FPVector3(L.x / T.Scale.x, L.y / T.Scale.y, L.z / T.Scale.z);
	Size /= T.Scale.x;
	Mesh->SetRelativeLocation(L);
	Mesh->SetRelativeScale3D({ Size, Size, Size });
}

void PlayerAim::UpdateArc(bool bShow, const std::vector<ShipModel*>& Enemies)
{
	ShipModel* Model = Owner->GetModel();
	FPVector3 Target = GetTarget();
	FPVector3 Pos = Owner->GetActorTransform().Location;	//시작 = 배 피벗 (실제 포탄은 각 포구에서 나감)
	FPVector3 Vel;
	if (!bShow || Model == nullptr || !TargetFire::GetArc(*Model, Pos, Target, Vel))	//뒤 (베럴) = 쏠 포 없음 → 안 그림
	{
		for (FPStaticMeshComponent* d : ArcDots) d->SetActive(false);
		return;
	}

	//타겟까지 걸리는 시간을 ARC_DOTS 칸으로 나눠 점 찍기 (포탄과 같은 식 : 시작 + 속도 × t − ½ 중력 t²)
	FPVector3 H = Target - Pos;	H.y = 0;
	FPVector3 HV = Vel;	HV.y = 0;
	float Time = HV.Length() > 0.001f ? H.Length() / HV.Length() : 0.0f;
	float G = CannonBall::GetGravity();
	for (int i = 0; i < ARC_DOTS; i++)
	{
		float t = Time * (i + 1) / ARC_DOTS;
		FPVector3 P = Pos + Vel * t + FPVector3(0, -0.5f * G * t * t, 0);

		bool bHit = false;	//포탄이 실제로 맞는 판정과 같은 상자 (CannonBall · HitTest)
		for (ShipModel* s : Enemies)
		{
			if (s->HitTest(P, 0.0f)) { bHit = true; break; }
		}
		FPMaterialInterface* M = bHit ? ArcDark : ArcLight;
		if (M != nullptr) ArcDots[i]->SetMaterial(M);
		ArcDots[i]->SetActive(true);
		Place(ArcDots[i], P, bHit ? ARC_DOT_SIZE_HIT : ARC_DOT_SIZE);
	}
}

void PlayerAim::SetMarkColor(int Index, int Color)
{
	if (Mats[Index] == nullptr || MarkColor[Index] == Color) return;	//바뀔 때만
	MarkColor[Index] = Color;
	Mats[Index]->SetParameter(FPShaderType::PS, "MaterialConstBuffer", "Material.BaseColor", MARK_COLORS[Color]);
}

void PlayerAim::CollectEnemies(std::vector<ShipModel*>& Out) const
{
	std::vector<FPActor*> Found;
	FPGameplayStatics::GetAllActorsOfClass(Owner->GetWorld(), "ShipModel", Found);
	for (FPActor* a : Found)
	{
		ShipModel* s = static_cast<ShipModel*>(a);
		if (s->GetTeam() == ETeam::Enemy && s->IsShown()) Out.push_back(s);
	}
}

//타겟은 수면(y = 0)에 있고 배 상자는 위아래로 어디까지인지 배마다 달라서, 높이는 상자 가운데로 올려 위에서 본 겹침만 봄
//ponytail: 높이를 올릴 때 배 기울기(롤)는 무시. 많이 기운 배에선 가장자리 판정이 조금 어긋남
bool PlayerAim::IsOnEnemy(const FPVector3& World, float Radius, const std::vector<ShipModel*>& Enemies) const
{
	for (ShipModel* s : Enemies)
	{
		FTransform E = s->GetActorTransform();
		FPVector3 P = World;
		P.y = E.Location.y + s->GetHitBox().Origin.y * E.Scale.y;
		if (s->HitTest(P, Radius)) return true;
	}
	return false;
}

ShipModel* PlayerAim::FindLookEnemy(const FPVector3& CamForward) const
{
	FPVector3 F = Flat(CamForward);
	if (F.Length() < 0.001f) return nullptr;
	F = F.Normalize();
	FPVector3 Me = Owner->GetActorTransform().Location;

	std::vector<ShipModel*> Enemies;
	CollectEnemies(Enemies);
	ShipModel* Found = nullptr;
	float Best = 1e30f;
	for (ShipModel* s : Enemies)
	{
		FPVector3 To = Flat(s->GetActorTransform().Location - Me);
		float Dist = To.Length();
		if (Dist < 0.001f || Dot(To * (1.0f / Dist), F) < ENEMY_FIND_COS || Dist >= Best) continue;
		Best = Dist;
		Found = s;
	}
	return Found;
}

bool PlayerAim::FindEnemyBow(const FPVector3& CamForward, FPVector3& OutOffset)
{
	ShipModel* s = FindLookEnemy(CamForward);
	if (s == nullptr) return false;

	//뱃머리 = 적 위치 + 적 앞방향 × 상자 앞끝
	FTransform E = s->GetActorTransform();
	const FPBoxSphereBounds& B = s->GetHitBox();
	FPVector3 Fwd = Flat(Rotate(E.QuaternionRotation, FPVector3(0, 0, 1)));
	if (Fwd.Length() < 0.001f) return false;
	OutOffset = Flat(E.Location + Fwd.Normalize() * ((B.Origin.z + B.BoxExtent.z) * E.Scale.z) - Owner->GetActorTransform().Location);
	if (OutOffset.Length() > MaxDist()) OutOffset = OutOffset.Normalize() * MaxDist();
	LastEnemy = s;
	return true;
}

//보는 쪽 적이 있으면 : 지난번과 같은 적 = 그 적 기준 지난 자리, 다른 적 = 적 상자 가운데
//없으면 : 카메라 쪽으로 사거리 끝
void PlayerAim::PlaceOnAimStart(const FPVector3& CamForward)
{
	FPVector3 Me = Owner->GetActorTransform().Location;
	FPVector3& O = Offsets[Active];
	ShipModel* s = FindLookEnemy(CamForward);
	if (s != nullptr)
	{
		FTransform E = s->GetActorTransform();
		if (s == LastEnemy) O = Flat(E.Location + LastEnemyOffset - Me);
		else
		{
			FPVector3 C = s->GetHitBox().Origin;
			C = FPVector3(C.x * E.Scale.x, C.y * E.Scale.y, C.z * E.Scale.z);
			O = Flat(E.Location + Rotate(E.QuaternionRotation, C) - Me);
		}
		LastEnemy = s;
	}
	else
	{
		FPVector3 F = Flat(CamForward);
		if (F.Length() > 0.001f) O = F.Normalize() * MaxDist();
		LastEnemy = nullptr;
	}
	if (O.Length() > MaxDist()) O = O.Normalize() * MaxDist();
}

int PlayerAim::PickByCamera(const FPVector3& CamForward) const
{
	FPVector3 F = Flat(CamForward);
	if (F.Length() < 0.001f) return Active;
	F = F.Normalize();
	int Best = Active;
	float BestDot = -2.0f;
	for (int i = 0; i < TARGET_COUNT; i++)
	{
		FPVector3 O = Flat(Offsets[i]);
		if (O.Length() < 0.001f) continue;
		float d = Dot(O.Normalize(), F);
		if (d > BestDot) { BestDot = d; Best = i; }
	}
	return Best;
}

FPVector3 PlayerAim::GetTarget() const
{
	if (Owner == nullptr) return {};
	FPVector3 P = Owner->GetActorTransform().Location + Offsets[Active];
	P.y = TARGET_Y;
	return P;
}

EFireMode PlayerAim::GetMode() const
{
	if (IsKeyHeld(KEY_SCREEN_HOLD))
	{
		return EFireMode::Screen;
	}
	return Mode;
}

bool PlayerAim::FiresAtTarget() const
{
	EFireMode M = GetMode();
	return M == EFireMode::Target || (M == EFireMode::Mixed && bAiming);
}

const wchar_t* PlayerAim::GetModeName(EFireMode M)
{
	static const wchar_t* NAME[] = { L"혼합", L"기본", L"타겟", L"자동", L"화면" };
	static_assert(sizeof(NAME) / sizeof(NAME[0]) == (int)EFireMode::COUNT, "NAME 줄 수 = EFireMode 개수");
	return NAME[(int)M];
}