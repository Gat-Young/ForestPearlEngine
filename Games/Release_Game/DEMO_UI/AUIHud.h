#pragma once
#include "ForestPearlEngine/Object/Actor.h"

class FPCanvasPanel;
class FPImage;
class FPTextBlock;

// UI 기능 테스트용 Screen Space HUD
// FPCanvasPanel(Root/중첩) + FPImage + FPTextBlock의 Anchor/Pivot/ZOrder/Opacity/RenderTransform을 한 화면에서 확인한다
class AUIHud : public FPActor
{
	private:
		//Root Canvas (Screen Space, RegisterAsRootCanvas로 매 프레임 Renderer가 순회)
		FPCanvasPanel* RootCanvas = nullptr;
		bool bRootCanvasRegistered = false;

		//좌상단 : 중첩 Canvas (고정 위치/크기) + 배경 Image + 설명 TextBlock 3개
		FPCanvasPanel* TopLeftPanel = nullptr;
		FPImage* TopLeftBackground = nullptr;
		FPTextBlock* TitleText = nullptr;
		FPTextBlock* SubText = nullptr;
		FPTextBlock* HintText = nullptr;

		//우상단 : Root에 바로 붙는 TextBlock (고정 Anchor + 좌측 Offset으로 우측 정렬 흉내)
		FPTextBlock* FpsText = nullptr;

		//하단 : 중첩 Canvas (가로 Stretch + 하단 고정) + 배경 Image + 설명 TextBlock 2개
		FPCanvasPanel* BottomBar = nullptr;
		FPImage* BottomBarBackground = nullptr;
		FPTextBlock* BottomLabel1 = nullptr;
		FPTextBlock* BottomLabel2 = nullptr;
		bool bBottomBarFaded = false;

		//중앙 : Pivot/Scale/Angle/TintColor가 매 Tick 갱신되는 Image + ZOrder 토글용으로 겹쳐지는 Image
		FPImage* CenterLogo = nullptr;
		FPImage* OverlaySquare = nullptr;
		bool bOverlayInFront = true;

		float ElapsedTime = 0.0f;

	public:
		AUIHud() = default;
		~AUIHud();

		virtual void Initialize() override;
		virtual void BeginPlay() override;
		virtual void Tick() override;

		//F1 : Root Canvas를 Register/Unregister하여 HUD 전체를 On/Off
		void ToggleHud();
		//F2 : 하단 Bar의 RenderOpacity(중첩 Canvas 합성 투명도)를 Fade
		void ToggleBottomBarFade();
		//F3 : 중앙 Overlay의 ZOrder를 앞/뒤로 토글
		void ToggleOverlayZOrder();
};
