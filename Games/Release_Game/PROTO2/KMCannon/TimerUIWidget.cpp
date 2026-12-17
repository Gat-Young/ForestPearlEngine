#include "TimerUIWidget.h"
#include "../GameFont.h"
#include <algorithm>
#include <cmath>

TimerUIWidget::TimerUIWidget()
{
	Panel.SetTextureName(PanelTexture);
	TimeText.SetFont(GameFont::NAME);
	TimeText.SetColor({ 1.0f, 0.96f, 0.86f, 1.0f });
	TimeText.SetCenterHorizontally(true);
	AddChild(&Panel);
	AddChild(&TimeText);

	for (FPWidget* Widget : { static_cast<FPWidget*>(&Panel), static_cast<FPWidget*>(&TimeText) })
	{
		FPCanvasPanelSlot* Slot = GetSlot(Widget);
		Slot->AnchorMin = Slot->AnchorMax = Slot->Alignment = { 1.0f, 0.0f };
	}
}

TimerUIWidget::~TimerUIWidget()
{
	RemoveAllChildren();
}

void TimerUIWidget::Show(const FPVector2& ScreenSize, float TimeLeft)
{
	if (ScreenSize.x <= 0.0f || ScreenSize.y <= 0.0f)
	{
		Hide();
		return;
	}

	SetCanvasSize(ScreenSize);
	const float Scale = (std::min)(ScreenSize.x / 1920.0f, ScreenSize.y / 1080.0f);
	FPCanvasPanelSlot* ImageSlot = GetSlot(&Panel);
	ImageSlot->Position = { -24.0f * Scale, 24.0f * Scale };
	ImageSlot->Size = { 256.0f * Scale, 76.0f * Scale };

	FPCanvasPanelSlot* TextSlot = GetSlot(&TimeText);
	TextSlot->Position = { ImageSlot->Position.x, ImageSlot->Position.y + 21.0f * Scale };
	TextSlot->Size = ImageSlot->Size;
	TimeText.SetFontScale(1.0f * Scale);

	const int Seconds = static_cast<int>(std::ceil((std::max)(TimeLeft, 0.0f)));
	if (Seconds != DisplayedSeconds)
	{
		DisplayedSeconds = Seconds;
		TCHAR Text[32];
		_stprintf_s(Text, _T("%02d:%02d"), Seconds / 60, Seconds % 60);
		TimeText.SetText(Text);
	}
	RegisterAsRootCanvas();
}

void TimerUIWidget::Hide()
{
	UnregisterAsRootCanvas();
}
