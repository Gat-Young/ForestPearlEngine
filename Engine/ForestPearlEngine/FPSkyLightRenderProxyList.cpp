#include "FPSkyLightRenderProxyList.h"

FPSkyLightRenderProxy* FPSkyLightRenderProxyList::RegistRenderList()
{
	return RenderList.Regist();
}

void FPSkyLightRenderProxyList::UnregistRenderList(FPSkyLightRenderProxy* Renderitem)
{
	RenderList.Unregist(Renderitem);
}
