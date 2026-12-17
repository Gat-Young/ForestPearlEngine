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
#include <Windows.h>
#include <algorithm>
#include <cmath>
#include <iostream>

namespace
{
	constexpr float BATTLE_TIME = 600.0f;
	constexpr int LOBBY_CAMERA = 3;
	constexpr float LOBBY_CAMERA_BLEND = 2.0f;
	constexpr float LOBBY_CAMERA_ORBIT = 10.0f;
	const int SCORE_HIT = 100;
	const float HIT_DAMAGE = 10.0f;			//포탄 한 발이 깎는 체력 (초기 테스트 값)
	const int SCORE_CRITICAL_BONUS = 200;	//크리티컬 = 100 + 200

	//상태 표 : 순서 = EPhase = P+1 ~ P+7
	struct PhaseDesc
	{
		float  Duration;		//0 = 시간으로 안 넘어감 (Enter · P키 · 전투 시간 대기)
		EPhase Next;
		int    Cam;				//도착 카메라 = Ship 카메라 프리셋 번호 (V+1 = 0)
		float  CamBlend;		//지금 카메라(사용자가 돌리고 옮긴 그대로) → Cam 까지 걸리는 시간 (초). 0 = 상태 들어갈 때 바로 Cam
		float  OrbitSpeed;		//카메라가 CameraPivot 중심으로 도는 요 속도 (도/초). 0 = 안 돎. 상태가 바뀌면 원래 방향으로
		float  SailSpeed;		//배 앞으로 (m/s). 적 배는 따로 항해 (EnemyShip · EnemyAI)
		bool   bEnemyShown, bEnemyAI;	//적 배가 보이나 · AI 가 도나 (항해 중에도 순찰 · 탐색 · 전투)
		bool   bMouseAlways;	//true = 마우스만 움직여도 카메라 회전 / false = 오른쪽 버튼 누른 동안만 (; 로 바꾼 것도 상태 바뀌면 이 값으로)
		bool   bCanMove;		//W A S D 로 배 움직임 (Ship::Move)
		bool   bCanFire;		//포 발사 (Ship::CannonInput)
	};
	const PhaseDesc PHASE[] =
	{
		//  Duration  Next           Cam  CamBlend  Orbit  Sail  적보임  적AI  마우스항상  이동  발사
		{ 0.0f, EPhase::LobbyToSail, LOBBY_CAMERA, LOBBY_CAMERA_BLEND, LOBBY_CAMERA_ORBIT, 0.0f, false, false, false, false, true },	//P+1 Lobby : 타이틀 (Letterbox 가 다 사라진 Sail 부터 이동)

		{ 2.0f, EPhase::Sail,          1, 2.0f,  0.0f, 0.0f, false, false, false, false,  false },	//P+2 LobbyToSail   : 카메라 이동
		{ 2.0f, EPhase::SailToBattle,  1, 0.0f,  0.0f, 5.0f, true,  true,  true,  true,  true  },	//P+3 Sail : 항해 후 전투 진입

		{ 4.0f, EPhase::Battle,        1, 0.0f,  0.0f, 5.0f, true,  true,  true,  true,  true  },	//P+4 SailToBattle  : Sail 과 같음 (이동 · 발사 · UI 이어짐. 제한 시간은 Sail 부터 계속 줄어듦)
		{ 0.0f, EPhase::Result,        1, 0.0f,  0.0f, 5.0f, true,  true,  true,  true,  true  },	//P+5 Battle        : 계속 항해 + 적 사격, 시간 끝 → 결과

		{ 0.0f, EPhase::ResultToLobby, LOBBY_CAMERA, LOBBY_CAMERA_BLEND, LOBBY_CAMERA_ORBIT, 0.0f, true, false, false, false, false },

		{ 1.0f, EPhase::Lobby,         2, 1.0f,  0.0f, 0.0f, false, false, false, false, false },	//P+7 ResultToLobby : 카메라 이동 → 시간 끝 = 로비
	};
	static_assert(sizeof(PHASE) / sizeof(PHASE[0]) == (int)EPhase::COUNT, "PHASE 표 줄 수 = EPhase 개수");

	const float LETTERBOX_MARGIN = 0.25f;	//로비(타이틀)에서의 Letterbox 두께 (Cinema_Letterbox_Material 의 Margin 기본값과 같음)
	const float RESULT_LETTERBOX_TIME = 1.0f;	//결과(승리 · 패배)에 들어와 Letterbox 가 0 → LETTERBOX_MARGIN 으로 늘어나는 시간 (초)

	bool IsKeyHeld(int K) { return (GetAsyncKeyState(K) & 0x8000) != 0; }
}

void KMGameMode::Start()
{
	Player = static_cast<Ship*>(FPGameplayStatics::GetActorOfClass(GetWorld(), "Ship"));

	RefreshEnemies();
	EnemySpawns.clear();
	for (EnemyShip* e : Enemies)
		EnemySpawns.push_back({ e->GetEnemyClassName(), e->GetName(), e->GetSpawnLocation(), e->GetSpawnRotation() });
	SetPhase(EPhase::Lobby);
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
	}
	RefreshEnemies();	//새로 만든 적 · 모델이 목록 · Actor 수에 들어가게
}

//GetAllActorsOfClass 는 클래스 이름이 정확히 같은 것만 찾아서 자식 EnemyShip 을 못 찾음 → EnemyShip::GetAll (dynamic_cast)
void KMGameMode::RefreshEnemies()
{
	KnownActorCount = GetWorld()->GetGameActorList().size();
	EnemyShip::GetAll(GetWorld(), Enemies);
}

void KMGameMode::SetPhase(EPhase P)
{
	if (Player == nullptr) return;
	const PhaseDesc& d = PHASE[(int)P];
	const bool bWasPlayUI = IsPlayUI();		//항해 · 전투끼리 넘어갈 때는 제한 시간을 되돌리지 않음
	State.Phase = P;
	State.PhaseTime = 0;

	//카메라 이동 출발 = 지금 보이는 그대로 (V+숫자 · Shift 조정 · W A S D 회전 · 로비 회전 포함)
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
		break;
	case EPhase::Lobby:				//배 처음 자리 (P+1 로 바로 와도). 카메라까지 처음으로 = F9
		Player->ResetShipToStart();
		Player->PlayerState = {};
		State.Result = EResult::None;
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
		}
		break;
	case EPhase::Result:
		if (State.Result == EResult::None) State.Result = EResult::Draw;	//P+6 강제 = 판정 없음 → 무승부
		break;
	default: break;
	}

	if (d.CamBlend <= 0)
	{
		Player->ClearCameraTurn();	//W A S D 로 돌린 것 취소
		Player->ApplyCameraPreset(d.Cam);
	}
	Player->SailSpeed = d.SailSpeed;
	Player->bMouseLookNeedsRButton = !d.bMouseAlways;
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

//Letterbox 두께 : 로비(P+1, 타이틀 이미지가 보이는 동안)와 결과(승리 · 패배)에서 LETTERBOX_MARGIN, 그 밖의 상태는 0
//결과에 들어오면 RESULT_LETTERBOX_TIME 동안 0 → LETTERBOX_MARGIN 으로 점점 늘어남
//Enter 로 시작하면 P+2(LobbyToSail) 동안 Margin 이 LETTERBOX_MARGIN → 0 으로 점점 줄어 사라짐
//  PhaseImageHud 의 타이틀 이미지 FadeOut(P+2 의 Duration 동안 투명도 1 → 0, 게임 시간)과 같은 시간 · 같은 직선 곡선이라 둘이 함께 사라짐 (일시정지 중엔 같이 멈춤)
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
	if (Player == nullptr) { __super::Tick(); return; }

	const bool bEnterPressed = IsKeyHeld(VK_RETURN);
	const bool bNewEnter = bEnterPressed && !bEnterHeld;
	bEnterHeld = bEnterPressed;
	if (!bEnterPressed) bBlockEnterStart = false;
	if (bNewEnter && IsResultReady() && !Record.OwnsKeys())
	{
		//결과에서 Enter = 타이틀(로비)로 복귀. 눌린 채로 남은 Enter 가 바로 게임 시작으로 이어지지 않게 뗄 때까지 막음 (OnKey)
		Restart();
		Player->ApplyCameraPreset(LOBBY_CAMERA);
		SetPhase(EPhase::Lobby);
		bBlockEnterStart = true;
		__super::Tick();
		return;
	}

	//Esc : 설정창 열기 / 닫기 (누른 순간 한 번만). 결과 화면 번호 입력 · 랭킹이 열려 있으면 그쪽이 먼저 씀
	bool bPrevEsc = bEscHeld;
	bEscHeld = IsKeyHeld(VK_ESCAPE);
	if (bEscHeld && !bPrevEsc && State.Phase != EPhase::Result && !Record.IsOpen() && !Record.IsRankingOpen())
	{
		if (KMSound* Sound = static_cast<KMSound*>(FPGameplayStatics::GetActorOfClass(GetWorld(), "KMSound")))
		{
			if (bPaused) Sound->PlaySystemPick();	//설정창에서 Esc = 닫기
			else Sound->PlaySystemEsc();			//설정창 열림
		}
		SetPaused(!bPaused);
	}
	//설정창에서 P : 처음부터 하기 (누른 순간 한 번만). P + 숫자 상태 키는 멈춘 동안 안 받으므로 안 겹침
	bool bPrevRestart = bRestartHeld;
	bRestartHeld = IsKeyHeld('P');
	if (bPaused && bRestartHeld && !bPrevRestart)
	{
		if (KMSound* Sound = static_cast<KMSound*>(FPGameplayStatics::GetActorOfClass(GetWorld(), "KMSound"))) Sound->PlaySystemPick();
		Restart();
	}
	if (bPaused) { __super::Tick(); return; }	//멈춘 동안 다른 처리 안 함

	//적 배가 새로 생기거나 사라졌으면 목록을 다시 모으고 지금 상태의 보임 · AI 를 맞춤
	if (GetWorld()->GetGameActorList().size() != KnownActorCount)
	{
		RefreshEnemies();
		const PhaseDesc& Desc = PHASE[(int)State.Phase];
		for (EnemyShip* e : Enemies) { e->SetShown(Desc.bEnemyShown); e->SetAIActive(Desc.bEnemyAI); }
	}
	if (State.Phase != EPhase::Result || State.Result == EResult::Draw)
		Record.Update(State, Player->PlayerState);

	float dt = GetWorld()->GetGameTimer()->DeltaTime();
	const PhaseDesc& d = PHASE[(int)State.Phase];
	State.PhaseTime += dt;
	UpdateLetterbox();

	//오른Shift + Y : 누른 순간 자동 회전 켬/끔
	bool bPrevOrbitKey = bOrbitToggleHeld;
	bOrbitToggleHeld = IsKeyHeld(VK_RSHIFT) && IsKeyHeld('Y');
	if (bOrbitToggleHeld && !bPrevOrbitKey) bOrbitOn = !bOrbitOn;

#ifdef _DEBUG
	//오른Shift + N : 적 AI 영역 · 사거리 원 표시 켬/끔 (Debug 빌드만)
	bool bPrevDebugKey = bEnemyDebugHeld;
	bEnemyDebugHeld = IsKeyHeld(VK_RSHIFT) && IsKeyHeld('N');
	if (bEnemyDebugHeld && !bPrevDebugKey) EnemyShip::SetDebugDraw(!EnemyShip::IsDebugDraw());
#endif

	if (d.CamBlend > 0.0f && State.PhaseTime - dt < d.CamBlend)
	{
		float t = (std::min)(State.PhaseTime / d.CamBlend, 1.0f);
		t = t * t * (3.0f - 2.0f * t);		//처음 · 끝 부드럽게
		Player->BlendCamera(CamStart, d.Cam, t);
		Player->SetCameraTurn(TurnStartYaw * (1 - t), TurnStartPitch * (1 - t));	//W A S D 회전도 0 으로
	}
	else if (d.OrbitSpeed != 0 && bOrbitOn)	//로비 : 이동 끝난 뒤 카메라 요 회전
	{
		Player->AddCameraTurn(d.OrbitSpeed * dt);
	}

	if (d.bEnemyAI)
	{
		if (IsPlayUI())
			State.BattleTimeLeft = (std::max)(State.BattleTimeLeft - dt, 0.0f);
		State.DefeatedShips = 0;
		for (const EnemySpawn& Spawn : EnemySpawns)
		{
			const auto Alive = std::find_if(Enemies.begin(), Enemies.end(), [&](EnemyShip* Enemy)
				{ return Enemy->GetName() == Spawn.Name && !Enemy->GetHealth().IsDead(); });
			if (Alive == Enemies.end()) ++State.DefeatedShips;
		}

		if (Player->Health.IsDead()) EndBattle(EResult::Lose);
		else if (!EnemySpawns.empty() && State.DefeatedShips == static_cast<int>(EnemySpawns.size()))
			EndBattle(EResult::Win);
		else if (IsPlayUI() && State.BattleTimeLeft <= 0.0f) EndBattle(EResult::Lose);
	}
	if (State.Phase == EPhase::Result)
	{
		if (State.Result == EResult::Lose)
		{
			if (ShipModel* Model = Player->GetModel())
				Model->UpdateSinking(State.PhaseTime, dt, Player->GetActorLocation().y);
		}
	}
	else if (d.Duration > 0 && State.PhaseTime >= d.Duration)
	{
		SetPhase(d.Next);
	}

	__super::Tick();
}

void KMGameMode::EndBattle(EResult R)
{
	State.Result = R;
	SetPhase(EPhase::Result);
	if (R == EResult::Lose)
	{
		if (ShipModel* Model = Player->GetModel()) Model->BeginSinking();
	}
}

bool KMGameMode::IsResultReady() const
{
	if (State.Phase != EPhase::Result) return false;
	const float ReadyTime = State.Result == EResult::Lose ? ShipModel::SinkDuration : LOBBY_CAMERA_BLEND;
	return State.PhaseTime >= ReadyTime;
}

bool KMGameMode::OnKey()
{
	if (State.Phase == EPhase::Result) return true;

	if (IsKeyHeld('P'))
	{
		for (int i = 0; i < (int)EPhase::COUNT; i++)
			if (IsKeyHeld('1' + i)) { SetPhase((EPhase)i); break; }
		return true;		//P 누른 채 숫자 = 상태 키 (대포 · 카메라 안 함)
	}

	//오른Shift + Enter : 어느 상태든 다음 상태로 (표의 Next)
	if (IsKeyHeld(VK_RSHIFT) && IsKeyHeld(VK_RETURN) && !Record.OwnsKeys())
	{
		SetPhase(PHASE[(int)State.Phase].Next);
		return true;
	}

	bool bDigit = false;
	for (int i = 0; i < (int)EPhase::COUNT; i++) bDigit |= IsKeyHeld('1' + i);

	//로비에서는 기존 시작 카메라 연출로 넘어간다.
	if (IsKeyHeld(VK_RETURN) && !bDigit && !Record.OwnsKeys() && !bBlockEnterStart && State.Phase == EPhase::Lobby)
	{
		SetPhase(PHASE[(int)State.Phase].Next);
		return true;
	}
	return false;
}

float KMGameMode::GetPhaseDuration() const
{
	return PHASE[(int)State.Phase].Duration;
}

void KMGameMode::Restart()
{
	SetPaused(false);
	Player->ResetToStart();			//배 · 카메라 처음 자리 (F9)
	//레벨의 배 모델 전부 (내 배 · 적) 붙은 불 · 흔들림 → 새 연기 안 나옴
	std::vector<ShipModel*> Models;
	ShipModel::GetAll(GetWorld(), Models);
	for (ShipModel* m : Models) m->ClearDamage();

	//멈춘 동안 공중에 있던 포탄 : 남기면 새 로비에서 내 배에 떨어져 맞은 수가 올라감
	std::vector<FPActor*> Balls;
	FPGameplayStatics::GetAllActorsOfClass(GetWorld(), "CannonBall", Balls);
	for (FPActor* a : Balls) static_cast<CannonBall*>(a)->KillAll();
	FPEffectSystemManager* Effects = static_cast<FPEffectSystemManager*>(FPGameInstance::Get().GetEffectSystemManager());
	Effects->GetOrCreate<HitIndicator>()->Reset();				//착탄 예고 원
	Effects->GetOrCreate<CannonFireEffectSystem>()->Reset();	//이미 뿜은 연기 · 섬광 · 포구 빛 (불은 위에서 지웠지만 연기는 남아 있음)

	//고물 거품(Decal Pool) : EffectSystem Reset 과 별개로 ShipWakeFX 가 들고 있으므로 이전 전투 자리에 남지 않게 함께 지움
	if (FPActor* WakeActor = FPGameplayStatics::GetActorOfClass(GetWorld(), "ShipWakeFX")) static_cast<ShipWakeFX*>(WakeActor)->ResetSternFoams();

	SetPhase(EPhase::Lobby);		//기록 · 결과 초기화, 적 숨김 (적 불 · 흔들림도 정리), 로비 카메라로 이동
	std::cout << "[GameMode] 처음부터 : 배 모델 " << Models.size() << " 척 불 정리" << std::endl;
}

void KMGameMode::SetPaused(bool bPause)
{
	if (bPaused == bPause) return;
	bPaused = bPause;
	FPGameTimer* Timer = GetWorld()->GetGameTimer();
	if (bPaused) Timer->Stop();
	else Timer->Start();
	std::cout << "[GameMode] " << (bPaused ? "일시정지" : "이어하기") << std::endl;
}

bool KMGameMode::CanMove() const { return PHASE[(int)State.Phase].bCanMove; }
bool KMGameMode::CanFire() const { return PHASE[(int)State.Phase].bCanFire; }

bool KMGameMode::IsPlayUI() const
{
	return State.Phase == EPhase::Sail || State.Phase == EPhase::SailToBattle || State.Phase == EPhase::Battle;
}

void KMGameMode::OnShot(int Count)
{
	if (Player != nullptr) Player->PlayerState.Shots += Count;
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

void KMGameMode::ApplyHitDamage(ShipModel* Victim)
{
	if (Victim == nullptr || Player == nullptr || !PHASE[(int)State.Phase].bEnemyAI) return;	//적 AI 가 켜진 상태 (적 배 · 체력 바가 보이는 동안) 만
	if (Victim->GetTeam() == ETeam::Player)
	{
		Player->Health.TakeDamage(HIT_DAMAGE);
		return;
	}
	for (EnemyShip* Enemy : Enemies)
		if (Enemy->GetModel() == Victim) { Enemy->TakeDamage(HIT_DAMAGE); return; }
}

void KMGameMode::UpdateScore()
{
	KMPlayerState& S = Player->PlayerState;
	S.Score = S.Hits * SCORE_HIT + S.CriticalHits * SCORE_CRITICAL_BONUS;
}
