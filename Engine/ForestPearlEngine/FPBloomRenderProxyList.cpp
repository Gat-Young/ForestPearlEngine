#include "FPBloomRenderProxyList.h"

BloomProxy* FPBloomRenderProxyList::RegistRenderList()
{
	return BloomList.Regist();
}

void FPBloomRenderProxyList::UnregistRenderList(BloomProxy* RenderItem)
{
	BloomList.Unregist(RenderItem);
}
