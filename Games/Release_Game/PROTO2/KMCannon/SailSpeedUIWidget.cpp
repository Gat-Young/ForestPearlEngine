#include "SailSpeedUIWidget.h"
#include "../GameFont.h"
#include <algorithm>

SailSpeedUIWidget::SailSpeedUIWidget()
{
	Panel.SetTextureName("LoadingWhite");
	Panel.SetTintColor({ 0.04f, 0.08f, 0.14f, 0.78f });
	AddChild(&Panel);
	for (auto& Bar : SpeedLevels)
	{
		Bar.SetTextureName("LoadingWhite");
		AddChild(&Bar);
	}
	for (auto* Text : { &DPadIcon, &SpeedLabel })
	{
		Text->SetFont(GameFont::NAME);
		Text->SetCenterHorizontally(true);
		AddChild(Text);
	}
	DPadIcon.SetText(_T("D-Pad ↑↓"));
	DPadIcon.SetColor({ 1.0f, 0.82f, 0.45f, 1.0f });
	SpeedLabel.SetColor({ 1.0f, 0.96f, 0.86f, 1.0f });
}

SailSpeedUIWidget::~SailSpeedUIWidget()
{
	RemoveAllChildren();
}

void SailSpeedUIWidget::SetSpeedLevel(int Level)
{
	Level = std::clamp(Level, 1, 3);
	if (DisplayedLevel == Level) return;
	DisplayedLevel = Level;
	TCHAR Text[32];
	_stprintf_s(Text, _T("항해 속도 %d / 3"), Level);
	SpeedLabel.SetText(Text);
	for (int i = 0; i < 3; ++i)
		SpeedLevels[i].SetTintColor(i < Level ? FPVector4(1, 0.75f, 0.26f, 1) : FPVector4(0.25f, 0.31f, 0.38f, 1));
}

void SailSpeedUIWidget::Show(const FPVector2& ScreenSize)
{
	if (ScreenSize.x <= 0 || ScreenSize.y <= 0) { Hide(); return; }
	if (!bShown) RegisterAsRootCanvas();
	bShown = true;
	if (LastSize.x == ScreenSize.x && LastSize.y == ScreenSize.y) return;
	LastSize = ScreenSize;
	SetCanvasSize(ScreenSize);
	const float Scale = (std::min)(ScreenSize.x / 1920.0f, ScreenSize.y / 1080.0f);
	auto Place = [&](FPWidget& Widget, float X, float Y, float W, float H)
	{
		auto* Slot = GetSlot(&Widget);
		Slot->AnchorMin = Slot->AnchorMax = { 0, 1 };
		Slot->Alignment = { 0.5f, 0.5f };
		Slot->Position = { X * Scale, Y * Scale };
		Slot->Size = { W * Scale, H * Scale };
	};
	Place(Panel, 681, -48, 250, 54);
	Place(DPadIcon, 609, -57, 96, 20);
	Place(SpeedLabel, 728, -57, 144, 20);
	DPadIcon.SetFontScale(0.48f * Scale);
	SpeedLabel.SetFontScale(0.52f * Scale);
	for (int i = 0; i < 3; ++i)
		Place(SpeedLevels[i], 603.0f + 78 * i, -35, 72, 8);
}

void SailSpeedUIWidget::Hide()
{
	if (bShown) UnregisterAsRootCanvas();
	bShown = false;
}
