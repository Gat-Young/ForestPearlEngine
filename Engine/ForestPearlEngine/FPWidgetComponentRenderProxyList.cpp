#include "FPWidgetComponentRenderProxyList.h"
#include <algorithm>

void FPWidgetComponentRenderProxyList::RegistRenderList(FPWidgetComponent* WidgetComponent)
{
	if (WidgetComponent == nullptr) return;
	if (std::find(RenderList.begin(), RenderList.end(), WidgetComponent) != RenderList.end()) return;

	RenderList.push_back(WidgetComponent);
}

void FPWidgetComponentRenderProxyList::UnregistRenderList(FPWidgetComponent* WidgetComponent)
{
	auto It = std::find(RenderList.begin(), RenderList.end(), WidgetComponent);
	if (It != RenderList.end())
	{
		RenderList.erase(It);
	}
}
