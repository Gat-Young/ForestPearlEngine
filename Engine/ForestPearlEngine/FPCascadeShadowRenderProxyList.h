#pragma once
#include <memory>
#include "Renderers/FPRenderingCommon.h"
#include "FPGameInstanceSubSystem.h"

class FPCascadeShadowRenderProxyList : public FPGameInstanceSubSystem
{
private:
	std::vector<std::unique_ptr<FPCascadeShadowRenderProxy>> RenderList;

public:

	FPCascadeShadowRenderProxyList() = default;
	~FPCascadeShadowRenderProxyList() = default;

	FPCascadeShadowRenderProxy* RegistRenderList();
	void UnregistRenderList(FPCascadeShadowRenderProxy* RenderItem);

	std::vector<std::unique_ptr<FPCascadeShadowRenderProxy>>& GetRenderList()
	{
		return RenderList;
	}

};