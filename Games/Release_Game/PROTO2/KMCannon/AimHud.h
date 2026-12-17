#pragma once
#include "ForestPearlEngine/FPCanvasPanel.h"
#include "ForestPearlEngine/FPTextBlock.h"

class KMGameMode;

class AimHud
{
public:
	~AimHud();
	void Initialize();
	void Update(const KMGameMode& Mode, const FPVector2& Size);

private:
	FPCanvasPanel Canvas;
	FPTextBlock Lines[4];
};
