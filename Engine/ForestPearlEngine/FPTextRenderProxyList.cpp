#include "FPTextRenderProxyList.h"

UIContextProxy* FPTextRenderProxyList::RegistRenderList()
{
	return RenderList.Regist();
}

void FPTextRenderProxyList::UnregistRenderList(UIContextProxy* RenderItem)
{
	RenderList.Unregist(RenderItem);
}