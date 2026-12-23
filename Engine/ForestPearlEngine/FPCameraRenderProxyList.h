#pragma once
#include <vector>
#include <memory>
#include "../ForestPearlEngine/Define/FPMath.h"
#include "FPGameInstanceSubSystem.h"
#include "FPRenderProxyPool.h"
#include "../ForestPearlEngine/Renderers/FPRenderingCommon.h"

class FPCameraRenderProxyList : public FPGameInstanceSubSystem
{
	private:
		FPRenderProxyPool<CameraProxy> CamList;

	public:

		FPCameraRenderProxyList() = default;
		~FPCameraRenderProxyList() = default;

		CameraProxy* RegistRenderList();
		void UnregistRenderList(CameraProxy* RenderItem);

		const FPRenderProxyPool<CameraProxy>& GetRenderList() const
		{
			return CamList;
		}
};