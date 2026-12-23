#pragma once
#include <memory>
#include "Renderers/FPRenderingCommon.h"
#include "FPGameInstanceSubSystem.h"
#include "FPRenderProxyPool.h"

class FPSkyLightRenderProxyList : public FPGameInstanceSubSystem
{
private:
	FPRenderProxyPool<FPSkyLightRenderProxy> RenderList;

public:

	FPSkyLightRenderProxyList() = default;
	~FPSkyLightRenderProxyList() = default;

	FPSkyLightRenderProxy* RegistRenderList();
	void UnregistRenderList(FPSkyLightRenderProxy* RenderItem);

	const FPRenderProxyPool<FPSkyLightRenderProxy>& GetRenderList() const
	{
		return RenderList;
	}

};
