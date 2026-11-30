#pragma once
#include <vector>
#include <memory>
#include "../ForestPearlEngine/Define/FPMath.h"
#include "FPGameInstanceSubSystem.h"
#include "../ForestPearlEngine/Renderers/FPRenderingCommon.h"

class FPSceneCaptureRenderProxyList : public FPGameInstanceSubSystem
{
private:
	std::vector<std::unique_ptr<SceneCaptureProxy>> SceneCaputreList;

public:

	FPSceneCaptureRenderProxyList() = default;
	~FPSceneCaptureRenderProxyList() = default;

	SceneCaptureProxy* RegistRenderList();
	void UnregistRenderList(SceneCaptureProxy* RenderItem);

	std::vector<std::unique_ptr<SceneCaptureProxy>>& GetRenderList()
	{
		return SceneCaputreList;
	}
};