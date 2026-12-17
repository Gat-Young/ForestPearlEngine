#include "GameResultUIWidget.h"
#include "../GameFont.h"
#include <algorithm>

GameResultUIWidget::GameResultUIWidget(const char* TextureName)
{
	ResultImage.SetTextureName(TextureName);
	RestartText.SetText(_T("Enter 키를 눌러 타이틀로"));
	AddChild(&ResultImage);
	GetSlot(&ResultImage)->Alignment = { 0.5f, 0.5f };

	for (FPTextBlock* Text : { &DefeatedText, &RestartText })
	{
		Text->SetFont(GameFont::NAME);
		Text->SetColor({ 0.09f, 0.075f, 0.055f, 1.0f });
		Text->SetCenterHorizontally(true);
		AddChild(Text);
	}
	for (FPWidget* Widget : { static_cast<FPWidget*>(&ResultImage), static_cast<FPWidget*>(&DefeatedText), static_cast<FPWidget*>(&RestartText) })
	{
		FPCanvasPanelSlot* Slot = GetSlot(Widget);
		Slot->AnchorMin = Slot->AnchorMax = { 0.5f, 0.5f };
	}
}

GameResultUIWidget::~GameResultUIWidget()
{
	RemoveAllChildren();
}

void GameResultUIWidget::Show(const FPVector2& ScreenSize, int DefeatedCount)
{
	if (ScreenSize.x <= 0.0f || ScreenSize.y <= 0.0f)
	{
		Hide();
		return;
	}

	SetCanvasSize(ScreenSize);
	const float Scale = (std::min)(ScreenSize.x / 1920.0f, ScreenSize.y / 1080.0f);
	auto Place = [&](FPWidget& Widget, float Y, float Width, float Height)
	{
		FPCanvasPanelSlot* Slot = GetSlot(&Widget);
		Slot->Size = { Width * Scale, Height * Scale };
		Slot->Position = { 0.0f, Y * Scale };
	};
	Place(ResultImage, -96.0f, 960.0f, 540.0f);
	for (FPTextBlock* Text : { &DefeatedText, &RestartText })
	{
		GetSlot(Text)->Alignment = { 0.5f, 0.0f };
	}
	Place(DefeatedText, 188.0f, 840.0f, 42.0f);
	Place(RestartText, 251.0f, 840.0f, 36.0f);
	DefeatedText.SetFontScale(1.1f * Scale);
	RestartText.SetFontScale(0.8f * Scale);
	if (DefeatedCount != DisplayedCount)
	{
		DisplayedCount = DefeatedCount;
		TCHAR Text[64];
		_stprintf_s(Text, _T("격침한 적선  %d척"), DefeatedCount);
		DefeatedText.SetText(Text);
	}
	RegisterAsRootCanvas();
}

void GameResultUIWidget::Hide()
{
	UnregisterAsRootCanvas();
}

GameWinUIWidget::GameWinUIWidget() : GameResultUIWidget("GameWin")
{
}

GameLoseUIWidget::GameLoseUIWidget() : GameResultUIWidget("GameLose")
{
}
