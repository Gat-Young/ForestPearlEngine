#include "FPDecalRenderProxyList.h"
#include <algorithm>

FPDecalRenderProxy* FPDecalRenderProxyList::RegistRenderList()
{
	RenderList.push_back(std::make_unique<FPDecalRenderProxy>());

	return RenderList.back().get();
}

void FPDecalRenderProxyList::UnregistRenderList(FPDecalRenderProxy* RenderItem)
{
	auto it = std::find_if(RenderList.begin(), RenderList.end(),
		[RenderItem](const std::unique_ptr<FPDecalRenderProxy>& item)
		{
			return item.get() == RenderItem;
		});

	if (it != RenderList.end())
	{
		RenderList.erase(it);
	}
}
