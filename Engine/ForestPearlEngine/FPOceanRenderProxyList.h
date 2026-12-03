#pragma once
#include <memory>
#include "Renderers/FPRenderingCommon.h"
#include "FPGameInstanceSubSystem.h"

class FPOceanRenderProxyList : public FPGameInstanceSubSystem
{
	private:
		std::vector<std::unique_ptr<OceanRenderProxy>> RenderList;

	public:

		FPOceanRenderProxyList() = default;
		~FPOceanRenderProxyList() = default;

		OceanRenderProxy* RegistRenderList();
		void UnregistRenderList(OceanRenderProxy* RenderItem);

		std::vector<std::unique_ptr<OceanRenderProxy>>& GetRenderList()
		{
			return RenderList;
		}

};
