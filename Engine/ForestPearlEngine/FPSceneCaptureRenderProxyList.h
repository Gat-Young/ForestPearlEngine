#pragma once
#include <vector>
#include <memory>
#include "../ForestPearlEngine/Define/FPMath.h"
#include "FPGameInstanceSubSystem.h"
#include "FPRenderProxyPool.h"
#include "../ForestPearlEngine/Renderers/FPRenderingCommon.h"

class FPSceneCaptureRenderProxyList : public FPGameInstanceSubSystem
{
private:
	FPRenderProxyPool<SceneCaptureProxy> SceneCaputreList;

public:

	FPSceneCaptureRenderProxyList() = default;
	~FPSceneCaptureRenderProxyList() = default;

	SceneCaptureProxy* RegistRenderList();
	void UnregistRenderList(SceneCaptureProxy* RenderItem);

	const FPRenderProxyPool<SceneCaptureProxy>& GetRenderList() const
	{
		return SceneCaputreList;
	}
};