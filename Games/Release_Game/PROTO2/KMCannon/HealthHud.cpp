#include "HealthHud.h"
#include "PlayerHealthBarWidget.h"
#include "EnemyHealthBarWidget.h"
#include "EnemyShip.h"
#include "KMGameMode.h"
#include "../Ship.h"
#include "ForestPearlEngine/FPCanvasPanel.h"
#include "ForestPearlEngine/FPWorld.h"
#include "ForestPearlEngine/FPGameInstance.h"
#include "ForestPearlEngine/FPGameProjectSetting.h"
#include "ForestPearlEngine/Utility/FPGameplayStatics.h"
#include <algorithm>

namespace
{
	//2560×1440 기준 크기 · 위치 (px). 실제 화면에선 비율 (가로 · 세로 중 작은 쪽) 만큼 곱함
	const float PLAYER_BAR_W = 416.0f;
	const float PLAYER_BAR_H = 28.0f;
	const float PLAYER_MARGIN_X = 304.0f;	//공격 휠 오른쪽 아래
	const float PLAYER_MARGIN_Y = 116.0f;	//화면 아래에서

	const float ENEMY_BAR_W = 640.0f;
	const float ENEMY_BAR_H = 26.0f;		//바만 (이름 글자 영역 EnemyHealthBarWidget::NameHeight 는 따로)
	const float ENEMY_GAP = 14.0f;			//바 사이
}

HealthHud::~HealthHud()
{
	//Canvas 는 자식을 지우지 않음 → 위젯을 먼저 지우고 (스스로 Canvas 에서 떨어짐) Canvas 를 지움
	ClearEnemyBars();
	delete PlayerBar;
	delete Canvas;
}

void HealthHud::Initialize()
{
	Canvas = new FPCanvasPanel();
	Canvas->RegisterAsRootCanvas();

	PlayerBar = new PlayerHealthBarWidget();
	PlayerBar->SetVisibility(false);
	Canvas->AddChild(PlayerBar);
	if (FPCanvasPanelSlot* Slot = Canvas->GetSlot(PlayerBar))	//화면 왼쪽 아래 기준
	{
		Slot->AnchorMin = { 0.0f, 1.0f };
		Slot->AnchorMax = { 0.0f, 1.0f };
		Slot->Alignment = { 0.0f, 1.0f };
	}
}

void HealthHud::ClearEnemyBars()
{
	for (EnemyBar& E : EnemyBars) delete E.Bar;
	EnemyBars.clear();
}

//레벨의 적과 바를 하나씩 짝지음. 적이 생기거나 사라져 목록이 달라지면 바를 다시 만듦 (사라진 적을 가리키지 않게)
void HealthHud::SyncEnemyBars(const std::vector<EnemyShip*>& Enemies, const KMGameMode* Mode)
{

	bool bSame = Enemies.size() == EnemyBars.size();
	for (size_t i = 0; bSame && i < Enemies.size(); ++i) bSame = (Enemies[i] == EnemyBars[i].Ship);
	if (bSame) return;

	ClearEnemyBars();
	for (EnemyShip* Enemy : Enemies)
	{
		EnemyBar E;
		E.Ship = Enemy;
		E.Bar = new EnemyHealthBarWidget();
		E.Bar->SetEnemyName(Mode ? Mode->GetEnemyDisplayName(*Enemy) : Enemy->GetName());
		E.Bar->SetVisibility(false);
		Canvas->AddChild(E.Bar);
		if (FPCanvasPanelSlot* Slot = Canvas->GetSlot(E.Bar))	//화면 위 가운데 기준
		{
			Slot->AnchorMin = { 0.5f, 0.0f };
			Slot->AnchorMax = { 0.5f, 0.0f };
			Slot->Alignment = { 0.5f, 0.0f };
		}
		EnemyBars.push_back(E);
	}
}

float HealthHud::Tick(FPWorld* World, const std::vector<EnemyShip*>& Enemies, float EnemyTop)
{
	FPGameProjectSetting* Setting = static_cast<FPGameProjectSetting*>(FPGameInstance::Get().GetGameProjectSetting());
	const float W = (float)Setting->GetDisplayWidth(), H = (float)Setting->GetDeisplayHeight();
	const float Scale = (std::min)(W / 2560.0f, H / 1440.0f);
	Canvas->SetCanvasSize({ W, H });

	KMGameMode* Mode = dynamic_cast<KMGameMode*>(World->GetAuthGameMode());
	Ship* Player = static_cast<Ship*>(FPGameplayStatics::GetActorOfClass(World, "Ship"));

	//플레이어 : Letterbox 가 다 사라진 직후 (Sail) 부터 전투 끝까지 (화면 왼쪽 아래)
	const bool bPlaying = Mode != nullptr && !Mode->IsPaused() && Player != nullptr && Mode->IsPlayUI();
	PlayerBar->SetVisibility(bPlaying);
	if (bPlaying)
	{
		PlayerBar->SetHealth(Player->Health.Current, Player->Health.Max);
		if (FPCanvasPanelSlot* Slot = Canvas->GetSlot(PlayerBar))
		{
			Slot->Size = { PLAYER_BAR_W * Scale, PLAYER_BAR_H * Scale };
			Slot->Position = { PLAYER_MARGIN_X * Scale, -PLAYER_MARGIN_Y * Scale };
		}
	}

	//적 : 전투 상태인 적만 위에서부터 쌓아 보임
	SyncEnemyBars(Enemies, Mode);
	const float BarHeight = EnemyHealthBarWidget::NameHeight + ENEMY_BAR_H * Scale;	//이름 글자 영역은 해상도 비율로 안 바뀜
	float Y = EnemyTop;
	float Bottom = 0.0f;
	for (EnemyBar& E : EnemyBars)
	{
		const bool bCombat = bPlaying && !E.Ship->GetHealth().IsDead() && !E.Ship->IsSinking()
			&& IsCombatState(E.Ship->GetAI().GetState());
		E.Bar->SetVisibility(bCombat);
		if (!bCombat) continue;

		const ShipHealth& Health = E.Ship->GetHealth();
		E.Bar->SetHealth(Health.Current, Health.Max);
		if (FPCanvasPanelSlot* Slot = Canvas->GetSlot(E.Bar))
		{
			Slot->Size = { ENEMY_BAR_W * Scale, BarHeight };
			Slot->Position = { 0.0f, Y };
		}
		Bottom = Y + BarHeight;
		Y = Bottom + ENEMY_GAP * Scale;
	}
	return Bottom;
}

void HealthHud::SetHidden(bool bHide)
{
	if (bHide) Canvas->UnregisterAsRootCanvas();
	else Canvas->RegisterAsRootCanvas();	//다시 등록 = 그리기 목록 맨 뒤 → 켤 때 순서 지켜서 부름 (KMHud::Tick)
}
