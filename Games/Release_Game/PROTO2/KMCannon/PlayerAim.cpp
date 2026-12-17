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
#include <vector>
#include <cmath>

namespace
{
	const float TARGET_DEFAULT_DIST = 20.0f;	//처음 위치 : 배 피벗에서 앞 · 뒤 · 왼쪽 · 오른쪽으로 이만큼 (m)
	const float TARGET_MAX_DIST = 40.0f;		//배 피벗에서 이보다 멀리 못 감 (포탄 최대 사거리 ≈ 속도² / 중력 = 40.8 m)
	const float TARGET_Y = 0.0f;				//타겟 높이 = 수면 (CannonBall 의 WATER_Y)
	const float TARGET_MOVE_SPEED = 15.0f;
	const float TARGET_SIZE_ACTIVE = 1.4f;		//고른 타겟은 크게
	//타겟 색 : 0 = 평소 흰색, 1 = 적 배 상자와 겹침 빨강, 2 = 사거리 끝이라 더 못 감 노랑 (적과 겹치면 빨강이 먼저)
	enum { COLOR_NORMAL, COLOR_ON_ENEMY, COLOR_MAX_RANGE };
	const float TARGET_ALPHA = 0.7f;	//구슬 불투명도 (0 = 안 보임 ~ 1 = 불투명). AimMarkMaterial 이 반투명(BS_FX_ALPHA)이라 BaseColor.a 가 그대로 쓰임
	const FPVector4 MARK_COLORS[] = { { 1.0f, 1.0f, 1.0f, TARGET_ALPHA }, { 1.0f, 0.05f, 0.05f, TARGET_ALPHA }, { 1.0f, 0.85f, 0.0f, TARGET_ALPHA } };

	//포물선 점선 (배 피벗 → 고른 타겟)
	const float ARC_DOT_ALPHA = 0.5f;	//구슬 불투명도 (0 = 안 보임 ~ 1 = 불투명). AimMarkMaterial 이 반투명(BS_FX_ALPHA)이라 BaseColor.a 가 그대로 쓰임
	const float ARC_DOT_SIZE = 0.25f;			//보통 점 지름 (m)
	const float ARC_DOT_SIZE_HIT = 0.45f;		//적 배 상자 안 점은 크게
	const FPVector4 ARC_COLOR = { 1.0f, 0.6f, 0.5f, ARC_DOT_ALPHA };		//보통 : 옅은 빨강
	const FPVector4 ARC_COLOR_HIT = { 0.75f, 0.0f, 0.0f, ARC_DOT_ALPHA };	//적 배 상자 안 : 진한 빨강

	FPVector3 Flat(FPVector3 v) { v.y = 0; return v; }
}

void PlayerAim::Init(Ship* InOwner, FPSceneComponent* Root)
{
	Owner = InOwner;
	Reset();
	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	//앞 · 뒤 · 왼쪽 · 오른쪽 (처음 배는 +z 를 봄)
	for (int i = 0; i < TARGET_COUNT; i++)
	{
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

void PlayerAim::Update(float dTime, const FPVector3& CamForward)
{
	if (!Owner || !bAiming) return;
	if (bPickTarget)
	{
		Active = PickByCamera(CamForward);
		bPickTarget = false;
	}
	FPVector3 Forward = Flat(CamForward);
	FPVector3& Offset = Offsets[Active];
	if (Forward.Length() > 0.001f)
	{
		Forward = Forward.Normalize();
		const FPVector3 Right(Forward.z, 0, -Forward.x);
		Offset = Offset + (Forward * AimInput.y + Right * AimInput.x) * (TARGET_MOVE_SPEED * dTime);
		if (Offset.Length() > TARGET_MAX_DIST) Offset = Offset.Normalize() * TARGET_MAX_DIST;
	}

	std::vector<ShipModel*> Enemies;
	CollectEnemies(Enemies);
	const FPVector3 Target = GetTarget();
	Marks[Active]->SetActive(true);
	Place(Marks[Active], Target, TARGET_SIZE_ACTIVE);
	const bool bMaxRange = Offset.Length() >= TARGET_MAX_DIST - 0.01f;
	SetMarkColor(Active, IsOnEnemy(Target, TARGET_SIZE_ACTIVE * 0.5f, Enemies) ? COLOR_ON_ENEMY : bMaxRange ? COLOR_MAX_RANGE : COLOR_NORMAL);
	UpdateArc(Enemies);
}

void PlayerAim::Place(FPStaticMeshComponent* Mesh, const FPVector3& World, float Size)
{
	FTransform T = Owner->GetActorTransform();
	FPVector3 L = Rotate(Conjugate(T.QuaternionRotation), World - T.Location);
	L = FPVector3(L.x / T.Scale.x, L.y / T.Scale.y, L.z / T.Scale.z);
	Size /= T.Scale.x;
	Mesh->SetRelativeLocation(L);
	Mesh->SetRelativeScale3D({ Size, Size, Size });
}

void PlayerAim::UpdateArc(const std::vector<ShipModel*>& Enemies)
{
	ShipModel* Model = Owner->GetModel();
	FPVector3 Target = GetTarget();
	FPVector3 Pos = Owner->GetActorTransform().Location;	//시작 = 배 피벗 (실제 포탄은 각 포구에서 나감)
	FPVector3 Vel;
	if (Model == nullptr || !TargetFire::GetArc(*Model, Pos, Target, Vel))	//뒤 (베럴) = 쏠 포 없음 → 안 그림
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
	std::vector<ShipModel*> Found;
	ShipModel::GetAll(Owner->GetWorld(), Found);
	for (ShipModel* s : Found)
	{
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

void PlayerAim::SetAiming(bool bInAiming)
{
	AimInput = {};
	if (bAiming == bInAiming) return;
	bAiming = bInAiming;
	bPickTarget = bAiming;
	if (!bAiming)
	{
		for (auto* Mark : Marks) Mark->SetActive(false);
		for (auto* Dot : ArcDots) Dot->SetActive(false);
	}
}

void PlayerAim::Reset()
{
	SetAiming(false);
	Active = 0;
	const FPVector3 Dir[TARGET_COUNT] = { { 0, 0, 1 }, { 0, 0, -1 }, { -1, 0, 0 }, { 1, 0, 0 } };
	for (int i = 0; i < TARGET_COUNT; ++i) Offsets[i] = Dir[i] * TARGET_DEFAULT_DIST;
}
