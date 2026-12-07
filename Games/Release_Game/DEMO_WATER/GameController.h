#pragma once
#include "ForestPearlEngine/FPAController.h"

struct FInputValue;

class GameController : public FPAController
{
	public :
		virtual void Initialize() override;
		virtual void BeginPlay() override;
		virtual void Tick() override;

		// F1 : 기본 SkySphere <-> 커스텀(현재) SkySphere + 환경광(IBL) Toggle
		void ToggleSkySphere(FInputValue Value);

		// F2 : Bump 없이 평평한 Ocean <-> Bump가 적용된 Ocean Toggle
		void ToggleOceanBump(FInputValue Value);

		// F3 : Wave/Param은 그대로 두고 Bump 텍스처만 On/Off Toggle
		void ToggleOceanBumpTexture(FInputValue Value);

		// F4 : Ocean의 Shadow(그림자 드리우기) On/Off Toggle
		void ToggleOceanShadow(FInputValue Value);

	private:
		bool bUseCustomEnvironment = true;
		bool bOceanBumpEnabled = true;
		bool bOceanBumpTextureEnabled = true;
		bool bOceanCastShadowEnabled = true;
};
