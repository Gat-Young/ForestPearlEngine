#pragma once
#include <memory>
#include "Renderers/FPRenderingCommon.h"
#include "FPGameInstanceSubSystem.h"
#include "FPRenderProxyPool.h"

class FPCascadeShadowRenderProxyList : public FPGameInstanceSubSystem
{
private:
	FPRenderProxyPool<FPCascadeShadowRenderProxy> RenderList;

public:

	FPCascadeShadowRenderProxyList() = default;
	~FPCascadeShadowRenderProxyList() = default;

	FPCascadeShadowRenderProxy* RegistRenderList();
	void UnregistRenderList(FPCascadeShadowRenderProxy* RenderItem);

	const FPRenderProxyPool<FPCascadeShadowRenderProxy>& GetRenderList() const
	{
		return RenderList;
	}

};