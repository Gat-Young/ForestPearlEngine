#include "HitIndicator.h"
#include "../AOcean.h"
#include "ForestPearlEngine/FPSceneComponent.h"
#include "ForestPearlEngine/FPDecalComponent.h"
#include "ForestPearlEngine/FPAssetManager.h"
#include "ForestPearlEngine/FPMaterialInterface.h"
#include "ForestPearlEngine/FPGameInstance.h"
#include "ForestPearlEngine/Renderers/FPRenderingCommon.h"
#include <algorithm>
#include <iostream>

HitIndicator::~HitIndicator()
{
	delete Material;
}

void HitIndicator::Initialize()
{
	Root = new FPSceneComponent(this);
	SetRootComponent(Root);
	Material = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager())->MakeMaterial("HitMark_Material");
	if (Material) Expand();
}

void HitIndicator::Expand()
{
	for (int i = 0; i < 64; ++i)
	{
		auto* D = new FPDecalComponent(this);
		D->SetupAttachment(Root);
		D->SetMaterial(Material);
		D->SetStencilMask(OCEAN_STENCIL_MASK);
		D->SetRelativeRotation({ 90, 0, 0 });
		D->SetDecalColor({ 1, 0.035f, 0.01f, 1 });
		D->SetLifeTime(-1);
		D->SetActive(false);
		Pool.push_back({ D });
	}
}

unsigned HitIndicator::Preview(const FPVector3& Spot)
{
	if (!Material) return 0;
	size_t i = 0;
	while (i < Pool.size() && Pool[i].Id) ++i;
	if (i == Pool.size())
	{
		std::cout << "[HitIndicator] expanding pool from " << i << std::endl;
		Expand();
	}
	auto& S = Pool[i];
	if (++Serial == 0) ++Serial;
	S.Id = Serial;
	S.Phase = State::Preview;
	S.Decal->SetRelativeLocation(Spot);
	UpdateMark(S.Id, 0, false);
	S.Decal->SetActive(true);
	return S.Id;
}

void HitIndicator::UpdateMark(unsigned Id, float Progress, bool Flying)
{
	if (!Id) return;
	for (auto& S : Pool)
	{
		if (S.Id != Id) continue;
		if (Flying) S.Phase = State::Flying;
		float K = std::clamp(Progress, 0.0f, 1.0f);
		K = S.Phase == State::Flying ? 0.5f + K * 0.5f : K * 0.5f;
		float Size = 6 - 3 * K;
		S.Decal->SetDecalSize({ Size, Size, 16 });
		S.Decal->SetOpacity(0.3f + 0.7f * K);
		return;
	}
}

void HitIndicator::Release(unsigned Id)
{
	if (!Id) return;
	for (auto& S : Pool)
		if (S.Id == Id)
		{
			S.Id = 0;
			S.Phase = State::Inactive;
			S.Decal->SetActive(false);
			return;
		}
}

void HitIndicator::Reset()
{
	for (auto& S : Pool) Release(S.Id);
}
