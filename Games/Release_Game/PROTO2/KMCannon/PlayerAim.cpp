#include "PlayerAim.h"
#include "../Ship.h"
#include "ShipModel.h"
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
	const int KEY_MODE_CYCLE = VK_TAB;	//Tab : 발사 모드 순환 (오른Shift + T = 카메라 1인칭 ↔ 3인칭, Input_Camera)
	const int KEY_SCREEN_HOLD = 'Q';	//누르는 동안 화면 중심 모드 (왼Ctrl + Q = 카메라 피벗 조정이라 그때는 무시)
	const int KEY_AIM = VK_LSHIFT;		//누르는 동안 조준 상태 (타겟 모드에서만)
	const int KEY_SNAP_ENEMY = 'F';		//조준 중 왼Shift + F : 고른 타겟을 보는 쪽 적 뱃머리로

	//타겟
	const bool  TARGET_ALWAYS_SHOW = true;	//테스트용 : 조준 안 할 때도 타겟 4개 보이기. 나중에 false = 조준할 때 그쪽 하나만
	const float TARGET_DEFAULT_DIST = 20.0f;	//처음 위치 : 배 피벗에서 앞 · 뒤 · 왼쪽 · 오른쪽으로 이만큼 (m)
	const float TARGET_MAX_DIST = 40.0f;		//배 피벗에서 이보다 멀리 못 감 (포탄 최대 사거리 ≈ 속도² / 중력 = 40.8 m)
	const float TARGET_Y = 0.0f;				//타겟 높이 = 수면 (CannonBall 의 WATER_Y)
	const float TARGET_MOVE_SPEED = 15.0f;		//왼Shift + WASD 이동 속도 (m/s)
	const float TARGET_SIZE = 0.8f;				//구슬 크기 (지름, m)
	const float TARGET_SIZE_ACTIVE = 1.4f;		//고른 타겟은 크게
	const float ENEMY_FIND_COS = 0.866f;		//카메라 앞 ±30° 안의 적만 "보는 쪽 적"
	const FPVector4 TARGET_COLOR = { 1.0f, 1.0f, 1.0f, 1.0f };			//평소 : 흰색
	const FPVector4 TARGET_COLOR_ON_ENEMY = { 1.0f, 0.05f, 0.05f, 1.0f };	//적 배 상자와 겹침 : 빨강

	bool IsKeyHeld(int VKey)
	{
		return (GetAsyncKeyState(VKey) & 0x8000) != 0;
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
			SetMarkColor(i, false);
		}
	}
}

void PlayerAim::Update(float dTime, const FPVector3& CamPos, const FPVector3& CamForward)
{
	//Tab : 누른 순간 한 번 모드 바꾸기
	bool bHeld = IsKeyHeld(KEY_MODE_CYCLE);
	if (bHeld && !bCycleHeld)
	{
		Mode = (EFireMode)(((int)Mode + 1) % (int)EFireMode::COUNT);
	}
	bCycleHeld = bHeld;
	if (Owner == nullptr) return;

	//조준 상태 : 타겟 · 혼합 모드에서 왼Shift 누르는 동안. 조준을 시작해도 타겟은 놓았던 위치 그대로
	EFireMode M = GetMode();
	bAiming = (M == EFireMode::Target || M == EFireMode::Mixed) && IsKeyHeld(KEY_AIM);
	if (!bAiming) Active = PickByCamera(CamForward);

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
			if (O.Length() > TARGET_MAX_DIST) O = O.Normalize() * TARGET_MAX_DIST;
		}
	}

	//구슬 놓기 : 배 회전을 안 따라가게 월드 위치 → 배 기준 위치로 되돌려서 넣음
	FTransform T = Owner->GetActorTransform();
	FPQuaternion Inv = Conjugate(T.QuaternionRotation);
	//보이기 : 조준 중 = 고른 하나. 아니면 타겟 모드만 4개 (혼합 모드는 Space 가 보는 쪽으로 쏘니 숨김)
	bool bModeShow = M == EFireMode::Target || bAiming;
	std::vector<ShipModel*> Enemies;
	if (bModeShow) CollectEnemies(Enemies);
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
		SetMarkColor(i, IsOnEnemy(World, Radius, Enemies));
	}
}

void PlayerAim::SetMarkColor(int Index, bool bOnEnemy)
{
	if (Mats[Index] == nullptr || (bColorSet[Index] && bOnEnemyColor[Index] == bOnEnemy)) return;	//바뀔 때만
	bColorSet[Index] = true;
	bOnEnemyColor[Index] = bOnEnemy;
	Mats[Index]->SetParameter(FPShaderType::PS, "MaterialConstBuffer", "Material.BaseColor", bOnEnemy ? TARGET_COLOR_ON_ENEMY : TARGET_COLOR);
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

bool PlayerAim::FindEnemyBow(const FPVector3& CamForward, FPVector3& OutOffset)
{
	FPVector3 F = Flat(CamForward);
	if (F.Length() < 0.001f) return false;
	F = F.Normalize();
	FPVector3 Me = Owner->GetActorTransform().Location;

	std::vector<ShipModel*> Enemies;
	CollectEnemies(Enemies);
	float Best = 1e30f;
	for (ShipModel* s : Enemies)
	{
		FTransform E = s->GetActorTransform();
		FPVector3 To = Flat(E.Location - Me);
		float Dist = To.Length();
		if (Dist < 0.001f || Dot(To * (1.0f / Dist), F) < ENEMY_FIND_COS || Dist >= Best) continue;

		//뱃머리 = 적 위치 + 적 앞방향 × 상자 앞끝
		const FPBoxSphereBounds& B = s->GetHitBox();
		FPVector3 Fwd = Flat(Rotate(E.QuaternionRotation, FPVector3(0, 0, 1)));
		if (Fwd.Length() < 0.001f) continue;
		Best = Dist;
		OutOffset = Flat(E.Location + Fwd.Normalize() * ((B.Origin.z + B.BoxExtent.z) * E.Scale.z) - Me);
	}
	if (Best == 1e30f) return false;
	if (OutOffset.Length() > TARGET_MAX_DIST) OutOffset = OutOffset.Normalize() * TARGET_MAX_DIST;
	return true;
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
	if (IsKeyHeld(KEY_SCREEN_HOLD) && !IsKeyHeld(VK_LCONTROL))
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
