#include "FPTextRenderProxyList.h"
#include <algorithm>

UIContextProxy* FPTextRenderProxyList::RegistRenderList()
{
	RenderList.push_back(std::make_unique<UIContextProxy>());

	return RenderList.back().get();
}

void FPTextRenderProxyList::UnregistRenderList(UIContextProxy* RenderItem)
{
	auto it = std::find_if(RenderList.begin(), RenderList.end(),
		[RenderItem](const std::unique_ptr<UIContextProxy>& item)
		{
			return item.get() == RenderItem;
		});

	if (it != RenderList.end())
	{
		RenderList.erase(it);
	}
}