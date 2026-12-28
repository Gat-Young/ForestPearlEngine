#include "FPCascadeShadowRenderProxyList.h"

FPCascadeShadowRenderProxy* FPCascadeShadowRenderProxyList::RegistRenderList()
{
	return RenderList.Regist();
}

void FPCascadeShadowRenderProxyList::UnregistRenderList(FPCascadeShadowRenderProxy* Renderitem)
{
	RenderList.Unregist(Renderitem);
}