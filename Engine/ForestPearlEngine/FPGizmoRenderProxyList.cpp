#include "FPGizmoRenderProxyList.h"
#include <algorithm>

GizmoRenderProxy* FPGizmoRenderProxyList::RegistRenderList()
{
	RenderList.push_back(std::make_unique<GizmoRenderProxy>());

	return RenderList.back().get();
}

void FPGizmoRenderProxyList::UnregistRenderList(GizmoRenderProxy* Renderitem)
{
	auto it = std::find_if(RenderList.begin(), RenderList.end(),
		[Renderitem](const std::unique_ptr<GizmoRenderProxy>& item)
		{
			return item.get() == Renderitem;
		});

	if (it != RenderList.end())
	{
		RenderList.erase(it);
	}
}