#include "AUIHud.h"
#include "ForestPearlEngine/FPCanvasPanel.h"
#include "ForestPearlEngine/FPImage.h"
#include "ForestPearlEngine/FPTextBlock.h"
#include "ForestPearlEngine/FPWorld.h"
#include "ForestPearlEngine/FPGameTimer.h"
#include "ForestPearlEngine/Define/FPMath.h"
#include <cmath>
#include <tchar.h>

AUIHud::~AUIHud()
{
	//Panel/Canvas는 Child의 소유권을 갖지 않으므로, 만든 쪽(이 Actor)에서 직접 해제
	delete TitleText;
	delete SubText;
	delete HintText;
	delete TopLeftBackground;
	delete TopLeftPanel;

	delete FpsText;

	delete BottomLabel1;
	delete BottomLabel2;
	delete BottomBarBackground;
	delete BottomBar;

	delete CenterLogo;
	delete OverlaySquare;

	delete RootCanvas;	// ~FPCanvasPanel이 UnregisterAsRootCanvas를 호출
}

void AUIHud::Initialize()
{
	//Root Canvas (Screen Space UI) : CanvasSize를 지정하지 않으면 RegisterAsRootCanvas 시점에 화면 해상도로 채워진다
	RootCanvas = new FPCanvasPanel();
	RootCanvas->RegisterAsRootCanvas();
	bRootCanvasRegistered = true;

	//////////////////////////////////////////////////////////////////////
	// 좌상단 : 고정 위치/크기의 중첩 Canvas
	//////////////////////////////////////////////////////////////////////
	TopLeftPanel = new FPCanvasPanel();
	RootCanvas->AddChild(TopLeftPanel);
	if (FPCanvasPanelSlot* Slot = RootCanvas->GetSlot(TopLeftPanel))
	{
		Slot->AnchorMin = { 0.0f, 0.0f };
		Slot->AnchorMax = { 0.0f, 0.0f };	// 고정 위치/크기
		Slot->Position = { 20.0f, 20.0f };
		Slot->Size = { 400.0f, 100.0f };
		Slot->ZOrder = 0;
	}

	TopLeftBackground = new FPImage();
	TopLeftBackground->SetTintColor(FPVector4{ 0.05f, 0.08f, 0.15f, 0.75f });
	TopLeftPanel->AddChild(TopLeftBackground);
	if (FPCanvasPanelSlot* Slot = TopLeftPanel->GetSlot(TopLeftBackground))
	{
		Slot->AnchorMin = { 0.0f, 0.0f };
		Slot->AnchorMax = { 1.0f, 1.0f };	// 전체 Stretch
		Slot->ZOrder = 0;
	}

	TitleText = new FPTextBlock();
	TitleText->SetText(_T("FOREST PEARL - UI SYSTEM DEMO"));
	TitleText->SetColor(FPVector4{ 1.0f, 1.0f, 1.0f, 1.0f });
	TitleText->SetFontScale(0.85f);
	TopLeftPanel->AddChild(TitleText);
	if (FPCanvasPanelSlot* Slot = TopLeftPanel->GetSlot(TitleText))
	{
		Slot->Position = { 14.0f, 12.0f };
		Slot->ZOrder = 1;
	}

	SubText = new FPTextBlock();
	SubText->SetText(_T("FPCanvasPanel / FPImage / FPTextBlock / FPWidgetComponent"));
	SubText->SetColor(FPVector4{ 0.75f, 0.8f, 0.85f, 1.0f });
	SubText->SetFontScale(0.6f);
	TopLeftPanel->AddChild(SubText);
	if (FPCanvasPanelSlot* Slot = TopLeftPanel->GetSlot(SubText))
	{
		Slot->Position = { 14.0f, 46.0f };
		Slot->ZOrder = 1;
	}

	HintText = new FPTextBlock();
	HintText->SetText(_T("F1 HUD On/Off   F2 Bottom Fade   F3 ZOrder Swap   F4 World Widget"));
	HintText->SetColor(FPVector4{ 1.0f, 0.85f, 0.3f, 1.0f });
	HintText->SetFontScale(0.55f);
	TopLeftPanel->AddChild(HintText);
	if (FPCanvasPanelSlot* Slot = TopLeftPanel->GetSlot(HintText))
	{
		Slot->Position = { 14.0f, 72.0f };
		Slot->ZOrder = 1;
	}

	//////////////////////////////////////////////////////////////////////
	// 우상단 : Root에 바로 붙는 TextBlock (고정 Anchor + 좌측 Offset으로 우측 정렬 흉내)
	//////////////////////////////////////////////////////////////////////
	FpsText = new FPTextBlock();
	FpsText->SetText(_T("FPS: --"));
	FpsText->SetColor(FPVector4{ 0.6f, 1.0f, 0.6f, 1.0f });
	FpsText->SetFontScale(0.8f);
	RootCanvas->AddChild(FpsText);
	if (FPCanvasPanelSlot* Slot = RootCanvas->GetSlot(FpsText))
	{
		Slot->AnchorMin = { 1.0f, 0.0f };
		Slot->AnchorMax = { 1.0f, 0.0f };	// 우측 고정
		Slot->Position = { -230.0f, 20.0f };
		Slot->ZOrder = 0;
	}

	//////////////////////////////////////////////////////////////////////
	// 하단 : 가로 Stretch + 하단 고정 중첩 Canvas (Nested Canvas RenderOpacity Fade 테스트)
	//////////////////////////////////////////////////////////////////////
	BottomBar = new FPCanvasPanel();
	RootCanvas->AddChild(BottomBar);
	if (FPCanvasPanelSlot* Slot = RootCanvas->GetSlot(BottomBar))
	{
		Slot->AnchorMin = { 0.0f, 1.0f };
		Slot->AnchorMax = { 1.0f, 1.0f };	// X : Stretch, Y : 하단 고정
		Slot->Position = { 0.0f, 0.0f };
		Slot->Size = { 0.0f, 70.0f };		// X : 우측 Margin 0(=전체 폭), Y : 높이 70
		Slot->Alignment = { 0.0f, 1.0f };	// 하단 기준으로 자신의 높이만큼 위로
		Slot->ZOrder = 1;
	}

	BottomBarBackground = new FPImage();
	BottomBarBackground->SetTintColor(FPVector4{ 0.1f, 0.35f, 0.4f, 0.6f });
	BottomBar->AddChild(BottomBarBackground);
	if (FPCanvasPanelSlot* Slot = BottomBar->GetSlot(BottomBarBackground))
	{
		Slot->AnchorMin = { 0.0f, 0.0f };
		Slot->AnchorMax = { 1.0f, 1.0f };	// 전체 Stretch
		Slot->ZOrder = 0;
	}

	BottomLabel1 = new FPTextBlock();
	BottomLabel1->SetText(_T("Anchors: Horizontal Stretch + Bottom Fixed (Nested FPCanvasPanel)"));
	BottomLabel1->SetColor(FPVector4{ 1.0f, 1.0f, 1.0f, 1.0f });
	BottomLabel1->SetFontScale(0.6f);
	BottomBar->AddChild(BottomLabel1);
	if (FPCanvasPanelSlot* Slot = BottomBar->GetSlot(BottomLabel1))
	{
		Slot->Position = { 16.0f, 10.0f };
		Slot->ZOrder = 1;
	}

	BottomLabel2 = new FPTextBlock();
	BottomLabel2->SetText(_T("F2 toggles this bar's RenderOpacity via nested-canvas compositing"));
	BottomLabel2->SetColor(FPVector4{ 0.8f, 0.9f, 0.95f, 1.0f });
	BottomLabel2->SetFontScale(0.55f);
	BottomBar->AddChild(BottomLabel2);
	if (FPCanvasPanelSlot* Slot = BottomBar->GetSlot(BottomLabel2))
	{
		Slot->Position = { 16.0f, 34.0f };
		Slot->ZOrder = 1;
	}

	//////////////////////////////////////////////////////////////////////
	// 중앙 : RenderTransform(Pivot/Scale/Angle) + TintColor가 매 Tick 갱신되는 Image
	// + ZOrder 토글로 앞/뒤가 바뀌는 겹친 Image
	//////////////////////////////////////////////////////////////////////
	CenterLogo = new FPImage();
	RootCanvas->AddChild(CenterLogo);
	if (FPCanvasPanelSlot* Slot = RootCanvas->GetSlot(CenterLogo))
	{
		Slot->AnchorMin = { 0.5f, 0.5f };
		Slot->AnchorMax = { 0.5f, 0.5f };	// 중앙 고정
		Slot->Alignment = { 0.5f, 0.5f };
		Slot->Size = { 160.0f, 160.0f };
		Slot->ZOrder = 1;
	}

	OverlaySquare = new FPImage();
	OverlaySquare->SetTintColor(FPVector4{ 1.0f, 0.15f, 0.15f, 0.55f });
	RootCanvas->AddChild(OverlaySquare);
	if (FPCanvasPanelSlot* Slot = RootCanvas->GetSlot(OverlaySquare))
	{
		Slot->AnchorMin = { 0.5f, 0.5f };
		Slot->AnchorMax = { 0.5f, 0.5f };	// CenterLogo와 같은 중심, 작은 Size로 겹치게 배치
		Slot->Alignment = { 0.5f, 0.5f };
		Slot->Size = { 90.0f, 90.0f };
		Slot->ZOrder = 2;					// 시작 상태 : CenterLogo보다 앞
	}
	bOverlayInFront = true;
}

void AUIHud::BeginPlay()
{
}

void AUIHud::Tick()
{
	__super::Tick();

	float dt = GetWorld()->GetGameTimer()->DeltaTime();
	ElapsedTime += dt;

	//우상단 FPS 표시
	float Fps = (dt > 0.0001f) ? (1.0f / dt) : 0.0f;
	TCHAR FpsBuffer[64];
	_stprintf_s(FpsBuffer, 64, _T("FPS: %.0f"), Fps);
	FpsText->SetText(FpsBuffer);

	//중앙 로고 : Pivot(0.5,0.5) 기준으로 Scale(Pulse)/Angle(회전)을 갱신해 FPWidgetTransform 전체 경로를 확인
	FPWidgetTransform Transform;
	float Pulse = 1.0f + 0.15f * sinf(ElapsedTime * 2.0f);
	Transform.Scale = { Pulse, Pulse };
	Transform.Angle = ElapsedTime * 30.0f;
	Transform.Pivot = { 0.5f, 0.5f };
	CenterLogo->SetRenderTransform(Transform);

	//중앙 로고 TintColor 순환 (매 프레임 Material Parameter 갱신 경로 확인)
	float R = 0.5f + 0.5f * sinf(ElapsedTime * 1.3f);
	float G = 0.5f + 0.5f * sinf(ElapsedTime * 1.3f + 2.094f);
	float B = 0.5f + 0.5f * sinf(ElapsedTime * 1.3f + 4.188f);
	CenterLogo->SetTintColor(FPVector4{ R, G, B, 1.0f });
}

void AUIHud::ToggleHud()
{
	if (bRootCanvasRegistered)
	{
		RootCanvas->UnregisterAsRootCanvas();
	}
	else
	{
		RootCanvas->RegisterAsRootCanvas();
	}
	bRootCanvasRegistered = !bRootCanvasRegistered;
}

void AUIHud::ToggleBottomBarFade()
{
	bBottomBarFaded = !bBottomBarFaded;
	BottomBar->SetRenderOpacity(bBottomBarFaded ? 0.15f : 1.0f);
}

void AUIHud::ToggleOverlayZOrder()
{
	bOverlayInFront = !bOverlayInFront;
	if (FPCanvasPanelSlot* Slot = RootCanvas->GetSlot(OverlaySquare))
	{
		Slot->ZOrder = bOverlayInFront ? 2 : 0;
	}
}
