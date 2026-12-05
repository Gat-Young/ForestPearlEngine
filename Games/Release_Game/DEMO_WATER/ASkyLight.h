#pragma once
#include "ForestPearlEngine/Object/Actor.h"

class FPSkyLightComponent;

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

		// F1 토글용 : true면 커스텀(DemoWaterSphereMap), false면 Engine 기본(DefaultSphereMap) 환경광(IBL) 사용
		void SetUseCustomEnvironment(bool bUseCustom);
};
