#pragma once

#include "KMGameState.h"
#include "ForestPearlEngine/FPCanvasPanel.h"
#include "ForestPearlEngine/FPImage.h"
#include "ForestPearlEngine/FPTextBlock.h"

class BattleAreaWarningUIWidget final : public FPCanvasPanel
{
private:
	FPImage Background;
	FPImage DangerBarBG;
	FPImage DangerBarFill;
	FPTextBlock WarningTitle;
	FPTextBlock WarningMessage;
	FPTextBlock RemainingDistanceText;
	FPVector2 LastSize = {};
	EBattleAreaState DisplayedState = EBattleAreaState::Safe;
	int DisplayedDistance = -1;
	bool bShown = false;

	void UpdateLayout(const FPVector2& ScreenSize);

public:
	BattleAreaWarningUIWidget();
	~BattleAreaWarningUIWidget() override;
	BattleAreaWarningUIWidget(const BattleAreaWarningUIWidget&) = delete;
	BattleAreaWarningUIWidget& operator=(const BattleAreaWarningUIWidget&) = delete;

	void Update(const FPVector2& ScreenSize, EBattleAreaState AreaState, float RemainingDistance, float DangerRatio);
	void Hide();
};
