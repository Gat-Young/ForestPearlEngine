#include "FPWidgetComponentRenderProxyList.h"

void FPWidgetComponentRenderProxyList::RegistRenderList(FPWidgetComponent* WidgetComponent)
{
	RenderList.Regist(WidgetComponent);
}

void FPWidgetComponentRenderProxyList::UnregistRenderList(FPWidgetComponent* WidgetComponent)
{
	RenderList.Unregist(WidgetComponent);
}
