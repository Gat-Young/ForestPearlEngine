#pragma once
#include <string>
#include <vector>
#include <memory>
#include "Define/FPMath.h"
#include "FPGameInstanceSubSystem.h"
#include "FPRenderProxyPool.h"
#include "Renderers/FPRenderingCommon.h"

class FPTextRenderProxyList : public FPGameInstanceSubSystem
{
	private:
		FPRenderProxyPool<UIContextProxy> RenderList;

	public:

		FPTextRenderProxyList() = default;
		~FPTextRenderProxyList() = default;

		UIContextProxy* RegistRenderList();
		void UnregistRenderList(UIContextProxy* RenderItem);

		const FPRenderProxyPool<UIContextProxy>& GetRenderList() const
		{
			return RenderList;
		}
};