#include "BattleAreaWarningUIWidget.h"
#include "../GameFont.h"
#include <algorithm>
#include <cmath>

namespace
{
	constexpr float PANEL_WIDTH = 760.0f;
	constexpr float PANEL_HEIGHT = 116.0f;
}

BattleAreaWarningUIWidget::BattleAreaWarningUIWidget()
{
	for (auto* Image : { &Background, &DangerBarBG, &DangerBarFill })
	{
		Image->SetTextureName("LoadingWhite");
		AddChild(Image);
	}
	Background.SetTintColor({ 0.04f, 0.08f, 0.14f, 0.85f });
	DangerBarBG.SetTintColor({ 0.25f, 0.31f, 0.38f, 1.0f });

	for (auto* Text : { &WarningTitle, &WarningMessage, &RemainingDistanceText })
	{
		Text->SetFont(GameFont::NAME);
		Text->SetColor({ 1.0f, 0.96f, 0.86f, 1.0f });
		Text->SetCenterHorizontally(true);
		AddChild(Text);
	}
}

BattleAreaWarningUIWidget::~BattleAreaWarningUIWidget()
{
	RemoveAllChildren();
}

void BattleAreaWarningUIWidget::UpdateLayout(const FPVector2& ScreenSize, float Top)
{
	if (LastSize.x == ScreenSize.x && LastSize.y == ScreenSize.y && LastTop == Top) return;
	LastSize = ScreenSize;
	LastTop = Top;
	SetCanvasSize(ScreenSize);
	const float Scale = (std::min)(ScreenSize.x / 1920.0f, ScreenSize.y / 1080.0f);

	auto Place = [&](FPWidget& Widget, float Y, float Width, float Height)
	{
		auto* Slot = GetSlot(&Widget);
		Slot->AnchorMin = Slot->AnchorMax = Slot->Alignment = { 0.5f, 0.0f };
		Slot->Position = { 0.0f, Top + Y * Scale };
		Slot->Size = { Width * Scale, Height * Scale };
	};
	Place(Background, 0.0f, PANEL_WIDTH, PANEL_HEIGHT);
	Place(WarningTitle, 9.0f, PANEL_WIDTH, 32.0f);
	Place(WarningMessage, 43.0f, PANEL_WIDTH, 24.0f);
	Place(RemainingDistanceText, 69.0f, PANEL_WIDTH, 23.0f);
	Place(DangerBarBG, 99.0f, 700.0f, 7.0f);
	Place(DangerBarFill, 99.0f, 700.0f, 7.0f);
	WarningTitle.SetFontScale(0.86f * Scale);
	WarningMessage.SetFontScale(0.60f * Scale);
	RemainingDistanceText.SetFontScale(0.56f * Scale);
}

void BattleAreaWarningUIWidget::Update(const FPVector2& ScreenSize, EBattleAreaState AreaState,
	float RemainingDistance, float DangerRatio, float Top)
{
	if (AreaState == EBattleAreaState::Safe || AreaState == EBattleAreaState::Defeated
		|| ScreenSize.x <= 0.0f || ScreenSize.y <= 0.0f)
	{
		Hide();
		return;
	}

	UpdateLayout(ScreenSize, Top);
	if (DisplayedState != AreaState)
	{
		DisplayedState = AreaState;
		const bool bOutside = AreaState == EBattleAreaState::OutOfBounds;
		const FPVector4 Color = bOutside ? FPVector4(1.0f, 0.20f, 0.16f, 1.0f) : FPVector4(1.0f, 0.75f, 0.26f, 1.0f);
		WarningTitle.SetText(bOutside ? _T("작전 구역을 벗어났습니다") : _T("작전 구역 경계 접근"));
		WarningMessage.SetText(bOutside ? _T("즉시 복귀하십시오. 더 나가면 패배합니다.") : _T("항로를 변경하십시오."));
		WarningTitle.SetColor(Color);
		DangerBarFill.SetTintColor(Color);
	}

	const int Meters = static_cast<int>(std::ceil(RemainingDistance));
	if (DisplayedDistance != Meters)
	{
		DisplayedDistance = Meters;
		TCHAR Text[64];
		_stprintf_s(Text, _T("패배선까지 %d m"), Meters);
		RemainingDistanceText.SetText(Text);
	}
	const float Ratio = std::clamp(DangerRatio, 0.0f, 1.0f);
	DangerBarFill.SetCropRight(1.0f - Ratio);
	DangerBarFill.SetVisibility(Ratio > 0.0f);
	if (!bShown) RegisterAsRootCanvas();
	bShown = true;
}

void BattleAreaWarningUIWidget::Hide()
{
	if (bShown) UnregisterAsRootCanvas();
	bShown = false;
}
