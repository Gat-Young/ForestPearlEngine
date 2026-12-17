#pragma once

#include "ForestPearlEngine/FPCanvasPanel.h"
#include "ForestPearlEngine/FPImage.h"
#include "ForestPearlEngine/FPTextBlock.h"

class GameResultUIWidget : public FPCanvasPanel
{
private:
	FPImage ResultImage;
	FPTextBlock DefeatedText;
	FPTextBlock RestartText;
	int DisplayedCount = -1;

protected:
	explicit GameResultUIWidget(const char* TextureName);

public:
	~GameResultUIWidget() override;
	GameResultUIWidget(const GameResultUIWidget&) = delete;
	GameResultUIWidget& operator=(const GameResultUIWidget&) = delete;

	void Show(const FPVector2& ScreenSize, int DefeatedCount);
	void Hide();
};

class GameWinUIWidget final : public GameResultUIWidget
{
public:
	GameWinUIWidget();
};

class GameLoseUIWidget final : public GameResultUIWidget
{
public:
	GameLoseUIWidget();
};
