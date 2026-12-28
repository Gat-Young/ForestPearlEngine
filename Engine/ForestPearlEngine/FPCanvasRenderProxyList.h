#pragma once
#include "FPGameInstanceSubSystem.h"
#include "FPReusablePointerList.h"

class FPCanvasPanel;

/////////////////////////////////////////////////////////////////////////////////////////////////////////
//Rendering 대상이 되는 Root Canvas(FPCanvasPanel) 목록을 관리
//Mesh/Text 등 다른 RenderProxyList와 달리, FPCanvasPanel 자신이 Widget Tree를 보유한 채 그대로 유지되는 객체이므로
//별도의 RenderProxy 구조체 없이 FPCanvasPanel 포인터 자체를 등록 단위로 사용한다 (소유권은 갖지 않는다)
class FPCanvasRenderProxyList : public FPGameInstanceSubSystem
{
	private:
		FPReusablePointerList<FPCanvasPanel> RenderList;

	public:
		FPCanvasRenderProxyList() = default;
		~FPCanvasRenderProxyList() = default;

		void RegistRenderList(FPCanvasPanel* Canvas);
		void UnregistRenderList(FPCanvasPanel* Canvas);

		const FPReusablePointerList<FPCanvasPanel>& GetRenderList() const
		{
			return RenderList;
		}
};
