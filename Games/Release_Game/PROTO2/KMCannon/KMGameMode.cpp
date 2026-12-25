#include "KMGameMode.h"
#include "EnemyShip.h"
#include "ShipModel.h"
#include "HitIndicator.h"
#include "KMSound.h"
#include "CannonFireEffectSystem.h"
#include "ShipWakeFX.h"
#include "ForestPearlEngine/FPEffectSystemManager.h"
#include "ForestPearlEngine/FPGameInstance.h"
#include "ForestPearlEngine/FPCameraComponent.h"
#include "../Ship.h"
#include "ForestPearlEngine/FPGameTimer.h"
#include "ForestPearlEngine/FPWorld.h"
#include "ForestPearlEngine/Utility/FPGameplayStatics.h"
#include "../FreeCamPawn.h"
#include "ForestPearlEngine/FPAController.h"
#include "ForestPearlEngine/ForestPearlEngine.h"
#include <algorithm>
#include <unordered_map>
#include <map>
#include <utility>
#include <cmath>
#include <iostream>

namespace
{
	constexpr float BATTLE_TIME = 1800.0f;
	constexpr int LOBBY_CAMERA = 3;
	constexpr float LOBBY_CAMERA_BLEND = 2.0f;
	constexpr float LOBBY_CAMERA_ORBIT = 10.0f;
	const int SCORE_HIT = 100;
	const int SCORE_CRITICAL_BONUS = 200;	//크리티컬 = 100 + 200

	// 항해부터 전투까지는 조작과 제한 시간을 이어간다.
	struct PhaseDesc
	{
		float Duration;
		EPhase Next;
		int Cam;
		float CamBlend, OrbitSpeed;
		bool bEnemyShown, bEnemyAI;
	};
	const PhaseDesc PHASE[] =
	{
		{ 0.0f, EPhase::LobbyToSail, LOBBY_CAMERA, LOBBY_CAMERA_BLEND, LOBBY_CAMERA_ORBIT, false, false },
		{ 2.0f, EPhase::Sail, 1, 2.0f, 0.0f, false, false },
		{ 2.0f, EPhase::SailToBattle, 1, 0.0f, 0.0f, true, true },
		{ 4.0f, EPhase::Battle, 1, 0.0f, 0.0f, true, true },
		{ 0.0f, EPhase::Result, 1, 0.0f, 0.0f, true, true },
		{ 0.0f, EPhase::ResultToLobby, LOBBY_CAMERA, LOBBY_CAMERA_BLEND, LOBBY_CAMERA_ORBIT, true, false },
		{ 1.0f, EPhase::Lobby, 2, 1.0f, 0.0f, false, false },
	};
	static_assert(sizeof(PHASE) / sizeof(PHASE[0]) == (int)EPhase::COUNT, "PHASE 표 줄 수 = EPhase 개수");

	const float LETTERBOX_MARGIN = 0.25f;	//로비(타이틀)에서의 Letterbox 두께 (Cinema_Letterbox_Material 의 Margin 기본값과 같음)
	const float RESULT_LETTERBOX_TIME = 1.0f;	//결과(승리 · 패배)에 들어와 Letterbox 가 0 → LETTERBOX_MARGIN 으로 늘어나는 시간 (초)

}

void KMGameMode::Start()
{
	if (!std::isfinite(BattleArea.CenterXZ.x) || !std::isfinite(BattleArea.CenterXZ.y)
		|| !std::isfinite(BattleArea.WarningStart) || !std::isfinite(BattleArea.HalfExtent)
		|| !std::isfinite(BattleArea.DefeatExtent) || BattleArea.HalfExtent <= 0.0f || BattleArea.WarningStart <= 0.0f
		|| BattleArea.HalfExtent >= BattleArea.DefeatExtent || BattleArea.WarningStart >= BattleArea.DefeatExtent)
	{
		//경고선은 경계 안쪽 · 바깥쪽 어디든 둘 수 있음 (둘 다 패배선보다만 안쪽이면 됨)
#if defined(_DEBUG)
		std::cout << "[KMGameMode] 작전 구역 설정 오류 (0 < HalfExtent < DefeatExtent, 0 < WarningStart < DefeatExtent 필요) : 기본값으로 되돌림" << std::endl;
#endif
		BattleArea = {};
	}

	Player = static_cast<Ship*>(FPGameplayStatics::GetActorOfClass(GetWorld(), "Ship"));

	RefreshEnemies();
	RegisterEnemySpawns();
	SetPhase(EPhase::Lobby);
}

void KMGameMode::RegisterEnemySpawns()
{
	//레벨 시작 위치를 기준으로 1km 구역마다 배치된 적 수를 센다.
	constexpr float ZoneSize = 1000.0f;
	auto ZoneOf = [ZoneSize](const FPVector3& Position)
	{
		return std::pair<int, int>{
			static_cast<int>(std::floor(Position.x / ZoneSize + 0.5f)),
			static_cast<int>(std::floor(Position.z / ZoneSize + 0.5f))
		};
	};
	std::map<std::pair<int, int>, size_t> ZoneCounts;
	std::unordered_map<std::string, size_t> Counts;
	for (const auto* Enemy : Enemies)
	{
		++ZoneCounts[ZoneOf(Enemy->GetSpawnLocation())];
		if (const auto* Model = Enemy->GetModel()) ++Counts[Model->GetShipType()];
	}

	//동일 선종의 순번은 처음 배치된 Actor 이름 순서로 고정한다.
	auto OrderedEnemies = Enemies;
	std::sort(OrderedEnemies.begin(), OrderedEnemies.end(), [](EnemyShip* A, EnemyShip* B)
	{
		return A->GetName() < B->GetName();
	});
	constexpr const char* Suffixes[] = {
		u8"가", u8"나", u8"다", u8"라", u8"마", u8"바", u8"사",
		u8"아", u8"자", u8"차", u8"카", u8"타", u8"파", u8"하"
	};
	std::unordered_map<std::string, size_t> Assigned;

	EnemySpawns.clear();
	EnemySpawns.reserve(OrderedEnemies.size());
	for (auto* Enemy : OrderedEnemies)
	{
		std::string Name = u8"적선";
		if (const auto* Model = Enemy->GetModel())
		{
			const auto& Type = Model->GetType();
			if (!Type.DisplayName.empty()) Name = Type.DisplayName;
			if (Counts[Type.Id] > 1)
			{
				const size_t Index = Assigned[Type.Id]++;
				Name += " ";
				Name += Index < sizeof(Suffixes) / sizeof(Suffixes[0])
					? Suffixes[Index] : std::to_string(Index + 1);
			}
		}
		const FPVector3 Location = Enemy->GetSpawnLocation();
		const bool bSoloZone = ZoneCounts.at(ZoneOf(Location)) == 1;
		if (bSoloZone) Enemy->ApplySoloZoneSpeed();
		EnemySpawns.push_back({ Enemy->GetEnemyClassName(), Enemy->GetName(),
			Location, Enemy->GetSpawnRotation(), std::move(Name), bSoloZone });
	}
}

std::string KMGameMode::GetEnemyDisplayName(EnemyShip& Enemy) const
{
	const std::string Name = Enemy.GetName();
	const auto It = std::find_if(EnemySpawns.begin(), EnemySpawns.end(), [&](const EnemySpawn& Spawn)
	{
		return Spawn.Name == Name;
	});
	if (It != EnemySpawns.end()) return It->DisplayName;
	const auto* Model = Enemy.GetModel();
	return Model && !Model->GetType().DisplayName.empty() ? Model->GetType().DisplayName : u8"적선";
}

//처음 놓였던 적 중 지금 없는 것 (체력 0 으로 침몰해 삭제됨) 을 같은 이름 · 처음 자리로 다시 만듦
//  SpawnActor 는 BeginPlay 까지 부른 뒤에 이름을 붙이므로 처음 자리는 SetSpawnPoint 로 따로 정함
void KMGameMode::RespawnEnemies()
{
	for (const EnemySpawn& S : EnemySpawns)
	{
		bool bAlive = false;
		for (EnemyShip* e : Enemies)
			if (e->GetName() == S.Name) { bAlive = true; break; }
		if (bAlive) continue;

		EnemyShip* e = dynamic_cast<EnemyShip*>(GetWorld()->SpawnActor(S.ClassName, S.Name));
		if (e == nullptr) continue;
		e->SetSpawnPoint(S.Location, S.Rotation);
		if (S.bSoloZone) e->ApplySoloZoneSpeed();
	}
	RefreshEnemies();	//새로 만든 적 · 모델이 목록 · Actor 수에 들어가게
}

//GetAllActorsOfClass 는 클래스 이름이 정확히 같은 것만 찾아서 자식 EnemyShip 을 못 찾음 → EnemyShip::GetAll (dynamic_cast)
void KMGameMode::RefreshEnemies()
{
	KnownActorListVersion = GetWorld()->GetActorListVersion();
	EnemyShip::GetAll(GetWorld(), Enemies);
}

void KMGameMode::SetPhase(EPhase P)
{
	if (Player == nullptr) return;
	const PhaseDesc& d = PHASE[(int)P];
	const bool bWasPlayUI = IsPlayUI();		//항해 · 전투끼리 넘어갈 때는 제한 시간을 되돌리지 않음
	State.Phase = P;
	if (!IsPlayUI() || !bWasPlayUI) Player->ClearInput();
	State.PhaseTime = 0;

	if (d.CamBlend > 0)
	{
		CamStart = Player->GetCamera();
		Player->GetCameraTurn(TurnStartYaw, TurnStartPitch);
		TurnStartYaw = remainderf(TurnStartYaw, 360.0f);	//로비에서 여러 바퀴 돌았어도 가까운 쪽으로 (-180 ~ 180)
	}

	switch (P)
	{
	case EPhase::ResultToLobby:		//귀환 시작 = 배를 처음 자리로 (카메라 이동은 새 자리에서 이어짐)
		Player->ResetShipToStart();
		ResetBattleAreaState();
		break;
	case EPhase::Lobby:
		Player->ResetShipToStart();
		ResetBattleAreaState();
		Player->PlayerState = {};
		State.Result = EResult::None;
		State.EndReason = EBattleEndReason::None;
		State.BattleTimeLeft = BATTLE_TIME;
		State.DefeatedShips = 0;
		break;
	case EPhase::Sail:				//제한 시간은 Sail 에서 시작해 Battle 까지 이어서 줄어듦
	case EPhase::SailToBattle:
	case EPhase::Battle:
		if (!bWasPlayUI)
		{
			State.BattleTimeLeft = BATTLE_TIME;
			State.Result = EResult::None;
			State.EndReason = EBattleEndReason::None;
			ResetBattleAreaState();
		}
		break;
	case EPhase::Result:
		if (State.Result == EResult::None) State.Result = EResult::Draw;
		break;
	default: break;
	}

	if (d.CamBlend <= 0 && !(bWasPlayUI && IsPlayUI()))
	{
		Player->ClearCameraTurn();
		Player->ApplyCameraPreset(d.Cam);
	}
	if (FPCameraComponent* Cam = Player->GetPlayerCamera()) { if (P == EPhase::Lobby) Cam->BloomON(); else Cam->BloomOFF(); }	//블룸 : P1 (로비) 에서만 켬

	UpdateLetterbox();								//Letterbox : 로비에서만 켬

	//적 배 : 자리 · 항해 · 전투는 EnemyShip 이 독립적으로 정함. 여기서는 보임 · AI 켜기만 지시
	RefreshEnemies();
	if (P == EPhase::Lobby) RespawnEnemies();	//침몰해서 삭제된 적을 다시 만듦
	if (P == EPhase::Lobby)		//게임 (다시) 시작 : 처음 자리 · 방향 · AI · 맞은 불 · 흔들림으로 (다른 상태로 넘어갈 때는 위치를 건드리지 않음)
		for (EnemyShip* e : Enemies) e->ResetToSpawn();
	for (EnemyShip* e : Enemies)
	{
		e->SetShown(d.bEnemyShown);
		e->SetAIActive(d.bEnemyAI);
	}
}

//결과에 들어오면 RESULT_LETTERBOX_TIME 동안 0 → LETTERBOX_MARGIN 으로 점점 늘어남

// 디버그 : 전투 타이머를 멈추거나 다시 진행시킴 (멈춘 동안은 시간이 줄지 않아 시간 초과 패배가 일어나지 않음)
void KMGameMode::ToggleTimerFreeze()
{
	bTimerFrozen = !bTimerFrozen;
	std::cout << "[Debug] 타이머 " << (bTimerFrozen ? "정지 (시간 제한 해제)" : "진행") << std::endl;
}

void KMGameMode::UpdateLetterbox()
{
	if (Player == nullptr) return;

	float Margin = 0.0f;
	if (State.Phase == EPhase::Lobby)
	{
		Margin = LETTERBOX_MARGIN;
	}
	else if (State.Phase == EPhase::LobbyToSail)
	{
		const float Duration = PHASE[(int)State.Phase].Duration;
		const float Left = (Duration > 0.0f) ? (std::max)(1.0f - State.PhaseTime / Duration, 0.0f) : 0.0f;	//타이틀 이미지의 FadeLeft / FadeTime 과 같은 값
		Margin = LETTERBOX_MARGIN * Left;
	}
	else if (State.Phase == EPhase::Result)
	{
		Margin = LETTERBOX_MARGIN * (std::min)(State.PhaseTime / RESULT_LETTERBOX_TIME, 1.0f);
	}

	Player->SetLetterboxMargin(Margin);
}

void KMGameMode::Tick()
{
	if (!bStarted) { bStarted = true; Start(); }
	if (Player == nullptr) return;

	UpdateMatch();

	// 타이머가 멈춰도 컨트롤러는 메뉴와 자유 카메라를 처리한다.
	__super::Tick();
}

void KMGameMode::UpdateMatch()
{
	//적 배가 새로 생기거나 사라졌으면 목록을 다시 모으고 지금 상태의 보임 · AI 를 맞춤
	//  일시정지 중에도 해야 함 : 삭제된 적의 포인터가 Enemies 에 남은 채로 멈추지 않게 (Actor 개수가 아니라 목록 버전으로 비교)
	if (GetWorld()->GetActorListVersion() != KnownActorListVersion)
	{
		RefreshEnemies();
		const PhaseDesc& Desc = PHASE[(int)State.Phase];
		for (EnemyShip* e : Enemies) { e->SetShown(Desc.bEnemyShown); e->SetAIActive(Desc.bEnemyAI); }
	}
	if (IsPaused()) return;

	float dt = GetWorld()->GetGameTimer()->DeltaTime();
	const PhaseDesc& d = PHASE[(int)State.Phase];
	State.PhaseTime += dt;
	UpdateLetterbox();

	if (d.CamBlend > 0.0f && State.PhaseTime - dt < d.CamBlend)
	{
		float t = (std::min)(State.PhaseTime / d.CamBlend, 1.0f);
		t = t * t * (3.0f - 2.0f * t);		//처음 · 끝 부드럽게
		Player->BlendCamera(CamStart, d.Cam, t);
		Player->SetCameraTurn(TurnStartYaw * (1 - t), TurnStartPitch * (1 - t));
	}
	else if (d.OrbitSpeed != 0)	//로비 : 이동 끝난 뒤 카메라 요 회전
	{
		Player->AddCameraTurn(d.OrbitSpeed * dt);
	}

	if (d.bEnemyAI)
	{
		if (IsPlayUI() && !bTimerFrozen)
			State.BattleTimeLeft = (std::max)(State.BattleTimeLeft - dt, 0.0f);
		State.DefeatedShips = 0;
		for (const EnemySpawn& Spawn : EnemySpawns)
		{
			const auto Alive = std::find_if(Enemies.begin(), Enemies.end(), [&](EnemyShip* Enemy)
				{ return Enemy->GetName() == Spawn.Name && !Enemy->GetHealth().IsDead(); });
			if (Alive == Enemies.end()) ++State.DefeatedShips;
		}
	}

	if (IsPlayUI() && State.Result == EResult::None)
	{
		UpdateBattleAreaState();
		if (d.bEnemyAI && Player->Health.IsDead())
		{
			EndBattle(EResult::Lose, EBattleEndReason::PlayerDestroyed);
			return;
		}
		if (State.BattleAreaState == EBattleAreaState::Defeated)
		{
			EndBattle(EResult::Lose, EBattleEndReason::OutOfBounds);
			return;
		}
		if (d.bEnemyAI && !EnemySpawns.empty() && State.DefeatedShips == static_cast<int>(EnemySpawns.size()))
		{
			EndBattle(EResult::Win, EBattleEndReason::AllEnemiesDefeated);
			return;
		}
		if (d.bEnemyAI && State.BattleTimeLeft <= 0.0f)
		{
			EndBattle(EResult::Lose, EBattleEndReason::TimeExpired);
			return;
		}
	}
	if (State.Phase == EPhase::Result)
	{
		if (IsSinkingDefeat())
		{
			if (ShipModel* Model = Player->GetModel())
				Model->UpdateSinking(State.PhaseTime, dt, Player->GetActorLocation().y);
		}
	}
	else if (d.Duration > 0 && State.PhaseTime >= d.Duration)
	{
		SetPhase(d.Next);
	}

}

void KMGameMode::UpdateBattleAreaState()
{
	const FPVector3 P = Player->GetActorLocation();
	const float Dx = std::abs(P.x - BattleArea.CenterXZ.x);
	const float Dz = std::abs(P.z - BattleArea.CenterXZ.y);
	const float Distance = (std::max)(Dx, Dz);
	State.BattleAreaDistance = Distance;
	State.BoundaryRemaining = (std::max)(0.0f, BattleArea.DefeatExtent - Distance);
	State.BoundaryDangerRatio = std::clamp((Distance - BattleArea.WarningStart)
		/ (BattleArea.DefeatExtent - BattleArea.WarningStart), 0.0f, 1.0f);

	//패배 → 경고 시작 전 → 경계 밖 → 경계 안 (경고선 안쪽) 순서 : 경계를 넘었어도 경고선 전까지는 경고를 띄우지 않음
	if (Distance >= BattleArea.DefeatExtent) State.BattleAreaState = EBattleAreaState::Defeated;
	else if (Distance < BattleArea.WarningStart) State.BattleAreaState = EBattleAreaState::Safe;
	else if (Distance > BattleArea.HalfExtent) State.BattleAreaState = EBattleAreaState::OutOfBounds;
	else State.BattleAreaState = EBattleAreaState::Warning;
}

void KMGameMode::ResetBattleAreaState()
{
	State.BattleAreaState = EBattleAreaState::Safe;
	State.BattleAreaDistance = 0.0f;
	State.BoundaryRemaining = BattleArea.DefeatExtent;
	State.BoundaryDangerRatio = 0.0f;
}

void KMGameMode::EndBattle(EResult Result, EBattleEndReason Reason)
{
	if (State.Result != EResult::None) return;
	State.Result = Result;
	State.EndReason = Reason;
	SetPhase(EPhase::Result);
	if (IsSinkingDefeat())
	{
		if (ShipModel* Model = Player->GetModel()) Model->BeginSinking();
	}
}

bool KMGameMode::IsSinkingDefeat() const
{
	return State.Phase == EPhase::Result && State.Result == EResult::Lose
		&& State.EndReason != EBattleEndReason::OutOfBounds;
}

bool KMGameMode::IsResultReady() const
{
	if (State.Phase != EPhase::Result) return false;
	float ReadyTime = LOBBY_CAMERA_BLEND;
	if (IsSinkingDefeat()) ReadyTime = ShipModel::SinkDuration;
	else if (State.EndReason == EBattleEndReason::OutOfBounds) ReadyTime = RESULT_LETTERBOX_TIME;
	return State.PhaseTime >= ReadyTime;
}

EGameInputMode KMGameMode::GetInputMode() const
{
	if (bMenuOpen) return EGameInputMode::Menu;
	return GetBaseInputMode();
}

EGameInputMode KMGameMode::GetBaseInputMode() const
{
	if (bFreeCam) return EGameInputMode::FreeCam;
	if (State.Phase == EPhase::Lobby) return EGameInputMode::Title;
	if (State.Phase == EPhase::Result) return EGameInputMode::Result;
	return IsPlayUI() ? EGameInputMode::Gameplay : EGameInputMode::Transition;
}

void KMGameMode::StartGame()
{
	if (GetInputMode() != EGameInputMode::Title) return;
	ClearBattleEffects();
	Player->PlayerState = {};
	Player->ResetShake();
	SetPhase(EPhase::LobbyToSail);
}

void KMGameMode::OpenMenu()
{
	if (bMenuOpen) return;
	bMenuOpen = true;
	if (!bFreeCam) SetPaused(true);
	if (auto* Sound = static_cast<KMSound*>(FPGameplayStatics::GetActorOfClass(GetWorld(), "KMSound")))
		Sound->PlaySystemEsc();
}

void KMGameMode::CloseMenu()
{
	if (!bMenuOpen) return;
	bMenuOpen = false;
	if (!bFreeCam) SetPaused(false);
	if (auto* Sound = static_cast<KMSound*>(FPGameplayStatics::GetActorOfClass(GetWorld(), "KMSound")))
		Sound->PlaySystemPick();
}

void KMGameMode::RequestExitGame()
{
	ForestPearlEngine::GetGameEngine().StopEngine();
}

void KMGameMode::EnterFreeCam()
{
	if (IsPaused() || !Player || !Player->GetPlayerCamera()) return;
	if (!FreeCam) FreeCam = static_cast<FreeCamPawn*>(GetWorld()->SpawnActor("FreeCamPawn", "FreeCam"));
	if (!FreeCam) return;
	bFreeCam = true;
	SetPaused(true);
	FreeCam->ActivateFrom(Player->GetPlayerCamera());
	GetWorld()->GetController(0)->Possess(FreeCam);
}

float KMGameMode::GetPhaseDuration() const
{
	return PHASE[(int)State.Phase].Duration;
}

void KMGameMode::Restart()
{
	if (bFreeCam)
	{
		FreeCam->Deactivate();
		Player->GetPlayerCamera()->SetActive(true);
		GetWorld()->GetController(0)->Possess(Player);
	}
	const bool bResume = IsPaused();
	bMenuOpen = bFreeCam = false;
	ClearBattleEffects();
	if (bResume) SetPaused(false);
	Player->ResetToStart();
	Player->ApplyCameraPreset(LOBBY_CAMERA);
	SetPhase(EPhase::Lobby);
}

void KMGameMode::ClearBattleEffects()
{
	if (auto* Sound = static_cast<KMSound*>(FPGameplayStatics::GetActorOfClass(GetWorld(), "KMSound")))
		Sound->ResetBattleSounds();
	//레벨의 배 모델 전부 (내 배 · 적) 붙은 불 · 흔들림 → 새 연기 안 나옴
	std::vector<ShipModel*> Models;
	ShipModel::GetAll(GetWorld(), Models);
	for (ShipModel* m : Models) { m->ClearDamage(); m->ResetCannons(); }

	//멈춘 동안 공중에 있던 포탄 : 남기면 새 로비에서 내 배에 떨어져 맞은 수가 올라감
	std::vector<FPActor*> Balls;
	FPGameplayStatics::GetAllActorsOfClass(GetWorld(), "CannonBall", Balls);
	for (FPActor* a : Balls) static_cast<CannonBall*>(a)->KillAll();
	FPEffectSystemManager* Effects = static_cast<FPEffectSystemManager*>(FPGameInstance::Get().GetEffectSystemManager());
	if (auto* Marks = static_cast<HitIndicator*>(FPGameplayStatics::GetActorOfClass(GetWorld(), "HitIndicator"))) Marks->Reset();				//착탄 예고 원
	Effects->GetOrCreate<CannonFireEffectSystem>()->Reset();	//이미 뿜은 연기 · 섬광 · 포구 빛 (불은 위에서 지웠지만 연기는 남아 있음)

	//고물 거품(Decal Pool) : EffectSystem Reset 과 별개로 ShipWakeFX 가 들고 있으므로 이전 전투 자리에 남지 않게 함께 지움
	if (FPActor* WakeActor = FPGameplayStatics::GetActorOfClass(GetWorld(), "ShipWakeFX")) static_cast<ShipWakeFX*>(WakeActor)->ResetSternFoams();

}

void KMGameMode::SetPaused(bool bPause)
{
	FPGameTimer* Timer = GetWorld()->GetGameTimer();
	if (bPause)
	{
		Player->ClearInput();
		Timer->Stop();
		Timer->Tick(); // 이번 프레임의 남은 액터와 이펙트에도 즉시 0을 전달한다.
	}
	else
	{
		Timer->Start();
		Timer->Tick(); // 정지 직전의 시각이 한 프레임 동안 다시 쓰이지 않게 한다.
	}
	if (auto* Sound = static_cast<KMSound*>(FPGameplayStatics::GetActorOfClass(GetWorld(), "KMSound")))
		Sound->PauseBattleSounds(bPause);
}

bool KMGameMode::CanMove() const { return GetInputMode() == EGameInputMode::Gameplay; }
bool KMGameMode::CanFire() const { return GetInputMode() == EGameInputMode::Gameplay; }

bool KMGameMode::IsPlayUI() const
{
	return State.Phase == EPhase::Sail || State.Phase == EPhase::SailToBattle || State.Phase == EPhase::Battle;
}

void KMGameMode::OnShot(int Count)
{
	if (Player && CanFire()) Player->PlayerState.Shots += Count;
}

void KMGameMode::OnHit(ETeam Shooter, bool bCritical)
{
	if (Player == nullptr || !IsPlayUI()) return;	//항해 · 전투 (제한 시간이 흐르는 동안) 만
	KMPlayerState& S = Player->PlayerState;
	if (Shooter != ETeam::Player) { S.Damaged++; return; }	//적이 맞힘 = 내 배가 맞음 (점수에는 아직 안 넣음)
	S.Hits++;
	if (bCritical) S.CriticalHits++;
	UpdateScore();
}

void KMGameMode::ApplyHitDamage(ShipModel* Victim, float Damage)
{
	if (Victim == nullptr || Player == nullptr || !PHASE[(int)State.Phase].bEnemyAI) return;	//적 AI 가 켜진 상태 (적 배 · 체력 바가 보이는 동안) 만
	if (Victim->GetTeam() == ETeam::Player)
	{
		Player->Health.TakeDamage(Damage);
		return;
	}
	for (EnemyShip* Enemy : Enemies)
		if (Enemy->GetModel() == Victim) { Enemy->TakeDamage(Damage); return; }
}

void KMGameMode::UpdateScore()
{
	KMPlayerState& S = Player->PlayerState;
	S.Score = S.Hits * SCORE_HIT + S.CriticalHits * SCORE_CRITICAL_BONUS;
}
