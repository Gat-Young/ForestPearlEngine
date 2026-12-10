#pragma once
#include "ForestPearlEngine/Object/Actor.h"

class FPAudioComponent;

// Small_Ocean을 반복 재생하는 2D BGM (Listener 거리와 무관하게 항상 같은 크기로 들림)
class ABGMPlayer : public FPActor
{
	private:
			FPAudioComponent* BGMAudio = nullptr;

	public:
			ABGMPlayer() = default;

			virtual void Initialize() override;
			virtual void BeginPlay() override;
			virtual void Tick() override;
};
