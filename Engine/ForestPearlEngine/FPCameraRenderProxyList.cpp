#include "FPCameraRenderProxyList.h"

CameraProxy* FPCameraRenderProxyList::RegistRenderList()
{
	return CamList.Regist();
}

void FPCameraRenderProxyList::UnregistRenderList(CameraProxy* RenderItem)
{
	CamList.Unregist(RenderItem);
}