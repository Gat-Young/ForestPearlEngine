#pragma once
#include <memory>
#include "Renderers/FPRenderingCommon.h"
#include "FPGameInstanceSubSystem.h"
#include "FPRenderProxyPool.h"

class FPOceanRenderProxyList : public FPGameInstanceSubSystem
{
	private:
		FPRenderProxyPool<OceanRenderProxy> RenderList;

	public:

		FPOceanRenderProxyList() = default;
		~FPOceanRenderProxyList() = default;

		OceanRenderProxy* RegistRenderList();
		void UnregistRenderList(OceanRenderProxy* RenderItem);

		//Ocean Tile Pool 을 이번 Frame 의 최종 상태로 갱신 : Game 로직(Tick)이 모두 끝난 뒤, RenderList 수집 이전에 Frame 당 1회 호출
		//Actor Tick 순서와 무관하게 플레이어 이동이 끝난 위치를 기준으로 Tile 을 재배치하기 위함 (Renderer 는 Tile 을 변경하지 않음)
		void UpdateTilePools();

		const FPRenderProxyPool<OceanRenderProxy>& GetRenderList() const
		{
			return RenderList;
		}

};
