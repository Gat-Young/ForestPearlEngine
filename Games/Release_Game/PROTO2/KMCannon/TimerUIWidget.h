#pragma once

#include "ForestPearlEngine/FPCanvasPanel.h"
#include "ForestPearlEngine/FPImage.h"
#include "ForestPearlEngine/FPTextBlock.h"

class TimerUIWidget final : public FPCanvasPanel
{
private:
	FPImage Panel;
	FPTextBlock TimeText;
	int DisplayedSeconds = -1;

public:
	static constexpr const char* PanelTexture = "P5_1_proto2-timer-panel_dds";
	TimerUIWidget();
	~TimerUIWidget() override;
	TimerUIWidget(const TimerUIWidget&) = delete;
	TimerUIWidget& operator=(const TimerUIWidget&) = delete;

	void Show(const FPVector2& ScreenSize, float TimeLeft);
	void Hide();
};
