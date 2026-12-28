#pragma once
#include <memory>
#include "Renderers/FPRenderingCommon.h"
#include "FPGameInstanceSubSystem.h"
#include "FPRenderProxyPool.h"

class FPMeshRenderProxyList : public FPGameInstanceSubSystem
{
	private:
		FPRenderProxyPool<RenderProxy> RenderList;

	public:

		FPMeshRenderProxyList() = default;
		~FPMeshRenderProxyList() = default;

		RenderProxy* RegistRenderList();
		void UnregistRenderList(RenderProxy* RenderItem);

		const FPRenderProxyPool<RenderProxy>& GetRenderList() const
		{
			return RenderList;
		}

};