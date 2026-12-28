#pragma once
#include <memory>
#include "Renderers/FPRenderingCommon.h"
#include "FPGameInstanceSubSystem.h"
#include "FPRenderProxyPool.h"

class FPGizmoRenderProxyList : public FPGameInstanceSubSystem
{
private:
	FPRenderProxyPool<GizmoRenderProxy> RenderList;

public:

	FPGizmoRenderProxyList() = default;
	~FPGizmoRenderProxyList() = default;

	GizmoRenderProxy* RegistRenderList();
	void UnregistRenderList(GizmoRenderProxy* RenderItem);

	const FPRenderProxyPool<GizmoRenderProxy>& GetRenderList() const
	{
		return RenderList;
	}

};