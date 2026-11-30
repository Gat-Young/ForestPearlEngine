#include "FPCascadeShadowRenderProxyList.h"
#include <algorithm>

FPCascadeShadowRenderProxy* FPCascadeShadowRenderProxyList::RegistRenderList()
{
	RenderList.push_back(std::make_unique<FPCascadeShadowRenderProxy>());

	return RenderList.back().get();
}

void FPCascadeShadowRenderProxyList::UnregistRenderList(FPCascadeShadowRenderProxy* Renderitem)
{
	auto it = std::find_if(RenderList.begin(), RenderList.end(),
		[Renderitem](const std::unique_ptr<FPCascadeShadowRenderProxy>& item)
		{
			return item.get() == Renderitem;
		});

	if (it != RenderList.end())
	{
		RenderList.erase(it);
	}
}