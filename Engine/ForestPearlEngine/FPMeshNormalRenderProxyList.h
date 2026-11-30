#pragma once
#include <memory>
#include "Renderers/FPRenderingCommon.h"
#include "FPGameInstanceSubSystem.h"

class FPMeshNormalRenderProxyList : public FPGameInstanceSubSystem
{
private:
	std::vector<std::unique_ptr<NormalRenderProxy>> RenderList;

public:

	FPMeshNormalRenderProxyList() = default;
	~FPMeshNormalRenderProxyList() = default;

	NormalRenderProxy* RegistRenderList();
	void UnregistRenderList(NormalRenderProxy* RenderItem);

	std::vector<std::unique_ptr<NormalRenderProxy>>& GetRenderList()
	{
		return RenderList;
	}

};