#pragma once
#include <memory>
#include "Renderers/FPRenderingCommon.h"
#include "FPGameInstanceSubSystem.h"
#include "FPRenderProxyPool.h"

class FPMeshNormalRenderProxyList : public FPGameInstanceSubSystem
{
private:
	FPRenderProxyPool<NormalRenderProxy> RenderList;

public:

	FPMeshNormalRenderProxyList() = default;
	~FPMeshNormalRenderProxyList() = default;

	NormalRenderProxy* RegistRenderList();
	void UnregistRenderList(NormalRenderProxy* RenderItem);

	const FPRenderProxyPool<NormalRenderProxy>& GetRenderList() const
	{
		return RenderList;
	}

};