#include "KMGameMode.h"
#include "EnemyShip.h"
#include "ShipModel.h"
#include "HitIndicator.h"
#include "KMSound.h"
#include "CannonFireEffectSystem.h"
#include "ForestPearlEngine/FPEffectSystemManager.h"
#include "ForestPearlEngine/FPGameInstance.h"
#include "ForestPearlEngine/FPCameraComponent.h"
#include "../Ship.h"
#include "ForestPearlEngine/FPGameTimer.h"
#include "ForestPearlEngine/FPWorld.h"
#include "ForestPearlEngine/Utility/FPGameplayStatics.h"
#include "ForestPearlEngine/Utility/FPPathManager.h"
#include "ForestPearlEngine/Libraries/nlohmann/json.hpp"
#include <Windows.h>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <fstream>

namespace
{
	const float BATTLE_TIME = 90.0f;		//전투 시간 (초) : 끝나면 무승부
	const int SCORE_HIT = 100;
	const int SCORE_CRITICAL_BONUS = 200;	//크리티컬 = 100 + 200

	//상태 표 : 순서 = EPhase = P+0 ~ P+7
	struct PhaseDesc
	{
		float  Duration;		//0 = 시간으로 안 넘어감 (Enter · P키 · 전투 시간 대기)
		EPhase Next;
		int    Cam;				//도착 카메라 = Ship 카메라 프리셋 번호 (V+1 = 0)
		float  CamBlend;		//지금 카메라(사용자가 돌리고 옮긴 그대로) → Cam 까지 걸리는 시간 (초). 0 = 상태 들어갈 때 바로 Cam
		float  OrbitSpeed;		//카메라가 CameraPivot 중심으로 도는 요 속도 (도/초). 0 = 안 돎. 상태가 바뀌면 원래 방향으로
		float  SailSpeed;		//배 앞으로 (m/s). 적 배는 플레이어를 따라 같이 감 (EnemyShip)
		bool   bEnemyShown, bEnemyAI;
		bool   bMouseAlways;	//true = 마우스만 움직여도 카메라 회전 / false = 오른쪽 버튼 누른 동안만 (; 로 바꾼 것도 상태 바뀌면 이 값으로)
		bool   bCanMove;		//W A S D 로 배 움직임 (Ship::Move)
		bool   bCanFire;		//포 발사 (Ship::CannonInput)
	};
	const PhaseDesc PHASE[] =
	{
		//  Duration  Next           Cam  CamBlend  Orbit  Sail  적보임  적AI  마우스항상  이동  발사
		{ 2.0f, EPhase::Lobby,         2, 0.0f,  0.0f, 0.0f, false, false, false, false, false },	//P+0 PreLobby      : P7 도착 자리에서 잠깐 멈춤 → 시간 끝 = 로비

		{ 0.0f, EPhase::LobbyToSail,   3, 2.0f, 10.0f, 0.0f, false, false, false, true,  true  },	//P+1 Lobby         : 카메라 이동 뒤 요 회전, Enter → 시작

		{ 2.0f, EPhase::Sail,          1, 2.0f,  0.0f, 3.0f, false, false, false, false,  false },	//P+2 LobbyToSail   : 카메라 이동
		{ 0.0f, EPhase::SailToBattle,  1, 0.0f,  0.0f, 5.0f, false, false, true,  true,  true  },	//P+3 Sail          : 배 이동

		{ 12.0f, EPhase::Battle,        1, 0.0f,  0.0f, 5.0f, true,  false, false, true,  false },	//P+4 SailToBattle  : 카메라 + 적 등장
		{ 0.0f, EPhase::Result,        1, 2.0f,  0.0f, 5.0f, true,  true,  true,  true,  true  },	//P+5 Battle        : 계속 항해 + 적 사격, 시간 끝 → 결과

		{ 0.0f, EPhase::ResultToLobby, 1, 0.0f,  0.0f, 0.0f, true,  false, true,  false, false },	//P+6 Result        : 결과 화면, Enter → 로비로

		{ 1.0f, EPhase::PreLobby,      2, 1.0f,  0.0f, 0.0f, false, false, false, false, false },	//P+7 ResultToLobby : 카메라 이동 → 시간 끝 = P0
	};
	static_assert(sizeof(PHASE) / sizeof(PHASE[0]) == (int)EPhase::COUNT, "PHASE 표 줄 수 = EPhase 개수");

	bool IsKeyHeld(int K) { return (GetAsyncKeyState(K) & 0x8000) != 0; }
}

void KMGameMode::Start()
{
	Player = static_cast<Ship*>(FPGameplayStatics::GetActorOfClass(GetWorld(), "Ship"));

	std::vector<FPActor*> Found;
	FPGameplayStatics::GetAllActorsOfClass(GetWorld(), "EnemyShip", Found);
	for (FPActor* a : Found) Enemies.push_back(static_cast<EnemyShip*>(a));
	std::sort(Enemies.begin(), Enemies.end(), [](EnemyShip* A, EnemyShip* B) { return A->GetName() < B->GetName(); });	//찾은 순서는 보장 안 됨
	EnemyCount = (int)Enemies.size();

	LoadBattles();
	SetPhase(EPhase::Lobby);
}

void KMGameMode::LoadBattles()
{
	std::ifstream File(FPPathManager::Get().GetAssetPath("Model/KM/Battles.json"));
	nlohmann::json Json = File ? nlohmann::json::parse(File, nullptr, false) : nlohmann::json(nlohmann::json::value_t::discarded);
	if (Json.is_discarded() || !Json.contains("Battles"))
	{
		std::cout << "[GameMode] Battles.json not found / parse failed → 레벨 그대로" << std::endl;
		return;
	}
	for (const nlohmann::json& B : Json["Battles"])
		Battles.push_back(B.value("Enemies", std::vector<std::string>()));
	State.BattleCount = (int)Battles.size();
}

void KMGameMode::ApplyBattle()
{
	if (Battles.empty()) return;	//파일 없음 = 레벨 · 오른Shift + , . 로 바꾼 그대로
	const std::vector<std::string>& Ids = Battles[State.BattleIndex];
	EnemyCount = (std::min)((int)Ids.size(), (int)Enemies.size());
	for (int i = 0; i < EnemyCount; i++)
	{
		ShipModel* M = Enemies[i]->GetModel();
		if (M != nullptr && !M->SetShipType(Ids[i]))
			std::cout << "[GameMode] Battles.json : 없는 배 종류 " << Ids[i] << " (Ships.json 확인)" << std::endl;
	}
	std::cout << "[GameMode] battle " << State.BattleIndex + 1 << " / " << State.BattleCount << " : enemies " << EnemyCount << std::endl;
}

void KMGameMode::SetPhase(EPhase P)
{
	if (Player == nullptr) return;
	const PhaseDesc& d = PHASE[(int)P];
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
		break;
	case EPhase::Battle:
		State.BattleTimeLeft = BATTLE_TIME;
		State.Result = EResult::None;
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
	//if (FPCameraComponent* Cam = Player->GetPlayerCamera()) Cam->SetBloomEnabled(P == EPhase::Lobby);	//블룸 : P1 (로비) 에서만 켬
	if (FPCameraComponent* Cam = Player->GetPlayerCamera()) Cam->SetBloomEnabled(true);	//블룸 : P1 (로비) 에서만 켬

	if (P == EPhase::SailToBattle) ApplyBattle();	//적 등장 직전에 이번 전투 배 종류 · 수

	for (int i = 0; i < (int)Enemies.size(); i++)	//자리는 EnemyShip 이 플레이어를 따라가며 정함
	{
		EnemyShip* e = Enemies[i];
		bool bIn = i < EnemyCount;					//이번 전투에 안 나오는 적 = 숨김 · AI 끔
		e->SetShown(d.bEnemyShown && bIn);
		e->SetAIActive(d.bEnemyAI && bIn);
		if (P == EPhase::SailToBattle) e->SetMoveMode(EEnemyMove::Formation);	//P4 등장 = 진형 고정으로 되돌림
		if (P == EPhase::SailToBattle) e->BeginEntry(d.Duration);
		else e->EndEntry(!(d.bEnemyShown && bIn));	//보이는 중이면 순간이동 없이 조향으로 계속
		if (P == EPhase::Battle) e->SetMoveMode(EEnemyMove::Steer);	//P5 전투 시작 = 조향 이동으로 (지금 자리에서 이어서)
		if (P == EPhase::Result) e->SetMoveMode(EEnemyMove::Formation);	//P6 결과 = 진형 고정으로
		e->SetMoveStopped(P == EPhase::Result);		//P6 결과 화면 = 적 배 그 자리에 멈춤
	}
}

void KMGameMode::Tick()
{
	if (!bStarted) { bStarted = true; Start(); }
	if (Player == nullptr) { __super::Tick(); return; }

	//Esc : 설정창 열기 / 닫기 (누른 순간 한 번만). 결과 화면 번호 입력 · 랭킹이 열려 있으면 그쪽이 먼저 씀
	bool bPrevEsc = bEscHeld;
	bEscHeld = IsKeyHeld(VK_ESCAPE);
	if (bEscHeld && !bPrevEsc && !Record.IsOpen() && !Record.IsRankingOpen())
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

	UpdateEnemySwitch();
	Record.Update(State, Player->PlayerState);	//결과 화면 R : 기록 저장 입력

	float dt = GetWorld()->GetGameTimer()->DeltaTime();
	const PhaseDesc& d = PHASE[(int)State.Phase];
	State.PhaseTime += dt;

	//오른Shift + Y : 누른 순간 자동 회전 켬/끔
	bool bPrevOrbitKey = bOrbitToggleHeld;
	bOrbitToggleHeld = IsKeyHeld(VK_RSHIFT) && IsKeyHeld('Y');
	if (bOrbitToggleHeld && !bPrevOrbitKey) bOrbitOn = !bOrbitOn;

	if (State.PhaseTime - dt < d.CamBlend)	//카메라 이동 중 (끝 프레임 = t 1 까지 한 번 더)
	{
		float t = (std::min)(State.PhaseTime / d.CamBlend, 1.0f);
		float k = 1.0f - t;
		t = 1.0f - k * k * k;		//도착할 때 천천히 감속 (ease-out)
		Player->BlendCamera(CamStart, d.Cam, t);
		Player->SetCameraTurn(TurnStartYaw * (1 - t), TurnStartPitch * (1 - t));	//W A S D 회전도 0 으로
	}
	else if (d.OrbitSpeed != 0 && bOrbitOn)	//로비 : 이동 끝난 뒤 카메라 요 회전
	{
		Player->AddCameraTurn(d.OrbitSpeed * dt);
	}

	if (State.Phase == EPhase::Battle)
	{
		State.BattleTimeLeft = (std::max)(State.BattleTimeLeft - dt, 0.0f);
		// ponytail: 격침이 아직 없음 → Win (적 다 격침) · Lose (내 배 격침) 판정은 명중 판정이 생기면 여기에
		if (State.BattleTimeLeft <= 0) EndBattle(EResult::Draw);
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
}

void KMGameMode::UpdateEnemySwitch()
{
	// OnKey 는 대포 입력 때만 불려서 매 프레임 확인하려고 Tick 에서
	// 오른Shift + / : 적 이동 방식 교체 (진형 고정 ↔ 조향). 누른 순간 한 번만
	bool bPrevMove = bEnemyMoveKeyHeld;
	bEnemyMoveKeyHeld = IsKeyHeld(VK_RSHIFT) && IsKeyHeld(VK_OEM_2);
	if (bEnemyMoveKeyHeld && !bPrevMove && !Enemies.empty())
	{
		EEnemyMove Next = (EEnemyMove)(((int)Enemies[0]->GetMoveMode() + 1) % (int)EEnemyMove::COUNT);
		for (EnemyShip* e : Enemies) e->SetMoveMode(Next);
		std::cout << "[GameMode] enemy move : " << Enemies[0]->GetMove().Name() << std::endl;
	}

	// 오른Shift + . / , : 적 배 종류 다음 / 이전
	int Dir = 0;
	if (IsKeyHeld(VK_RSHIFT))
	{
		if (IsKeyHeld(VK_OEM_PERIOD)) Dir = +1;		// .
		else if (IsKeyHeld(VK_OEM_COMMA)) Dir = -1;	// ,
	}
	bool bPrev = bEnemySwitchHeld;
	bEnemySwitchHeld = (Dir != 0);
	if (Dir == 0 || bPrev)
		return;

	for (EnemyShip* e : Enemies)
	{
		ShipModel* M = e->GetModel();
		if (M == nullptr) continue;
		M->NextShipType(Dir);
		std::cout << "[GameMode] enemy ship type : " << M->GetShipType() << std::endl;
	}
}

bool KMGameMode::OnKey()
{
	if (IsKeyHeld('P'))
	{
		for (int i = 0; i < (int)EPhase::COUNT; i++)
			if (IsKeyHeld('0' + i)) { SetPhase((EPhase)i); break; }
		if (IsKeyHeld('8') && State.BattleCount > 0)	//P+8 : 다음 전투 (끝 → 처음) 바로 등장
		{
			State.BattleIndex = (State.BattleIndex + 1) % State.BattleCount;
			SetPhase(EPhase::SailToBattle);
		}
		return true;		//P 누른 채 숫자 = 상태 키 (대포 · 카메라 안 함)
	}

	//오른Shift + Enter : 어느 상태든 다음 상태로 (표의 Next)
	if (IsKeyHeld(VK_RSHIFT) && IsKeyHeld(VK_RETURN) && !Record.OwnsKeys())
	{
		SetPhase(PHASE[(int)State.Phase].Next);
		return true;
	}

	bool bDigit = false;
	for (int i = 0; i < (int)EPhase::COUNT; i++) bDigit |= IsKeyHeld('0' + i);

	//Enter 만 : 로비 → 시작, 결과 → 로비로 (= P+7 과 같음)
	if (IsKeyHeld(VK_RETURN) && !bDigit && !Record.OwnsKeys() && (State.Phase == EPhase::Lobby || State.Phase == EPhase::Result))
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
	State.BattleIndex = 0;			//전투 1 부터
	Player->ResetToStart();			//배 · 카메라 처음 자리 (F9)
	//레벨의 배 모델 전부 (내 배 · 적 · 전투에 안 나온 배) 붙은 불 · 흔들림 → 새 연기 안 나옴
	std::vector<FPActor*> Models;
	FPGameplayStatics::GetAllActorsOfClass(GetWorld(), "ShipModel", Models);
	for (FPActor* a : Models) static_cast<ShipModel*>(a)->ClearDamage();

	//멈춘 동안 공중에 있던 포탄 : 남기면 새 로비에서 내 배에 떨어져 맞은 수가 올라감
	std::vector<FPActor*> Balls;
	FPGameplayStatics::GetAllActorsOfClass(GetWorld(), "CannonBall", Balls);
	for (FPActor* a : Balls) static_cast<CannonBall*>(a)->KillAll();
	FPEffectSystemManager* Effects = static_cast<FPEffectSystemManager*>(FPGameInstance::Get().GetEffectSystemManager());
	Effects->GetOrCreate<HitIndicator>()->Reset();				//착탄 예고 원
	Effects->GetOrCreate<CannonFireEffectSystem>()->Reset();	//이미 뿜은 연기 · 섬광 · 포구 빛 (불은 위에서 지웠지만 연기는 남아 있음)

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

void KMGameMode::OnShot(int Count)
{
	if (Player != nullptr) Player->PlayerState.Shots += Count;
}

void KMGameMode::OnHit(ETeam Shooter, bool bCritical)
{
	if (Player == nullptr || State.Phase != EPhase::Battle) return;	//전투 때만
	KMPlayerState& S = Player->PlayerState;
	if (Shooter != ETeam::Player) { S.Damaged++; return; }	//적이 맞힘 = 내 배가 맞음 (점수에는 아직 안 넣음)
	S.Hits++;
	if (bCritical) S.CriticalHits++;
	UpdateScore();
}

void KMGameMode::UpdateScore()
{
	KMPlayerState& S = Player->PlayerState;
	S.Score = S.Hits * SCORE_HIT + S.CriticalHits * SCORE_CRITICAL_BONUS;
}