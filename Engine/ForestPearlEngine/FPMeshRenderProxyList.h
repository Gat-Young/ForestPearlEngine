#pragma once
#include <memory>
#include "Renderers/FPRenderingCommon.h"
#include "FPGameInstanceSubSystem.h"

class FPMeshRenderProxyList : public FPGameInstanceSubSystem
{
	private:
		std::vector<std::unique_ptr<RenderProxy>> RenderList;

	public:

		FPMeshRenderProxyList() = default;
		~FPMeshRenderProxyList() = default;

		RenderProxy* RegistRenderList();
		void UnregistRenderList(RenderProxy* RenderItem);

		std::vector<std::unique_ptr<RenderProxy>>& GetRenderList()
		{
			return RenderList;
		}

};