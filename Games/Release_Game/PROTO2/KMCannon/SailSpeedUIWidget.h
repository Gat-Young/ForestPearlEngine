#pragma once

#include "ForestPearlEngine/FPCanvasPanel.h"
#include "ForestPearlEngine/FPImage.h"
#include "ForestPearlEngine/FPTextBlock.h"

class SailSpeedUIWidget final : public FPCanvasPanel
{
private:
	FPImage Panel;
	FPImage SpeedLevels[3];
	FPTextBlock DPadIcon;
	FPTextBlock SpeedLabel;
	FPVector2 LastSize = { 0, 0 };
	int DisplayedLevel = 0;
	bool bShown = false;

public:
	SailSpeedUIWidget();
	~SailSpeedUIWidget() override;
	SailSpeedUIWidget(const SailSpeedUIWidget&) = delete;
	SailSpeedUIWidget& operator=(const SailSpeedUIWidget&) = delete;

	void SetSpeedLevel(int Level);
	void Show(const FPVector2& ScreenSize);
	void Hide();
};
