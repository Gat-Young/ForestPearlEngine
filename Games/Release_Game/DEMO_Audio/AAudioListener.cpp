#include "AAudioListener.h"
#include "ForestPearlEngine/FPCameraComponent.h"

void AAudioListener::Initialize()
{
	// RootComponent에 Offset 없이 바로 붙여서, Level에서 지정한 원점 Transform을 그대로 Camera(=Listener) 위치로 사용한다
	ListenerCamera = new FPCameraComponent(this);
	ListenerCamera->SetupAttachment(RootComponent);
}

void AAudioListener::BeginPlay()
{
}

void AAudioListener::Tick()
{
	__super::Tick();
}
