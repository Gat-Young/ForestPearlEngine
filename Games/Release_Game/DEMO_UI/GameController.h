#pragma once
#include "ForestPearlEngine/FPAController.h"

struct FInputValue;

class GameController : public FPAController
{
	public :
		virtual void Initialize() override;
		virtual void BeginPlay() override;
		virtual void Tick() override;

		// F1 : AUIHud Root Canvas Register/Unregister (HUD 전체 On/Off)
		void ToggleHud(FInputValue Value);

		// F2 : AUIHud 하단 Bar RenderOpacity Fade
		void ToggleBottomBarFade(FInputValue Value);

		// F3 : AUIHud 중앙 Overlay Image ZOrder 앞/뒤 토글
		void ToggleOverlayZOrder(FInputValue Value);

		// F4 : AUIReferenceCube의 World Space Widget(FPWidgetComponent) On/Off
		void ToggleWorldWidget(FInputValue Value);
};
