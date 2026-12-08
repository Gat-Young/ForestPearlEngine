#include "FPCanvasRenderProxyList.h"
#include <algorithm>

void FPCanvasRenderProxyList::RegistRenderList(FPCanvasPanel* Canvas)
{
	if (Canvas == nullptr) return;
	if (std::find(RenderList.begin(), RenderList.end(), Canvas) != RenderList.end()) return;

	RenderList.push_back(Canvas);
}

void FPCanvasRenderProxyList::UnregistRenderList(FPCanvasPanel* Canvas)
{
	auto It = std::find(RenderList.begin(), RenderList.end(), Canvas);
	if (It != RenderList.end())
	{
		RenderList.erase(It);
	}
}
