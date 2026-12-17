#include "KMHud.h"
#include "KMGameMode.h"
#include "../Ship.h"
#include "ForestPearlEngine/FPTextComponent.h"
#include "ForestPearlEngine/FPWorld.h"
#include "ForestPearlEngine/ForestPearlEngine.h"
#include "ForestPearlEngine/Utility/FPGameplayStatics.h"
#include "ForestPearlEngine/FPGameTimer.h"
#include <tchar.h>

namespace
{
	FPTextComponent* MakeText(bool* Active, int x, int y, FPVector4 Color)
	{
		FPTextComponent* T = new FPTextComponent();
		T->SetTextData(Active, x, y, Color, _T(""));
		return T;
	}
}

void KMHud::Initialize()
{
	CameraInfoText = MakeText(&bShow, 1, 15, { 1.0f, 1.0f, 0.4f, 1.0f });
	PhaseText = MakeText(&bShow, 1, 29, { 0.6f, 1.0f, 0.6f, 1.0f });
	ResultMessage = MakeText(&bResultShow, 0, 0, { 1.0f, 1.0f, 0.6f, 1.0f });
}

void KMHud::Tick(FPWorld* World)
{
	ShowCameraInfo(World);
	ShowGameState(World);
}

void KMHud::ShowGameState(FPWorld* World)
{
	KMGameMode* Mode = dynamic_cast<KMGameMode*>(World->GetAuthGameMode());
	Ship* PlayerShip = static_cast<Ship*>(FPGameplayStatics::GetActorOfClass(World, "Ship"));
	if (Mode == nullptr || PlayerShip == nullptr)
	{
		return;
	}

	static const TCHAR* PHASE_NAME[] = { _T("대기"), _T("로비 (Enter 시작)"), _T("출항"), _T("항해"), _T("적 출현"), _T("전투"), _T("결과 (Enter 로비로)"), _T("귀환") };
	static_assert(sizeof(PHASE_NAME) / sizeof(PHASE_NAME[0]) == (int)EPhase::COUNT, "PHASE_NAME 줄 수 = EPhase 개수");

	const KMGameState& S = Mode->GetState();
	TCHAR text[128];
	if (Mode->IsPaused())          _stprintf_s(text, _T("[Esc 설정]"));
	else if (S.Phase == EPhase::Battle) _stprintf_s(text, _T("[P+%d %s] 남은 시간 %.0f   발사 %d"), (int)S.Phase, PHASE_NAME[(int)S.Phase], S.BattleTimeLeft, PlayerShip->PlayerState.Shots);
	else                           _stprintf_s(text, _T("[P+%d %s]"), (int)S.Phase, PHASE_NAME[(int)S.Phase]);
	PhaseText->SetTextData(&bShow, 1, 29, { 0.6f, 1.0f, 0.6f, 1.0f }, text);

	//전투 점수 = BattleTimeHud (시간 밑 숫자) · ScorePopupHud (배 위 +100 / -50)

	//결과 화면 이미지 · 숫자 · 랭킹은 ResultHud. 여기는 저장 안내 한 줄만 (저장됨 · 실패 · 번호 저장됨)
	bResultShow = (S.Phase == EPhase::Result) && !bHidden;
	if (bResultShow) ResultMessage->SetTextData(&bResultShow, 1, 43, { 1.0f, 1.0f, 0.6f, 1.0f }, Mode->GetRecord().GetNotice());
}

void KMHud::ShowCameraInfo(FPWorld* World)
{
	Ship* PlayerShip = static_cast<Ship*>(FPGameplayStatics::GetActorOfClass(World, "Ship"));
	if (PlayerShip == nullptr)
	{
		return;
	}

	// Arm · Pivot · Rotation = Camera.json 프리셋에 그대로 옮겨 적는 값. Turn = 화살표 · 마우스로 그 위에 더 돌린 양 (요, 피치)
	FCameraPreset Cam = PlayerShip->GetCamera();
	float TurnYaw, TurnPitch;
	PlayerShip->GetCameraTurn(TurnYaw, TurnPitch);
	FPVector3 ArmRot = PlayerShip->GetArmWorldRotation();	// 실제로 보는 방향 (월드)
	TCHAR text[256];
	_stprintf_s(text, _T("[%s] Arm=%.1f (min %.1f / max %.1f)   Pivot=(%.1f, %.1f, %.1f)   Rotation=(%.1f, %.1f, %.1f)   Turn=(%.1f, %.1f)   SpringArm=(%.1f, %.1f, %.1f)"),
		(PlayerShip->CameraMode == ECameraMode::FirstPerson) ? _T("1인칭") : _T("3인칭"),
		Cam.ArmLength, PlayerShip->ArmLengthMin, PlayerShip->ArmLengthMax,
		Cam.Pivot.x, Cam.Pivot.y, Cam.Pivot.z,
		Cam.Rotation.x, Cam.Rotation.y, Cam.Rotation.z,
		TurnYaw, TurnPitch,
		ArmRot.x, ArmRot.y, ArmRot.z);
	CameraInfoText->SetTextData(&bShow, 1, 15, { 1.0f, 1.0f, 0.4f, 1.0f }, text);
}

