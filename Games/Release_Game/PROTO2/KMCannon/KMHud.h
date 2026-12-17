#pragma once
#include "ForestPearlEngine/Object/Actor.h"
#include "AimHud.h"
#include "HealthHud.h"
#include "PhaseImageHud.h"
#include "PlayerAttackUIWidget.h"
#include "GameResultUIWidget.h"
#include "TimerUIWidget.h"
#include "CompassUIWidget.h"
#include "SailSpeedUIWidget.h"
#include "BattleAreaWarningUIWidget.h"
class KMGameMode;

class KMHud : public FPActor
{
public:
	void Initialize() override;
	void BeginPlay() override {}
	void Tick() override;

private:
	AimHud Aim;		//조준 줄 · 크로스헤어
	HealthHud Health;			//체력 바 : 플레이어 (오른쪽 아래) · 전투 중인 적 (위 가운데)
	PhaseImageHud PhaseImages;	//상태별 UI 이미지 (P1 ~ P7 · ESC 설정창)
	PlayerAttackUIWidget AttackWheel;
	TimerUIWidget BattleTimer;
	CompassUIWidget Compass;
	SailSpeedUIWidget SailSpeedWidget;
	BattleAreaWarningUIWidget BattleAreaWarning;
	GameWinUIWidget GameWin;
	GameLoseUIWidget GameLose;

	void UpdateMatchWidgets(KMGameMode* Mode, const FPVector2& ScreenSize, float WarningTop);
};
