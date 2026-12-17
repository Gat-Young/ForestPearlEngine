#pragma once

#include "ForestPearlEngine/FPCanvasPanel.h"
#include "ForestPearlEngine/FPImage.h"
#include "PlayerAttackDirection.h"

class PlayerAttackUIWidget final : public FPCanvasPanel
{
private:
	FPImage Wheel;
	FPImage Front;
	FPImage Left;
	FPImage Right;
	FPImage Selection;

public:
	PlayerAttackUIWidget();
	~PlayerAttackUIWidget() override;
	PlayerAttackUIWidget(const PlayerAttackUIWidget&) = delete;
	PlayerAttackUIWidget& operator=(const PlayerAttackUIWidget&) = delete;

	void UpdateLayout(const FPVector2& ScreenSize, EPlayerAttackDirection Direction, bool bShow);
};
