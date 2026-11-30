#pragma once
#include <memory>
#include "Renderers/FPRenderingCommon.h"
#include "FPGameInstanceSubSystem.h"

class FPGizmoRenderProxyList : public FPGameInstanceSubSystem
{
private:
	std::vector<std::unique_ptr<GizmoRenderProxy>> RenderList;

public:

	FPGizmoRenderProxyList() = default;
	~FPGizmoRenderProxyList() = default;

	GizmoRenderProxy* RegistRenderList();
	void UnregistRenderList(GizmoRenderProxy* RenderItem);

	std::vector<std::unique_ptr<GizmoRenderProxy>>& GetRenderList()
	{
		return RenderList;
	}

};