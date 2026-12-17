#include "GameController.h"
#include "FreeCamPawn.h"
#include "Ship.h"
#include "KMCannon/KMGameMode.h"
#include "ForestPearlEngine/FPGameInstance.h"
#include "ForestPearlEngine/FPGameTimer.h"
#include "ForestPearlEngine/FPWorld.h"
#include "ForestPearlEngine/Object/Components/InputComponent.h"
#include "ForestPearlEngine/Systems/InputSystem.h"
#include <algorithm>
#include <initializer_list>

namespace
{
	// IMC Priority (초기 값. 바꿔도 됨)
	constexpr int PRIORITY_BASE = 0;		//Title · Transition · Gameplay · Result · FreeCam
	constexpr int PRIORITY_AIMING = 10;
	constexpr int PRIORITY_MENU = 100;
	constexpr int PRIORITY_DEBUG = 200;

	// 게임 패드 Key
	constexpr USHORT Pad(XBOX_GAMEPAD Key) { return static_cast<USHORT>(Key); }
	constexpr USHORT PadA = Pad(XBOX_GAMEPAD::GAMEPAD_A);
	constexpr USHORT PadB = Pad(XBOX_GAMEPAD::GAMEPAD_B);
	constexpr USHORT PadX = Pad(XBOX_GAMEPAD::GAMEPAD_X);
	constexpr USHORT PadY = Pad(XBOX_GAMEPAD::GAMEPAD_Y);
	constexpr USHORT PadLB = Pad(XBOX_GAMEPAD::GAMEPAD_LEFT_SHOULDER);
	constexpr USHORT PadRB = Pad(XBOX_GAMEPAD::GAMEPAD_RIGHT_SHOULDER);
	constexpr USHORT PadStart = Pad(XBOX_GAMEPAD::GAMEPAD_START);
	constexpr USHORT PadBack = Pad(XBOX_GAMEPAD::GAMEPAD_BACK);
	constexpr USHORT PadUp = Pad(XBOX_GAMEPAD::GAMEPAD_DPAD_UP);
	constexpr USHORT PadDown = Pad(XBOX_GAMEPAD::GAMEPAD_DPAD_DOWN);
	constexpr USHORT PadLeft = Pad(XBOX_GAMEPAD::GAMEPAD_DPAD_LEFT);
	constexpr USHORT PadRight = Pad(XBOX_GAMEPAD::GAMEPAD_DPAD_RIGHT);
	constexpr USHORT PadL3 = Pad(XBOX_GAMEPAD::GAMEPAD_LEFT_THUMB);
	constexpr USHORT PadR3 = Pad(XBOX_GAMEPAD::GAMEPAD_RIGHT_THUMB);
	constexpr USHORT PadLT = Pad(XBOX_GAMEPAD::GAMEPAD_LEFT_TRIGER);
	constexpr USHORT PadRT = Pad(XBOX_GAMEPAD::GAMEPAD_RIGHT_TRIGER);
	constexpr USHORT PadLStick = Pad(XBOX_GAMEPAD::GAMEPAD_LSTICK);
	constexpr USHORT PadRStick = Pad(XBOX_GAMEPAD::GAMEPAD_RSTICK);

	// 같은 프레임의 입력 처리 순서 : 모드를 바꾸는 입력 -> 다른 입력의 의미를 바꾸는 입력(LT) -> 일반 입력
	const FModifyInfo Normal = { ESwizzle::XYZ, ENegative::Positive, EInputProcessGroup::NormalAction };
	const FModifyInfo ModifierChange = { ESwizzle::XYZ, ENegative::Positive, EInputProcessGroup::ModifierTransition };
	const FModifyInfo ModeChange = { ESwizzle::XYZ, ENegative::Positive, EInputProcessGroup::ModeTransition };

	void MapKeys(FPInputMappingContext* Context, const char* IAName, std::initializer_list<USHORT> Keys, const FModifyInfo& Info)
	{
		for (USHORT Key : Keys) Context->AddMappingKey(IAName, Key, Info);
	}

	// 타이틀에서 게임 시작 · 결과에서 다시 시작에 쓰는 버튼 (Start · RT · D-Pad 좌우 는 각자 기능이 있으므로 제외, 스틱 이동만으로는 시작하지 않음)
	const std::initializer_list<USHORT> TitleStartButtons = { PadA, PadB, PadX, PadY, PadLB, PadRB, PadBack, PadL3, PadR3, PadUp, PadDown };
}

GameController::~GameController()
{
	// 활성 목록에서 먼저 떼고 나서 지움 (InputSystem 은 IMC 를 참조만 하고 지우지 않음)
	GetInputComponent().ClearMappingContexts();

	delete IMC_Title;
	delete IMC_Transition;
	delete IMC_Gameplay;
	delete IMC_Aiming;
	delete IMC_Result;
	delete IMC_Menu;
	delete IMC_FreeCam;
	delete IMC_Debug;
}

void GameController::Initialize()
{
	RegisterInputContexts();
	BindInputActions();

	// 디버그 키보드는 항상 켜 둠 (Menu 보다 위. Overlay 라서 매핑하지 않은 키는 아래로 넘어감)
	GetInputComponent().AddMappingContext(IMC_Debug, PRIORITY_DEBUG, EInputContextPolicy::Overlay);

	// 기본 IMC 는 첫 Tick 에서 게임 상태에 맞게 켬

	__super::Initialize();
}

void GameController::RegisterInputContexts()
{
	IMC_Title = new FPInputMappingContext();
	IMC_Transition = new FPInputMappingContext();
	IMC_Gameplay = new FPInputMappingContext();
	IMC_Aiming = new FPInputMappingContext();
	IMC_Result = new FPInputMappingContext();
	IMC_Menu = new FPInputMappingContext();
	IMC_FreeCam = new FPInputMappingContext();
	IMC_Debug = new FPInputMappingContext();

	// 타이틀 : A 와 그 밖의 허용 버튼 = 게임 시작, RT = 현재 선박 전체 발사, D-Pad 좌우 = 선박 선택, Start / ESC = 메뉴
	MapKeys(IMC_Title, "IA_StartGame", TitleStartButtons, ModeChange);
	MapKeys(IMC_Title, "IA_FireAll", { PadRT }, Normal);
	MapKeys(IMC_Title, "IA_PrevShipModel", { PadLeft }, Normal);
	MapKeys(IMC_Title, "IA_NextShipModel", { PadRight }, Normal);
	MapKeys(IMC_Title, "IA_CameraMove", { PadRStick }, Normal);
	MapKeys(IMC_Title, "IA_OpenMenu", { PadStart, VK_ESCAPE }, ModeChange);

	// 연출 중 : 일반 게임 입력은 막고 메뉴만
	MapKeys(IMC_Transition, "IA_OpenMenu", { PadStart, VK_ESCAPE }, ModeChange);

	// 일반 게임 진행 (선박은 항상 앞으로 가고 L-Stick X 로 선회만 함. Y 는 사용하지 않음)
	MapKeys(IMC_Gameplay, "IA_ShipTurn", { PadLStick }, Normal);
	MapKeys(IMC_Gameplay, "IA_CameraMove", { PadRStick }, Normal);
	MapKeys(IMC_Gameplay, "IA_SailSpeed", { PadUp, PadDown }, Normal);
	MapKeys(IMC_Gameplay, "IA_Boost", { PadA }, Normal);
	MapKeys(IMC_Gameplay, "IA_Aim", { PadLT }, ModifierChange);
	MapKeys(IMC_Gameplay, "IA_SequenceFire", { PadRT }, Normal);
	MapKeys(IMC_Gameplay, "IA_OpenMenu", { PadStart, VK_ESCAPE }, ModeChange);

	// 조준 중 (Gameplay 위에 얹음) : R-Stick 위아래 = 발사 각도 (목표 거리), RT = 목표로 발사. LT 는 Gameplay 의 IA_Aim 으로 계속 처리됨 (Up 이 아래로 전달돼 조준이 끝남)
	MapKeys(IMC_Aiming, "IA_MoveAimTarget", { PadRStick }, Normal);
	MapKeys(IMC_Aiming, "IA_TargetFire", { PadRT }, Normal);

	// 결과 : 연출이 끝난 뒤 새로 누른 버튼 (LT · RT 포함) 으로 다시 시작
	MapKeys(IMC_Result, "IA_StartNextGame", TitleStartButtons, ModeChange);
	MapKeys(IMC_Result, "IA_StartNextGame", { PadLeft, PadRight, PadLT, PadRT }, ModeChange);
	MapKeys(IMC_Result, "IA_OpenMenu", { PadStart, VK_ESCAPE }, ModeChange);

	// 메뉴 : Start / ESC = 닫기, A / R = 다시 시작, B = 종료 (Exclusive 라서 그 밖의 입력은 모두 막힘)
	MapKeys(IMC_Menu, "IA_CloseMenu", { PadStart, VK_ESCAPE }, ModeChange);
	MapKeys(IMC_Menu, "IA_RestartGame", { PadA, 'R' }, ModeChange);
	MapKeys(IMC_Menu, "IA_ExitGame", { PadB }, ModeChange);

	// 자유 카메라 : 게임은 멈춘 상태
	MapKeys(IMC_FreeCam, "IA_FreeCamMove", { PadLStick }, Normal);
	MapKeys(IMC_FreeCam, "IA_FreeCamRotate", { PadRStick }, Normal);
	MapKeys(IMC_FreeCam, "IA_OpenMenu", { PadStart, VK_ESCAPE }, ModeChange);

	// 디버그 키보드
	MapKeys(IMC_Debug, "IA_EnterFreeCam", { VK_F1 }, ModeChange);
	MapKeys(IMC_Debug, "IA_HealPlayer", { VK_F2 }, Normal);
	MapKeys(IMC_Debug, "IA_ToggleTimer", { VK_F3 }, Normal);	//F3 : 타이머 멈춤 / 진행
	MapKeys(IMC_Debug, "IA_ForcePrevShipModel", { VK_F11 }, Normal);
	MapKeys(IMC_Debug, "IA_ForceNextShipModel", { VK_F12 }, Normal);
	MapKeys(IMC_Debug, "IA_SpeedUp", { VK_PRIOR }, Normal);		//PageUp : 이동속도 증가
	MapKeys(IMC_Debug, "IA_SpeedDown", { VK_NEXT }, Normal);	//PageDown : 이동속도 감소
#if defined(_DEBUG)
	for (USHORT Key = VK_NUMPAD1; Key <= VK_NUMPAD9; ++Key)
		IMC_Debug->AddMappingKey("IA_TeleportToBattleZone", Key, Normal);
#endif
}

void GameController::BindInputActions()
{
	FPInputComponent& Input = GetInputComponent();

	// 연속 값은 Pressed 로 받음 (스틱이 중립으로 돌아오면 값 0 인 Pressed 가 한 번 더 들어옴)
	Input.BindMethod("IA_ShipTurn", this, EKeyState::Pressed, &GameController::OnShipTurn);
	Input.BindMethod("IA_CameraMove", this, EKeyState::Pressed, &GameController::OnCameraMove);
	Input.BindMethod("IA_MoveAimTarget", this, EKeyState::Pressed, &GameController::OnMoveAimTarget);
	Input.BindMethod("IA_FreeCamMove", this, EKeyState::Pressed, &GameController::OnFreeCamMove);
	Input.BindMethod("IA_FreeCamRotate", this, EKeyState::Pressed, &GameController::OnFreeCamRotate);

	// 누른 순간 / 뗀 순간
	Input.BindMethod("IA_SailSpeed", this, EKeyState::Down, &GameController::OnSailSpeed);
	Input.BindMethod("IA_Boost", this, EKeyState::Down, &GameController::OnBoostDown);
	Input.BindMethod("IA_Boost", this, EKeyState::Up, &GameController::OnBoostUp);
	Input.BindMethod("IA_Aim", this, EKeyState::Down, &GameController::OnAimDown);
	Input.BindMethod("IA_Aim", this, EKeyState::Up, &GameController::OnAimUp);

	// 발사는 Down 에만 (눌러 두어도 반복 발사하지 않음)
	Input.BindMethod("IA_SequenceFire", this, EKeyState::Down, &GameController::OnSequenceFire);
	Input.BindMethod("IA_TargetFire", this, EKeyState::Down, &GameController::OnTargetFire);
	Input.BindMethod("IA_FireAll", this, EKeyState::Down, &GameController::OnFireAll);
	Input.BindMethod("IA_PrevShipModel", this, EKeyState::Down, &GameController::OnPrevShipModel);
	Input.BindMethod("IA_NextShipModel", this, EKeyState::Down, &GameController::OnNextShipModel);

	Input.BindMethod("IA_StartGame", this, EKeyState::Down, &GameController::OnStartGame);
	Input.BindMethod("IA_StartNextGame", this, EKeyState::Down, &GameController::OnStartNextGame);
	Input.BindMethod("IA_OpenMenu", this, EKeyState::Down, &GameController::OnOpenMenu);
	Input.BindMethod("IA_CloseMenu", this, EKeyState::Down, &GameController::OnCloseMenu);
	Input.BindMethod("IA_RestartGame", this, EKeyState::Down, &GameController::OnRestartGame);
	Input.BindMethod("IA_ExitGame", this, EKeyState::Down, &GameController::OnExitGame);

	Input.BindMethod("IA_EnterFreeCam", this, EKeyState::Down, &GameController::OnEnterFreeCam);
	Input.BindMethod("IA_HealPlayer", this, EKeyState::Down, &GameController::OnHealPlayer);
	Input.BindMethod("IA_ToggleTimer", this, EKeyState::Down, &GameController::OnToggleTimer);
	Input.BindMethod("IA_ForcePrevShipModel", this, EKeyState::Down, &GameController::OnForcePrevShipModel);
	Input.BindMethod("IA_ForceNextShipModel", this, EKeyState::Down, &GameController::OnForceNextShipModel);
	Input.BindMethod("IA_SpeedUp", this, EKeyState::Down, &GameController::OnSpeedUp);
	Input.BindMethod("IA_SpeedDown", this, EKeyState::Down, &GameController::OnSpeedDown);
#if defined(_DEBUG)
	Input.BindMethod("IA_TeleportToBattleZone", this, EKeyState::Down, &GameController::OnTeleportToBattleZone);
#endif
}

KMGameMode* GameController::GetMode()
{
	FPWorld* World = GetWorld();
	return World != nullptr ? dynamic_cast<KMGameMode*>(World->GetAuthGameMode()) : nullptr;
}

Ship* GameController::GetPlayerShip()
{
	KMGameMode* Mode = GetMode();
	return Mode != nullptr ? Mode->GetPlayer() : nullptr;
}

// 디버그 입력 : Menu 를 열어 둔 동안과 자유 카메라 중에는 쓰지 않음 (Menu 의 입력 차단을 우회하지 않도록)
bool GameController::CanUseDebugAction()
{
	KMGameMode* Mode = GetMode();
	return bDebugInputEnabled && Mode != nullptr && !Mode->IsMenuOpen() && Mode->GetBaseInputMode() != EGameInputMode::FreeCam;
}

void GameController::Tick()
{
	const auto Now = std::chrono::steady_clock::now();
	const float RealDelta = (std::min)(std::chrono::duration<float>(Now - LastFrame).count(), 0.1f);	//게임 시간이 멈춰도 흐르는 실제 시간 (자유 카메라용)
	LastFrame = Now;

	// 타이머로 상태가 바뀐 경우(연출이 끝나 게임이 시작되는 등)도 여기서 따라감. 입력 콜백이 바꾼 경우는 콜백에서 이미 적용됨
	RefreshInputMode();
	ApplyContinuousInput(RealDelta);

	__super::Tick();
}

void GameController::ApplyContinuousInput(float RealDelta)
{
	KMGameMode* Mode = GetMode();
	if (Mode == nullptr) return;

	switch (Mode->GetBaseInputMode())
	{
	case EGameInputMode::FreeCam:
		if (FreeCamPawn* FreeCam = Mode->GetFreeCam()) FreeCam->MoveCamera(FreeCamMove, FreeCamLook, RealDelta);
		break;

	case EGameInputMode::Title:
	case EGameInputMode::Gameplay:
		if (Ship* Player = Mode->GetPlayer(); Player != nullptr && !Player->Aim.IsAiming() && (CameraInput.x != 0.0f || CameraInput.y != 0.0f))
		{
			const float Step = 50.0f * GetWorld()->GetGameTimer()->DeltaTime();
			Player->TurnCamera(CameraInput.x * Step, CameraInput.y * Step);
		}
		break;

	default:
		break;
	}
}

void GameController::RefreshInputMode()
{
	KMGameMode* Mode = GetMode();
	if (Mode == nullptr) return;

	const EGameInputMode Current = Mode->GetInputMode();
	if (static_cast<int>(Current) != AppliedMode) ApplyInputMode(Current);
}

void GameController::ApplyInputMode(EGameInputMode Mode)
{
	KMGameMode* GameMode = GetMode();
	if (GameMode == nullptr) return;

	FPInputComponent& Input = GetInputComponent();

	// Menu 는 기본 IMC 를 바꾸지 않고 위에 얹음 : 닫으면 이전 상태의 IMC 가 그대로 남아 있음
	const EGameInputMode Base = (Mode == EGameInputMode::Menu) ? GameMode->GetBaseInputMode() : Mode;

	FPInputMappingContext* NewBase = IMC_Title;
	EInputContextPolicy Policy = EInputContextPolicy::Exclusive;
	switch (Base)
	{
	case EGameInputMode::Transition: NewBase = IMC_Transition; break;
	case EGameInputMode::Gameplay: NewBase = IMC_Gameplay; Policy = EInputContextPolicy::Overlay; break;
	case EGameInputMode::Result: NewBase = IMC_Result; break;
	case EGameInputMode::FreeCam: NewBase = IMC_FreeCam; break;
	default: break;		//Title
	}

	if (NewBase != ActiveBaseContext)
	{
		if (Base != EGameInputMode::Gameplay) ExitAiming();		//조준은 일반 게임 진행에서만

		// 새 IMC 를 먼저 켜고 나서 이전 IMC 를 뗌 : 두 IMC 에 같은 IA 로 매핑된 입력(메뉴 열기 등)은 끊기지 않고 이어짐
		Input.AddMappingContext(NewBase, PRIORITY_BASE, Policy);
		if (ActiveBaseContext != nullptr) Input.RemoveMappingContext(ActiveBaseContext);
		ActiveBaseContext = NewBase;
	}

	const bool bWantMenu = (Mode == EGameInputMode::Menu);
	if (bWantMenu != bMenuContextActive)
	{
		if (bWantMenu) ExitAiming();
		if (bWantMenu) Input.AddMappingContext(IMC_Menu, PRIORITY_MENU, EInputContextPolicy::Exclusive);
		else Input.RemoveMappingContext(IMC_Menu);
		bMenuContextActive = bWantMenu;
	}

	AppliedMode = static_cast<int>(Mode);
}

void GameController::EnterAiming()
{
	if (bAimingContextActive) return;

	KMGameMode* Mode = GetMode();
	Ship* Player = GetPlayerShip();
	if (Mode == nullptr || Player == nullptr || Mode->GetBaseInputMode() != EGameInputMode::Gameplay) return;

	Player->Aim.SetAiming(true);		//카메라가 보는 쪽에 가장 가까운 목표를 고름
	GetInputComponent().AddMappingContext(IMC_Aiming, PRIORITY_AIMING, EInputContextPolicy::Overlay);
	bAimingContextActive = true;
}

void GameController::ExitAiming()
{
	if (Ship* Player = GetPlayerShip())
	{
		Player->Aim.SetAiming(false);					//목표 위치는 다음 조준에 쓰도록 그대로 둠
		Player->Aim.SetAimInput({ 0.0f, 0.0f });
	}

	if (!bAimingContextActive) return;

	GetInputComponent().RemoveMappingContext(IMC_Aiming);
	bAimingContextActive = false;
}

// ---------------------------------------------------------------------------
// IA 콜백
// ---------------------------------------------------------------------------

void GameController::OnShipTurn(FInputValue Value)
{
	if (Ship* Player = GetPlayerShip()) Player->SetTurnInput(Value.X);		//L-Stick Y 는 사용하지 않음
}

void GameController::OnCameraMove(FInputValue Value)
{
	CameraInput = { Value.X, Value.Y };
}

void GameController::OnSailSpeed(FInputValue)
{
	auto* Mode = GetMode();
	if (!Mode || !Mode->CanMove()) return;
	auto* Input = static_cast<FPInputSystem*>(FPGameInstance::Get().GetInputSystem());
	if (!Input) return;
	const bool Up = Input->IsKeyDownThisFrame(PadUp);
	const bool Down = Input->IsKeyDownThisFrame(PadDown);
	if (Up == Down) return;

	if (Ship* Player = GetPlayerShip())
	{
		if (Up) Player->IncreaseSailSpeedLevel();
		else Player->DecreaseSailSpeedLevel();
	}
}

void GameController::OnBoostDown(FInputValue)
{
	if (auto* Mode = GetMode(); Mode && Mode->CanMove())
		if (Ship* Player = GetPlayerShip()) Player->StartRam();
}

void GameController::OnBoostUp(FInputValue)
{
	if (Ship* Player = GetPlayerShip()) Player->StopRam();
}

void GameController::OnAimDown(FInputValue)
{
	EnterAiming();
}

void GameController::OnAimUp(FInputValue)
{
	ExitAiming();
}

void GameController::OnMoveAimTarget(FInputValue Value)
{
	if (Ship* Player = GetPlayerShip()) Player->Aim.SetAimInput({ Value.X, Value.Y });
}

// 실제로 쏠 수 있는지(어느 포가 준비됐는지 등)는 Ship 과 무기 시스템이 판단함. 여기서는 입력이 가리키는 발사 방식만 요청
void GameController::OnSequenceFire(FInputValue)
{
	KMGameMode* Mode = GetMode();
	Ship* Player = GetPlayerShip();
	if (Mode != nullptr && Player != nullptr && Mode->CanFire()) Player->RequestFire();
}

void GameController::OnTargetFire(FInputValue)
{
	KMGameMode* Mode = GetMode();
	Ship* Player = GetPlayerShip();
	if (Mode != nullptr && Player != nullptr && Mode->CanFire()) Player->RequestTargetFire();
}

// 타이틀 : 현재 플레이어 선박의 포만 전부 발사 (전투 통계에는 들어가지 않음 : KMGameMode::OnShot 이 Gameplay 일 때만 셈)
void GameController::OnFireAll(FInputValue)
{
	if (Ship* Player = GetPlayerShip()) Player->FireAllCannons();
}

void GameController::OnPrevShipModel(FInputValue)
{
	if (Ship* Player = GetPlayerShip()) Player->NextShipType(-1);
}

void GameController::OnNextShipModel(FInputValue)
{
	if (Ship* Player = GetPlayerShip()) Player->NextShipType(1);
}

void GameController::OnStartGame(FInputValue)
{
	if (KMGameMode* Mode = GetMode())
	{
		Mode->StartGame();
		RefreshInputMode();
	}
}

void GameController::OnStartNextGame(FInputValue)
{
	KMGameMode* Mode = GetMode();
	if (Mode == nullptr || !Mode->IsResultReady()) return;		//결과 연출이 끝난 뒤의 입력만

	Mode->Restart();
	RefreshInputMode();
}

void GameController::OnOpenMenu(FInputValue)
{
	if (KMGameMode* Mode = GetMode())
	{
		Mode->OpenMenu();
		RefreshInputMode();		//같은 프레임의 나머지 입력(RT 등)이 Menu IMC 에서 막히도록 바로 적용
	}
}

void GameController::OnCloseMenu(FInputValue)
{
	if (KMGameMode* Mode = GetMode())
	{
		Mode->CloseMenu();
		RefreshInputMode();
	}
}

void GameController::OnRestartGame(FInputValue)
{
	if (KMGameMode* Mode = GetMode())
	{
		Mode->Restart();
		RefreshInputMode();
	}
}

void GameController::OnExitGame(FInputValue)
{
	if (KMGameMode* Mode = GetMode()) Mode->RequestExitGame();
}

void GameController::OnFreeCamMove(FInputValue Value)
{
	FreeCamMove = { Value.X, Value.Y };
}

void GameController::OnFreeCamRotate(FInputValue Value)
{
	FreeCamLook = { Value.X, Value.Y };
}

void GameController::OnEnterFreeCam(FInputValue)
{
	KMGameMode* Mode = GetMode();
	if (!bDebugInputEnabled || Mode == nullptr || Mode->IsMenuOpen()) return;

	Mode->EnterFreeCam();		//이미 자유 카메라 중이면 아무 일도 하지 않음 (게임을 재개하지 않음)
	RefreshInputMode();
}

void GameController::OnHealPlayer(FInputValue)
{
	if (!CanUseDebugAction()) return;

	if (Ship* Player = GetPlayerShip()) Player->Health.Reset();		//플레이어 체력만 (적 체력 · 시간 · 점수는 그대로)
}

void GameController::OnForcePrevShipModel(FInputValue)
{
	if (!CanUseDebugAction()) return;
	ExitAiming();
	if (Ship* Player = GetPlayerShip()) Player->NextShipType(-1);	//재시작이나 Pawn 교체 없이 모델만 (HP · 위치 · 시간 · 점수 유지)
}

void GameController::OnForceNextShipModel(FInputValue)
{
	if (!CanUseDebugAction()) return;
	ExitAiming();
	if (Ship* Player = GetPlayerShip()) Player->NextShipType(1);
}

void GameController::OnToggleTimer(FInputValue)
{
	if (!CanUseDebugAction()) return;

	if (KMGameMode* Mode = GetMode()) Mode->ToggleTimerFreeze();
}

void GameController::OnSpeedUp(FInputValue)
{
	if (!CanUseDebugAction()) return;

	if (Ship* Player = GetPlayerShip()) Player->AdjustDebugSpeed(1);		//PageUp : 이동속도 배율 증가
}

void GameController::OnSpeedDown(FInputValue)
{
	if (!CanUseDebugAction()) return;

	if (Ship* Player = GetPlayerShip()) Player->AdjustDebugSpeed(-1);		//PageDown : 이동속도 배율 감소
}

#if defined(_DEBUG)
void GameController::OnTeleportToBattleZone(FInputValue)
{
	auto* Mode = GetMode();
	if (!bDebugInputEnabled || !Mode || !Mode->CanMove()) return;
	Ship* Player = Mode->GetPlayer();
	if (!Player || Player->Health.IsDead()) return;

	const auto* Input = FPInputSystem::TryGet();
	if (!Input) return;
	int Zone = -1;
	for (USHORT Key = VK_NUMPAD1; Key <= VK_NUMPAD9; ++Key)
	{
		if (!Input->IsKeyDownThisFrame(Key)) continue;
		if (Zone >= 0) return;	//같은 프레임에 구역을 여럿 선택하면 이동하지 않음
		Zone = Key - VK_NUMPAD1;
	}
	if (Zone < 0) return;

	//각 구역은 1000 x 1000m. 구역 중심에서 Z가 350m 작은 곳에 배치 (적 탐지 반경 450m 안쪽)
	constexpr float ZoneSize = 1000.0f;
	constexpr float SouthOffset = 350.0f;
	Player->DebugTeleportTo({ (Zone % 3 - 1) * ZoneSize, (1 - Zone / 3) * ZoneSize - SouthOffset });
}
#endif
