#pragma once
#include <vector>
#include <memory>
#include "../ForestPearlEngine/Define/FPMath.h"
#include "FPGameInstanceSubSystem.h"
#include "../ForestPearlEngine/Renderers/FPRenderingCommon.h"

class FPCameraRenderProxyList : public FPGameInstanceSubSystem
{
	private:
		std::vector<std::unique_ptr<CameraProxy>> CamList;

	public:

		FPCameraRenderProxyList() = default;
		~FPCameraRenderProxyList() = default;

		CameraProxy* RegistRenderList();
		void UnregistRenderList(CameraProxy* RenderItem);

		std::vector<std::unique_ptr<CameraProxy>>& GetRenderList()
		{
			return CamList;
		}
};