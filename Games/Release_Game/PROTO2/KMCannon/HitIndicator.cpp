#include "HitIndicator.h"
#include "CannonBall.h"
#include "ForestPearlEngine/FPEffectRenderList.h"
#include "ForestPearlEngine/FPAssetManager.h"
#include "ForestPearlEngine/FPGameInstance.h"
#include <cmath>
#include <algorithm>

namespace
{
	const float SIZE_START = 3.0f;		//원 지름 (m) : 쏜 순간 → 도착 직전 SIZE_END 까지 커짐
	const float SIZE_END = 6.0f;
	const float ALPHA_START = 0.1f;		//쏜 순간 진하기 → 도착 직전 ALPHA_END 까지 진해짐
	const float ALPHA_END = 0.5f;
	const float MARK_LIFT = 0.05f;		//수면보다 이만큼 위 (같은 높이면 깜빡임)
	const FPVector3 MARK_COLOR(1.0f, 0.05f, 0.05f);
}

void HitIndicator::Initialize()
{
	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
	Material = AssetManager->MakeMaterial("HitMark_Material");
}

void HitIndicator::AddShot(const FPVector3& Pos, const FPVector3& Vel)
{
	FPVector3 At; float t;
	if (!CannonBall::Landing(Pos, Vel, At, t)) return;
	Mark& M = Marks[Next];
	Next = (Next + 1) % MARK_MAX;
	M.Pos = At + FPVector3(0, MARK_LIFT, 0);
	M.Time = 0;
	M.Life = t;
}

void HitIndicator::Preview(const FPVector3& Spot, float k)
{
	Previews.push_back({ FPVector3(Spot.x, CannonBall::GetWaterY() + MARK_LIFT, Spot.z), k });
}

void HitIndicator::Update(float DeltaTime)
{
	for (Mark& M : Marks)
	{
		if (M.Life <= 0) continue;
		M.Time += DeltaTime;
		if (M.Time >= M.Life) M.Life = 0;	//포탄 도착 → 지움
	}
}

void HitIndicator::CollectRenderData(FPEffectRenderList& RenderList)
{
	if (Material != nullptr)
	{
		//예고 : 크기 · 진하기 모두 0 → 쏜 순간 값 (SIZE_START · ALPHA_START) → 쏘면 아래 원이 같은 자리 · 크기로 이어받음
		for (const PreviewMark& P : Previews)
			Submit(RenderList, P.Pos, SIZE_START * P.k, ALPHA_START * P.k);

		for (const Mark& M : Marks)
		{
			if (M.Life <= 0) continue;
			float r = M.Time / M.Life;	//비행 진행 (0 → 1)
			Submit(RenderList, M.Pos, SIZE_START + (SIZE_END - SIZE_START) * r, ALPHA_START + (ALPHA_END - ALPHA_START) * r);
		}
	}
	Previews.clear();
}

void HitIndicator::Submit(FPEffectRenderList& RenderList, const FPVector3& Pos, float Size, float Alpha)
{
	FPEffectRenderData Data;
	Data.Position = Pos;
	Data.Axis = FPVector4(1.0f, 0.0f, 0.0f, 0.0f);		//둥근 원이라 방향 상관없음
	Data.Size = FPVector4(Size, Size, 0.0f, 0.0f);
	Data.Color = FPVector4(MARK_COLOR.x, MARK_COLOR.y, MARK_COLOR.z, Alpha);
	Data.Material = Material;
	RenderList.Submit(Data);
}

void HitIndicator::Reset()
{
	for (Mark& M : Marks) M.Life = 0;
	Previews.clear();
}