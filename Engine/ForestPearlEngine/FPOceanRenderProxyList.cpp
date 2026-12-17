#include "FPOceanRenderProxyList.h"
#include <algorithm>

OceanRenderProxy* FPOceanRenderProxyList::RegistRenderList()
{
	RenderList.push_back(std::make_unique<OceanRenderProxy>());

	return RenderList.back().get();
}

void FPOceanRenderProxyList::UpdateTilePools()
{
	for (const std::unique_ptr<OceanRenderProxy>& Proxy : RenderList)
	{
		if (Proxy->PreRenderUpdate) Proxy->PreRenderUpdate();
	}
}

void FPOceanRenderProxyList::UnregistRenderList(OceanRenderProxy* Renderitem)
{
	auto it = std::find_if(RenderList.begin(), RenderList.end(),
		[Renderitem](const std::unique_ptr<OceanRenderProxy>& item)
		{
			return item.get() == Renderitem;
		});

	if (it != RenderList.end())
	{
		RenderList.erase(it);
	}
}
