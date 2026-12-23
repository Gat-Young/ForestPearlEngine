#include "FPSceneCaptureRenderProxyList.h"

SceneCaptureProxy* FPSceneCaptureRenderProxyList::RegistRenderList()
{
	return SceneCaputreList.Regist();
}

void FPSceneCaptureRenderProxyList::UnregistRenderList(SceneCaptureProxy* RenderItem)
{
	SceneCaputreList.Unregist(RenderItem);
}