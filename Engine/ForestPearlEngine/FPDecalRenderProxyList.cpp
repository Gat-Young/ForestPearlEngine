#include "FPDecalRenderProxyList.h"

FPDecalRenderProxy* FPDecalRenderProxyList::RegistRenderList()
{
	return RenderList.Regist();
}

void FPDecalRenderProxyList::UnregistRenderList(FPDecalRenderProxy* RenderItem)
{
	RenderList.Unregist(RenderItem);
}
