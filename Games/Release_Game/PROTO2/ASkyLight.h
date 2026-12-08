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

		void SetSphereMap(const std::string& Name);	// 환경광 SphereMap 텍스처 이름 (처음 바꿀 때 IBL 굽고, 다음부턴 재사용)
};
