#include "FPEffectRenderList.h"

void FPEffectRenderList::Submit(const FPEffectRenderData& Data)
{
	RenderList.push_back(Data);
}

const std::vector<FPEffectRenderData>& FPEffectRenderList::GetRenderList() const
{
	return RenderList;
}

void FPEffectRenderList::Clear()
{
	RenderList.clear();
}
