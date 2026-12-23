#pragma once
#include <memory>
#include "Renderers/FPRenderingCommon.h"
#include "FPGameInstanceSubSystem.h"
#include "FPRenderProxyPool.h"

class FPLightRenderProxyList : public FPGameInstanceSubSystem
{
private:
	FPRenderProxyPool<FPLightRenderProxy> RenderList;

public:

	FPLightRenderProxyList() = default;
	~FPLightRenderProxyList() = default;

	FPLightRenderProxy* RegistRenderList();
	void UnregistRenderList(FPLightRenderProxy* RenderItem);

	const FPRenderProxyPool<FPLightRenderProxy>& GetRenderList() const
	{
		return RenderList;
	}

};