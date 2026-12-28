#include "FPMeshNormalRenderProxyList.h"

NormalRenderProxy* FPMeshNormalRenderProxyList::RegistRenderList()
{
	return RenderList.Regist();
}

void FPMeshNormalRenderProxyList::UnregistRenderList(NormalRenderProxy* Renderitem)
{
	//그리는 순서가 결과에 영향을 주지 않으므로 마지막 유효 슬롯과 교환
	RenderList.Unregist(Renderitem, false);
}