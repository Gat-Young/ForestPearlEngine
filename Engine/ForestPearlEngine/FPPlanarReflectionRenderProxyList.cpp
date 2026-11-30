#include "FPPlanarReflectionRenderProxyList.h"
#include <algorithm>

PlanarReflectionProxy* FPPlanarReflectionRenderProxyList::RegistRenderList()
{
	PlanarReflectionRenderList.push_back(std::make_unique<PlanarReflectionProxy>());

	return PlanarReflectionRenderList.back().get();
}

void FPPlanarReflectionRenderProxyList::UnregistRenderList(PlanarReflectionProxy* RenderItem)
{
	auto it = std::find_if(PlanarReflectionRenderList.begin(), PlanarReflectionRenderList.end(),
		[RenderItem](const std::unique_ptr<PlanarReflectionProxy>& item)
		{
			return item.get() == RenderItem;
		});

	if (it != PlanarReflectionRenderList.end())
	{
		PlanarReflectionRenderList.erase(it);
	}
}
