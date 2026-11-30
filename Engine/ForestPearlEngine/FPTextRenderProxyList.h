#pragma once
#include <string>
#include <vector>
#include <memory>
#include "Define/FPMath.h"
#include "FPGameInstanceSubSystem.h"
#include "Renderers/FPRenderingCommon.h"

class FPTextRenderProxyList : public FPGameInstanceSubSystem
{
	private:
		std::vector<std::unique_ptr<UIContextProxy>> RenderList;

	public:

		FPTextRenderProxyList() = default;
		~FPTextRenderProxyList() = default;

		UIContextProxy* RegistRenderList();
		void UnregistRenderList(UIContextProxy* RenderItem);

		std::vector<std::unique_ptr<UIContextProxy>>& GetRenderList()
		{
			return RenderList;
		}
};