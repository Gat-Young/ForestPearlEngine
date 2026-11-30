#include "FPCameraRenderProxyList.h"
#include <algorithm>

CameraProxy* FPCameraRenderProxyList::RegistRenderList()
{
	CamList.push_back(std::make_unique<CameraProxy>());

	return CamList.back().get();
}

void FPCameraRenderProxyList::UnregistRenderList(CameraProxy* RenderItem)
{
	auto it = std::find_if(CamList.begin(), CamList.end(),
		[RenderItem](const std::unique_ptr<CameraProxy>& item)
		{
			return item.get() == RenderItem;
		});

	if (it != CamList.end())
	{
		CamList.erase(it);
	}
}