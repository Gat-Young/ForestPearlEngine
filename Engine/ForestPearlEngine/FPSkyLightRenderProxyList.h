#pragma once
#include <memory>
#include "Renderers/FPRenderingCommon.h"
#include "FPGameInstanceSubSystem.h"

class FPSkyLightRenderProxyList : public FPGameInstanceSubSystem
{
private:
	std::vector<std::unique_ptr<FPSkyLightRenderProxy>> RenderList;

public:

	FPSkyLightRenderProxyList() = default;
	~FPSkyLightRenderProxyList() = default;

	FPSkyLightRenderProxy* RegistRenderList();
	void UnregistRenderList(FPSkyLightRenderProxy* RenderItem);

	std::vector<std::unique_ptr<FPSkyLightRenderProxy>>& GetRenderList()
	{
		return RenderList;
	}

};
