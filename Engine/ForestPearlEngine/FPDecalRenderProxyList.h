#pragma once
#include <memory>
#include "Renderers/FPRenderingCommon.h"
#include "FPGameInstanceSubSystem.h"
#include "FPRenderProxyPool.h"

class FPDecalRenderProxyList : public FPGameInstanceSubSystem
{
	private:
		FPRenderProxyPool<FPDecalRenderProxy> RenderList;

	public:

		FPDecalRenderProxyList() = default;
		~FPDecalRenderProxyList() = default;

		FPDecalRenderProxy* RegistRenderList();
		void UnregistRenderList(FPDecalRenderProxy* RenderItem);

		const FPRenderProxyPool<FPDecalRenderProxy>& GetRenderList() const
		{
			return RenderList;
		}

};
