#include "FPMeshRenderProxyList.h"

RenderProxy* FPMeshRenderProxyList::RegistRenderList()
{
	return RenderList.Regist();
}

void FPMeshRenderProxyList::UnregistRenderList(RenderProxy* Renderitem)
{
	RenderList.Unregist(Renderitem);
}