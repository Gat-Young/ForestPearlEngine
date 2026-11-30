#include "FPSceneCaptureRenderProxyList.h"
#include <algorithm>

SceneCaptureProxy* FPSceneCaptureRenderProxyList::RegistRenderList()
{
	SceneCaputreList.push_back(std::make_unique<SceneCaptureProxy>());

	return SceneCaputreList.back().get();
}

void FPSceneCaptureRenderProxyList::UnregistRenderList(SceneCaptureProxy* RenderItem)
{
	auto it = std::find_if(SceneCaputreList.begin(), SceneCaputreList.end(),
		[RenderItem](const std::unique_ptr<SceneCaptureProxy>& item)
		{
			return item.get() == RenderItem;
		});

	if (it != SceneCaputreList.end())
	{
		SceneCaputreList.erase(it);
	}
}