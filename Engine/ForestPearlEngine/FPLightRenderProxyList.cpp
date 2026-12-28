#include "FPLightRenderProxyList.h"

FPLightRenderProxy* FPLightRenderProxyList::RegistRenderList()
{
	return RenderList.Regist();
}

void FPLightRenderProxyList::UnregistRenderList(FPLightRenderProxy* Renderitem)
{
	RenderList.Unregist(Renderitem);
}