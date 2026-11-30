#include "FPMeshNormalRenderProxyList.h"
#include <algorithm>

NormalRenderProxy* FPMeshNormalRenderProxyList::RegistRenderList()
{
	RenderList.push_back(std::make_unique<NormalRenderProxy>());

	return RenderList.back().get();
}

void FPMeshNormalRenderProxyList::UnregistRenderList(NormalRenderProxy* Renderitem)
{
	auto it = std::find_if(RenderList.begin(), RenderList.end(),
		[Renderitem](const std::unique_ptr<NormalRenderProxy>& item)
		{
			return item.get() == Renderitem;
		});

	if (it != RenderList.end())
	{
		RenderList.erase(it);
	}
}