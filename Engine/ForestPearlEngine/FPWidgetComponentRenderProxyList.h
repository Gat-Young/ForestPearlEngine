#pragma once
#include "FPGameInstanceSubSystem.h"
#include "FPReusablePointerList.h"

class FPWidgetComponent;

/////////////////////////////////////////////////////////////////////////////////////////////////////////
//Rendering 대상이 되는 World Space FPWidgetComponent 목록을 관리
//FPCanvasRenderProxyList와 동일한 이유로, 별도의 RenderProxy 구조체 없이 FPWidgetComponent 포인터 자체를 등록 단위로 사용한다 (소유권은 갖지 않는다)
//Screen Space UI(FPCanvasRenderProxyList)와 구분되는 별도 목록이므로, 일반 MeshRenderList와도 중복 등록되지 않는다
class FPWidgetComponentRenderProxyList : public FPGameInstanceSubSystem
{
	private:
		FPReusablePointerList<FPWidgetComponent> RenderList;

	public:
		FPWidgetComponentRenderProxyList() = default;
		~FPWidgetComponentRenderProxyList() = default;

		void RegistRenderList(FPWidgetComponent* WidgetComponent);
		void UnregistRenderList(FPWidgetComponent* WidgetComponent);

		const FPReusablePointerList<FPWidgetComponent>& GetRenderList() const
		{
			return RenderList;
		}
};
