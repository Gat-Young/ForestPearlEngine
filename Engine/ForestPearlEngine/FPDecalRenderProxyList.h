#pragma once
#include <memory>
#include "Renderers/FPRenderingCommon.h"
#include "FPGameInstanceSubSystem.h"

class FPDecalRenderProxyList : public FPGameInstanceSubSystem
{
	private:
		std::vector<std::unique_ptr<FPDecalRenderProxy>> RenderList;

	public:

		FPDecalRenderProxyList() = default;
		~FPDecalRenderProxyList() = default;

		FPDecalRenderProxy* RegistRenderList();
		void UnregistRenderList(FPDecalRenderProxy* RenderItem);

		std::vector<std::unique_ptr<FPDecalRenderProxy>>& GetRenderList()
		{
			return RenderList;
		}

};
