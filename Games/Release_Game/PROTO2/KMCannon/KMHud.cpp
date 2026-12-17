#include "KMHud.h"
#include "KMGameMode.h"
#include "EnemyShip.h"
#include <algorithm>
#include "../Ship.h"
#include "ForestPearlEngine/FPWorld.h"
#include "ForestPearlEngine/FPGameInstance.h"
#include "ForestPearlEngine/FPGameProjectSetting.h"
#include "ForestPearlEngine/Utility/FPGameplayStatics.h"

void KMHud::Initialize()
{
	Health.Initialize();
	PhaseImages.Initialize();
	Aim.Initialize();
}

void KMHud::Tick()
{
	PhaseImages.Tick(GetWorld());
	Ship* Player = static_cast<Ship*>(FPGameplayStatics::GetActorOfClass(GetWorld(), "Ship"));
	KMGameMode* Mode = dynamic_cast<KMGameMode*>(GetWorld()->GetAuthGameMode());
	const bool bPlayUI = Mode != nullptr && Mode->IsPlayUI()	//Letterbox 가 다 사라진 직후 (Sail) 부터 UI 켬
		&& !Mode->IsPaused();
	const bool bShowAttackWheel = bPlayUI && Mode->CanFire() && Player != nullptr
		&& Player->GetModel() != nullptr && Player->UsesAttackWheel();
	auto* Setting = static_cast<FPGameProjectSetting*>(FPGameInstance::Get().GetGameProjectSetting());
	const FPVector2 ScreenSize = { (float)Setting->GetDisplayWidth(), (float)Setting->GetDeisplayHeight() };
	std::vector<EnemyShip*> Enemies;
	EnemyShip::GetAll(GetWorld(), Enemies);
	std::sort(Enemies.begin(), Enemies.end(), [](EnemyShip* A, EnemyShip* B) { return A->GetName() < B->GetName(); });
	const float Scale = (std::min)(ScreenSize.x / 1920.0f, ScreenSize.y / 1080.0f);
	float CompassBottom = 0.0f;
	if (bPlayUI && Player && Player->GetModel() && Player->GetPlayerCamera())
		CompassBottom = Compass.Update(ScreenSize, *Player, Enemies);
	else
		Compass.Hide();
	const float EnemyBottom = Health.Tick(GetWorld(), Enemies, CompassBottom + 10.0f * Scale);
	const float WarningTop = (std::max)(CompassBottom, EnemyBottom) + 12.0f * Scale;

	const auto Direction = bShowAttackWheel ? Player->GetAttackDirection() : EPlayerAttackDirection::None;
	AttackWheel.UpdateLayout(ScreenSize, Direction, bShowAttackWheel ? Player : nullptr);
	if (bPlayUI && Mode->CanMove() && Player && Player->GetModel())
	{
		SailSpeedWidget.SetSpeedLevel(Player->GetSailSpeedLevel());
		SailSpeedWidget.Show(ScreenSize);
	}
	else SailSpeedWidget.Hide();
	UpdateMatchWidgets(Mode, ScreenSize, WarningTop);
	if (Mode) Aim.Update(*Mode, ScreenSize);
}

void KMHud::UpdateMatchWidgets(KMGameMode* Mode, const FPVector2& ScreenSize, float WarningTop)
{
	const KMGameState* State = Mode != nullptr ? &Mode->GetState() : nullptr;
	if (State != nullptr && Mode->IsPlayUI() && !Mode->IsPaused())
	{
		BattleTimer.Show(ScreenSize, State->BattleTimeLeft);
		BattleAreaWarning.Update(ScreenSize, State->BattleAreaState, State->BoundaryRemaining, State->BoundaryDangerRatio, WarningTop);
	}
	else
	{
		BattleTimer.Hide();
		BattleAreaWarning.Hide();
	}

	const bool bShowResult = Mode != nullptr && Mode->IsResultReady() && !Mode->IsPaused();
	if (bShowResult && State->Result == EResult::Win)
		GameWin.Show(ScreenSize, State->DefeatedShips);
	else
		GameWin.Hide();
	if (bShowResult && State->Result == EResult::Lose)
		GameLose.Show(ScreenSize, State->DefeatedShips, State->EndReason);
	else
		GameLose.Hide();
}
