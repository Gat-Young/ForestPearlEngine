#include "FPPlanarReflectionRenderProxyList.h"

PlanarReflectionProxy* FPPlanarReflectionRenderProxyList::RegistRenderList()
{
	return PlanarReflectionRenderList.Regist();
}

void FPPlanarReflectionRenderProxyList::UnregistRenderList(PlanarReflectionProxy* RenderItem)
{
	PlanarReflectionRenderList.Unregist(RenderItem);
}
