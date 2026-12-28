#include "FPEffectRenderList.h"

void FPEffectRenderList::Submit(const FPEffectRenderData& Data)
{
	RenderList.Add(Data);
}

FPEffectRenderData& FPEffectRenderList::Acquire()
{
	return RenderList.Acquire();
}

const FPReusableRenderList<FPEffectRenderData>& FPEffectRenderList::GetRenderList() const
{
	return RenderList;
}

void FPEffectRenderList::Reset()
{
	RenderList.Reset();
}

void FPEffectRenderList::Invalidate()
{
	RenderList.Invalidate([](FPEffectRenderData& Data) { Data.Material = nullptr; });
}
