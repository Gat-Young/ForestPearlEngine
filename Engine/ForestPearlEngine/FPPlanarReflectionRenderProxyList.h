#pragma once
#include <vector>
#include <memory>
#include "../ForestPearlEngine/Define/FPMath.h"
#include "FPGameInstanceSubSystem.h"
#include "../ForestPearlEngine/Renderers/FPRenderingCommon.h"

class FPPlanarReflectionRenderProxyList : public FPGameInstanceSubSystem
{
private:
	std::vector<std::unique_ptr<PlanarReflectionProxy>> PlanarReflectionRenderList;

public:

	FPPlanarReflectionRenderProxyList() = default;
	~FPPlanarReflectionRenderProxyList() = default;

	PlanarReflectionProxy* RegistRenderList();
	void UnregistRenderList(PlanarReflectionProxy* RenderItem);

	std::vector<std::unique_ptr<PlanarReflectionProxy>>& GetRenderList()
	{
		return PlanarReflectionRenderList;
	}
};
