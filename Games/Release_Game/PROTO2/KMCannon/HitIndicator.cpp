#include "HitIndicator.h"
#include "CannonBall.h"
#include "ForestPearlEngine/FPEffectRenderList.h"
#include "ForestPearlEngine/FPAssetManager.h"
#include "ForestPearlEngine/FPGameInstance.h"
#include <cmath>
#include <algorithm>

namespace
{
	const float MARK_SIZE = 6.0f;		//원 지름 (m)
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

//y(t) = Pos.y + Vel.y t − ½ G t² = 물 높이 → 큰 근 (떨어지는 쪽). CannonBall 과 같은 값이라 실제 착탄 자리와 같음
bool HitIndicator::Landing(const FPVector3& Pos, const FPVector3& Vel, FPVector3& OutPos, float& OutTime)
{
	float G = CannonBall::GetGravity();
	float H = Pos.y - CannonBall::GetWaterY();
	float D = Vel.y * Vel.y + 2.0f * G * H;
	if (G <= 0 || D < 0) return false;
	OutTime = (Vel.y + sqrtf(D)) / G;
	if (OutTime <= 0) return false;
	OutPos = FPVector3(Pos.x + Vel.x * OutTime, CannonBall::GetWaterY() + MARK_LIFT, Pos.z + Vel.z * OutTime);
	return true;
}

void HitIndicator::AddShot(const FPVector3& Pos, const FPVector3& Vel)
{
	FPVector3 At; float t;
	if (!Landing(Pos, Vel, At, t)) return;
	Mark& M = Marks[Next];
	Next = (Next + 1) % MARK_MAX;
	M.Pos = At;
	M.Time = 0;
	M.Life = t;
}

void HitIndicator::Preview(const FPVector3& Pos, const FPVector3& Vel, float k)
{
	FPVector3 At; float t;
	if (Landing(Pos, Vel, At, t)) Previews.push_back({ At, k });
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
		//예고 : 크기 0 → MARK_SIZE, 진하기는 쏜 순간 (ALPHA_START) 까지 → 쏘면 아래 원이 같은 자리 · 크기로 이어받음
		for (const PreviewMark& P : Previews)
			Submit(RenderList, P.Pos, MARK_SIZE * P.k, ALPHA_START * P.k);

		for (const Mark& M : Marks)
		{
			if (M.Life <= 0) continue;
			Submit(RenderList, M.Pos, MARK_SIZE, ALPHA_START + (ALPHA_END - ALPHA_START) * (M.Time / M.Life));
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