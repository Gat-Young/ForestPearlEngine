#pragma once
#include <vector>
#include <memory>
#include "../ForestPearlEngine/Define/FPMath.h"
#include "FPGameInstanceSubSystem.h"
#include "FPRenderProxyPool.h"
#include "../ForestPearlEngine/Renderers/FPRenderingCommon.h"

class FPPlanarReflectionRenderProxyList : public FPGameInstanceSubSystem
{
private:
	FPRenderProxyPool<PlanarReflectionProxy> PlanarReflectionRenderList;

public:

	FPPlanarReflectionRenderProxyList() = default;
	~FPPlanarReflectionRenderProxyList() = default;

	PlanarReflectionProxy* RegistRenderList();
	void UnregistRenderList(PlanarReflectionProxy* RenderItem);

	const FPRenderProxyPool<PlanarReflectionProxy>& GetRenderList() const
	{
		return PlanarReflectionRenderList;
	}
};
