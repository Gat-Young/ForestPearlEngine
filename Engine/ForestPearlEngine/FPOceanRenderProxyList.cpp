#include "FPOceanRenderProxyList.h"

OceanRenderProxy* FPOceanRenderProxyList::RegistRenderList()
{
	return RenderList.Regist();
}

void FPOceanRenderProxyList::UpdateTilePools()
{
	for (const std::unique_ptr<OceanRenderProxy>& Proxy : RenderList)
	{
		if (Proxy->PreRenderUpdate) Proxy->PreRenderUpdate();
	}
}

void FPOceanRenderProxyList::UnregistRenderList(OceanRenderProxy* Renderitem)
{
	RenderList.Unregist(Renderitem);
}
