#pragma once
#include <memory>
#include "Renderers/FPRenderingCommon.h"
#include "FPGameInstanceSubSystem.h"

class FPLightRenderProxyList : public FPGameInstanceSubSystem
{
private:
	std::vector<std::unique_ptr<FPLightRenderProxy>> RenderList;

public:

	FPLightRenderProxyList() = default;
	~FPLightRenderProxyList() = default;

	FPLightRenderProxy* RegistRenderList();
	void UnregistRenderList(FPLightRenderProxy* RenderItem);

	std::vector<std::unique_ptr<FPLightRenderProxy>>& GetRenderList()
	{
		return RenderList;
	}

};