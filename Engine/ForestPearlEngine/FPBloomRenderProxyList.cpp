#include "FPBloomRenderProxyList.h"
#include <algorithm>

BloomProxy* FPBloomRenderProxyList::RegistRenderList()
{
	BloomList.push_back(std::make_unique<BloomProxy>());

	return BloomList.back().get();
}

void FPBloomRenderProxyList::UnregistRenderList(BloomProxy* RenderItem)
{
	auto it = std::find_if(BloomList.begin(), BloomList.end(),
		[RenderItem](const std::unique_ptr<BloomProxy>& item)
		{
			return item.get() == RenderItem;
		});

	if (it != BloomList.end())
	{
		BloomList.erase(it);
	}
}
