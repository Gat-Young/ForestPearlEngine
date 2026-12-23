#pragma once
#include <vector>
#include <memory>
#include "FPGameInstanceSubSystem.h"
#include "FPRenderProxyPool.h"
#include "../ForestPearlEngine/Renderers/FPRenderingCommon.h"

//BloomComponent가 등록한 BloomProxy 목록 (Renderer가 읽어서 Bloom RenderPass에 사용)
class FPBloomRenderProxyList : public FPGameInstanceSubSystem
{
	private:
		FPRenderProxyPool<BloomProxy> BloomList;

	public:
		FPBloomRenderProxyList() = default;
		~FPBloomRenderProxyList() = default;

		BloomProxy* RegistRenderList();
		void UnregistRenderList(BloomProxy* RenderItem);

		const FPRenderProxyPool<BloomProxy>& GetRenderList() const
		{
			return BloomList;
		}
};
