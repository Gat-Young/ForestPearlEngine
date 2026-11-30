#include "FPMeshRenderProxyList.h"
#include <algorithm>

RenderProxy* FPMeshRenderProxyList::RegistRenderList()
{
	RenderList.push_back(std::make_unique<RenderProxy>());

	return RenderList.back().get();
}

void FPMeshRenderProxyList::UnregistRenderList(RenderProxy* Renderitem)
{
	auto it = std::find_if(RenderList.begin(), RenderList.end(),
		[Renderitem](const std::unique_ptr<RenderProxy>& item)
		{
			return item.get() == Renderitem;
		});

	if (it != RenderList.end())
	{
		RenderList.erase(it);
	}
}