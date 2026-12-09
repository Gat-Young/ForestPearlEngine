#pragma once
#include "ForestPearlEngine/Object/Actor.h"

class FPCameraComponent;

// 원점(0,0,0)에 고정된 Audio Listener 겸 시점 Camera
// FPAudioSystem은 CameraList에 등록된 Camera 중 Active인 것을 Listener로 사용하므로,
// 이 Camera를 원점에서 움직이지 않으면 Listener도 항상 원점에 위치한다
class AAudioListener : public FPActor
{
	private:
			FPCameraComponent* ListenerCamera = nullptr;

	public:
			AAudioListener() = default;

			virtual void Initialize() override;
			virtual void BeginPlay() override;
			virtual void Tick() override;
};
