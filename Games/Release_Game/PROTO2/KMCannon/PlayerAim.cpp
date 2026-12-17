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
	const float TARGET_DEFAULT_DIST = 20.0f;	//처음 위치 : 배 피벗에서 앞 · 뒤 · 왼쪽 · 오른쪽으로 이만큼 (m)
	const float TARGET_MOVE_SPEED = 15.0f;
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
		if (auto* Model = Owner->GetModel())
		{
			float Limit = TargetFire::AimLimit(*Model);
			if (Offset.Length() > Limit) Offset = Offset.Normalize() * Limit;
		}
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

//타겟은 수면(y = 0)에 있고 배 상자는 위아래로 어디까지인지 배마다 달라서, 높이는 상자 가운데로 올려 위에서 본 겹침만 봄
//ponytail: 높이를 올릴 때 배 기울기(롤)는 무시. 많이 기운 배에선 가장자리 판정이 조금 어긋남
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
	const FPVector3 Dir[TARGET_COUNT] = { { 0, 0, 1 }, { 0, 0, -1 }, { -1, 0, 0 }, { 1, 0, 0 } };
	for (int i = 0; i < TARGET_COUNT; ++i) Offsets[i] = Dir[i] * TARGET_DEFAULT_DIST;
}
