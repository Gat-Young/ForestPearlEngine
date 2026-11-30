#include "FPLightRenderProxyList.h"
#include <algorithm>

FPLightRenderProxy* FPLightRenderProxyList::RegistRenderList()
{
	RenderList.push_back(std::make_unique<FPLightRenderProxy>());

	return RenderList.back().get();
}

void FPLightRenderProxyList::UnregistRenderList(FPLightRenderProxy* Renderitem)
{
	auto it = std::find_if(RenderList.begin(), RenderList.end(),
		[Renderitem](const std::unique_ptr<FPLightRenderProxy>& item)
		{
			return item.get() == Renderitem;
		});

	if (it != RenderList.end())
	{
		RenderList.erase(it);
	}
}