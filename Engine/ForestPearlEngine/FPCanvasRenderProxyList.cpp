#include "FPCanvasRenderProxyList.h"

void FPCanvasRenderProxyList::RegistRenderList(FPCanvasPanel* Canvas)
{
	RenderList.Regist(Canvas);
}

void FPCanvasRenderProxyList::UnregistRenderList(FPCanvasPanel* Canvas)
{
	RenderList.Unregist(Canvas);
}
