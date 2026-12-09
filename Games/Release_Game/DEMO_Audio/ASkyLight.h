#pragma once
#include "ForestPearlEngine/Object/Actor.h"

class FPSkyLightComponent;

// Audio 데모용 환경광(IBL) : 커스텀 텍스처 없이 Engine 기본 SphereMap만 사용
class ASkyLight : public FPActor
{
	private:
			FPSkyLightComponent* SkyLightComponent;

	public:
			ASkyLight();
			~ASkyLight();

			virtual void Initialize() override;
			virtual void BeginPlay() override;
			virtual void Tick() override;
};
