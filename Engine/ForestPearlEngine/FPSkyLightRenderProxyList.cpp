#include "FPSkyLightRenderProxyList.h"
#include <algorithm>

FPSkyLightRenderProxy* FPSkyLightRenderProxyList::RegistRenderList()
{
	RenderList.push_back(std::make_unique<FPSkyLightRenderProxy>());

	return RenderList.back().get();
}

void FPSkyLightRenderProxyList::UnregistRenderList(FPSkyLightRenderProxy* Renderitem)
{
	auto it = std::find_if(RenderList.begin(), RenderList.end(),
		[Renderitem](const std::unique_ptr<FPSkyLightRenderProxy>& item)
		{
			return item.get() == Renderitem;
		});

	if (it != RenderList.end())
	{
		RenderList.erase(it);
	}
}
