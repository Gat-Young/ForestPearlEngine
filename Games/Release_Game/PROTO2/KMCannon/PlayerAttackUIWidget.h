#pragma once

#include "ForestPearlEngine/FPCanvasPanel.h"
#include "ForestPearlEngine/FPImage.h"
#include "PlayerAttackDirection.h"
#include "ForestPearlEngine/FPTextBlock.h"
class Ship;

class PlayerAttackUIWidget final : public FPCanvasPanel
{
private:
	FPImage Wheel;
	FPImage Front;
	FPImage Left;
	FPImage Right;
	FPImage Selection;
	FPImage Rear;
	FPImage Reload[4];
	FPTextBlock Count[4];
	FPImage RamFrame, RamFill, RamButton;
	FPTextBlock RamKey;
	void UpdateRamGauge(Ship& Player, float Scale);

public:
	PlayerAttackUIWidget();
	~PlayerAttackUIWidget() override;
	PlayerAttackUIWidget(const PlayerAttackUIWidget&) = delete;
	PlayerAttackUIWidget& operator=(const PlayerAttackUIWidget&) = delete;

	void UpdateLayout(const FPVector2& ScreenSize, EPlayerAttackDirection Direction, Ship* Player);
};
