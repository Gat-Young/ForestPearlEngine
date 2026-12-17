#include "PlayerAim.h"
#include "ForestPearlEngine/FPRibbonMeshComponent.h"
#include "../Ship.h"
#include "ShipModel.h"
#include "TargetFire.h"
#include "CannonBall.h"
#include "ForestPearlEngine/Utility/FPGameplayStatics.h"
#include <vector>
#include <algorithm>
#include <cmath>

namespace
{
	const float TARGET_DEFAULT_DIST = 20.0f;	//처음 거리 : 배 피벗에서 앞 · 뒤 · 왼쪽 · 오른쪽으로 이만큼 (m)
	const float TARGET_MIN_DIST = 10.0f;		//이보다 가까이는 못 감
	const float TARGET_SWEEP_RATE = 0.35f;		//R-Stick 을 끝까지 밀었을 때 1초에 최대 거리의 이만큼 움직임 (최대 거리 약 400m → 140m/s)
	const float TARGET_SWEEP_MIN = 15.0f;		//위 속도의 최솟값 (m/s)
	//면 번호 → 배 정면 기준 방향 (도). 배 앞 = (sin 요, 0, cos 요), 오른쪽 = 요 + 90
	const float FACE_YAW[4] = { 0.0f, 180.0f, -90.0f, 90.0f };
	// 조준 리본 색상
	enum { COLOR_NORMAL, COLOR_ON_ENEMY, COLOR_MAX_RANGE, COLOR_BLOCKED };
	const float TARGET_ALPHA = 0.7f;
	const FPVector4 MARK_COLORS[] = {
		{ 1, 1, 1, TARGET_ALPHA }, { 1, 0.05f, 0.05f, TARGET_ALPHA },
		{ 1, 0.85f, 0, TARGET_ALPHA }, { 0.45f, 0.45f, 0.45f, TARGET_ALPHA }
	};

	FPVector3 Flat(FPVector3 v) { v.y = 0; return v; }
}

void PlayerAim::Init(Ship* InOwner, FPSceneComponent* Root)
{
	Owner = InOwner;
	Reset();
	AimRibbon = new FPRibbonMeshComponent(Owner, "AimRibbonMaterial");
	AimRibbon->SetupAttachment(Root);
}

void PlayerAim::PickFace(const FPVector3& CamForward)
{
	if (!Owner || !bAiming || !bPickTarget) return;
	bPickTarget = false;

	const FPVector3 F = Flat(CamForward);
	if (F.Length() < 0.001f) return;
	const float Rel = remainderf(atan2f(F.x, F.z) * 180.0f / PI - Owner->GetActorRotation().y, 360.0f);	//카메라 시선 (배 정면 기준)
	float BestDiff = 1000.0f;
	for (int i = 0; i < TARGET_COUNT; ++i)
	{
		const float Diff = fabsf(remainderf(Rel - FACE_YAW[i], 360.0f));
		if (Diff < BestDiff) { BestDiff = Diff; Active = i; }
	}
}

void PlayerAim::Update(float dTime)
{
	if (!Owner || !bAiming) return;

	//R-Stick 위아래 = 목표 거리 (발사 각도). 좌우는 쓰지 않음 : 조준 방향은 고른 면으로 고정
	if (auto* Model = Owner->GetModel())
	{
		DistanceLimit = (std::max)(TargetFire::AimLimit(*Model), TARGET_MIN_DIST + 1.0f);
		const float Speed = (std::max)(DistanceLimit * TARGET_SWEEP_RATE, TARGET_SWEEP_MIN);
		Distances[Active] = std::clamp(Distances[Active] + AimInput.y * Speed * dTime, TARGET_MIN_DIST, DistanceLimit);
	}

	std::vector<ShipModel*> Enemies;
	CollectEnemies(Enemies);
	UpdateArc(Enemies);
}

void PlayerAim::UpdateArc(const std::vector<ShipModel*>& Enemies)
{
	ShipModel* Model = Owner->GetModel();
	AimRibbon->SetActive(false);
	if (!Model) return;
	TargetFire::Preview Area;
	if (!TargetFire::GetPreview(*Model, GetTarget(), Enemies, Area)) return;

	int Color = Area.Hit ? COLOR_ON_ENEMY : Area.OutOfRange ? COLOR_MAX_RANGE
		: Area.HasShots ? COLOR_NORMAL : COLOR_BLOCKED;
	// 컴포넌트 위치는 정렬 기준이다. 셰이더는 월드 좌표를 그대로 사용한다.
	AimRibbon->SetWorldLocation(Area.Origin);
	AimRibbon->SetEdges({ Area.Left.Start, Area.Left.Velocity, Area.Left.Duration },
		{ Area.Right.Start, Area.Right.Velocity, Area.Right.Duration });
	AimRibbon->SetGravity({ 0, -CannonBall::GetGravity(), 0 });
	AimRibbon->SetColor(MARK_COLORS[Color]);
	AimRibbon->SetActive(true);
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

float PlayerAim::GetFaceYaw() const
{
	return FACE_YAW[Active];
}

float PlayerAim::GetDistanceRatio() const
{
	return std::clamp((Distances[Active] - TARGET_MIN_DIST) / (std::max)(DistanceLimit - TARGET_MIN_DIST, 1.0f), 0.0f, 1.0f);
}

FPVector3 PlayerAim::GetFaceDirection() const
{
	const float Yaw = (Owner->GetActorRotation().y + FACE_YAW[Active]) * PI / 180.0f;
	return { sinf(Yaw), 0.0f, cosf(Yaw) };
}

FPVector3 PlayerAim::GetTarget() const
{
	if (Owner == nullptr) return {};
	FPVector3 P = Owner->GetActorTransform().Location + GetFaceDirection() * Distances[Active];
	P.y = CannonBall::GetWaterY();
	return P;
}

void PlayerAim::SetAiming(bool bInAiming)
{
	AimInput = {};
	if (bAiming == bInAiming) return;
	bAiming = bInAiming;
	bPickTarget = bAiming;
	if (!bAiming && AimRibbon) AimRibbon->SetActive(false);
}

void PlayerAim::Reset()
{
	SetAiming(false);
	Active = 0;
	for (int i = 0; i < TARGET_COUNT; ++i) Distances[i] = TARGET_DEFAULT_DIST;
}
