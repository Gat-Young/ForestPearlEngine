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
	const float DELTA_SHOW_TIME = 1.5f;		//점수 바뀐 만큼 (+100 / -50) 보이는 시간 (초)
	const FPVector4 DELTA_PLUS = { 0.3f, 1.0f, 0.3f, 1.0f };	//타격 : 초록
	const FPVector4 DELTA_MINUS = { 1.0f, 0.2f, 0.2f, 1.0f };	//맞음 : 빨강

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
	ResultTitle = MakeText(&bResultShow, 0, 0, { 1.0f, 0.9f, 0.3f, 1.0f });
	ResultScore = MakeText(&bResultShow, 0, 0, { 1.0f, 1.0f, 1.0f, 1.0f });
	ResultDetail = MakeText(&bResultShow, 0, 0, { 0.8f, 0.8f, 0.8f, 1.0f });
	ResultSave = MakeText(&bResultShow, 0, 0, { 0.6f, 1.0f, 1.0f, 1.0f });
	ResultMessage = MakeText(&bResultShow, 0, 0, { 1.0f, 1.0f, 0.6f, 1.0f });
	ResultBest = MakeText(&bBestShow, 0, 0, { 1.0f, 0.9f, 0.3f, 1.0f });
	RankingTitle = MakeText(&bRankingShow, 0, 0, { 1.0f, 0.9f, 0.3f, 1.0f });
	for (FPTextComponent*& T : RankingLines) T = MakeText(&bRankingShow, 0, 0, { 1.0f, 1.0f, 1.0f, 1.0f });
	BattleScore = MakeText(&bBattleShow, 0, 0, { 1.0f, 1.0f, 1.0f, 1.0f });
	BattleDelta = MakeText(&bDeltaShow, 0, 0, DELTA_PLUS);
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

	bBattleShow = (S.Phase == EPhase::Battle) && !bHidden;
	ShowBattleScore(World, PlayerShip->PlayerState.Score);

	bResultShow = (S.Phase == EPhase::Result) && !bHidden;
	bRankingShow = false;
	bBestShow = false;
	if (!bResultShow)
	{
		return;
	}

	const KMPlayerState& P = PlayerShip->PlayerState;
	float Acc = (P.Shots > 0) ? 100.0f * P.Hits / P.Shots : 0.0f;
	int x = ForestPearlEngine::GetGameEngine().GetWidth() / 2 - 150;	// 화면 가운데쯤 : 보면서 조절
	int y = ForestPearlEngine::GetGameEngine().GetHeight() / 3;
	_stprintf_s(text, _T("등급 %s"), GradeText(S.Grade));
	ResultTitle->SetTextData(&bResultShow, x, y, { 1.0f, 0.9f, 0.3f, 1.0f }, text);
	_stprintf_s(text, _T("점수 %d"), P.Score);
	ResultScore->SetTextData(&bResultShow, x, y + 20, { 1.0f, 1.0f, 1.0f, 1.0f }, text);
	_stprintf_s(text, _T("발사 %d   명중 %d   명중률 %.0f%%   피격 %d"), P.Shots, P.Hits, Acc, P.Damaged);
	ResultDetail->SetTextData(&bResultShow, x, y + 40, { 0.8f, 0.8f, 0.8f, 1.0f }, text);

	const ResultRecord& R = Mode->GetRecord();
	if (!R.IsSaved()) _stprintf_s(text, _T("L : 랭킹"));
	else if (R.GetNumber().empty()) _stprintf_s(text, _T("기록 저장 완료   참가 번호 %d 자리 입력 후 Enter   L : 랭킹"), ResultRecord::NUMBER_MAX);
	else _stprintf_s(text, _T("참가 번호 %s%s   L : 랭킹"), R.GetNumber().c_str(), R.IsNumberSaved() ? _T("  (저장됨, Enter = 로비로)") : _T("_  (Enter 저장, Backspace 지움)"));
	ResultSave->SetTextData(&bResultShow, x, y + 70, { 0.6f, 1.0f, 1.0f, 1.0f }, text);
	ResultMessage->SetTextData(&bResultShow, x, y + 90, { 1.0f, 1.0f, 0.6f, 1.0f }, R.GetNotice());

	//1위 기록 : 화면 위쪽 가운데쯤. 파일에 기록이 없으면 안 띄움
	bBestShow = !R.GetBest().empty();
	if (bBestShow) ResultBest->SetTextData(&bBestShow, x, 60, { 1.0f, 0.9f, 0.3f, 1.0f }, R.GetBest());

	//랭킹 (L) : 결과 아래에 1위부터. ponytail: 글자 줄, 이미지 UI 로 바꿀 때 R.GetRanking() 만 그리면 됨
	bRankingShow = R.IsRankingOpen() && !bHidden;
	if (!bRankingShow) return;
	RankingTitle->SetTextData(&bRankingShow, x, y + 120, { 1.0f, 0.9f, 0.3f, 1.0f }, _T("[랭킹]  (L · Esc 닫기)"));
	const std::vector<std::wstring>& Lines = R.GetRanking();
	for (int i = 0; i < ResultRecord::RANK_MAX; i++)
		RankingLines[i]->SetTextData(&bRankingShow, x, y + 140 + i * 18, { 1.0f, 1.0f, 1.0f, 1.0f }, (i < (int)Lines.size()) ? Lines[i] : std::wstring());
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

void KMHud::ShowBattleScore(FPWorld* World, int Score)
{
	if (!bBattleShow)
	{
		bDeltaShow = false;
		LastScore = Score;	//전투 시작 (점수 0) 때 +/- 가 뜨지 않게
		Delta = 0;
		DeltaTime = 0;
		return;
	}

	if (Score != LastScore)
	{
		Delta = (DeltaTime > 0 ? Delta : 0) + (Score - LastScore);
		DeltaTime = DELTA_SHOW_TIME;
		LastScore = Score;
	}
	DeltaTime -= World->GetGameTimer()->DeltaTime();
	bDeltaShow = DeltaTime > 0 && Delta != 0;

	int x = ForestPearlEngine::GetGameEngine().GetWidth() / 2 - 40;	// 화면 위 가운데 : 보면서 조절
	int y = 60;
	TCHAR text[64];
	_stprintf_s(text, _T("점수 %d"), Score);
	BattleScore->SetTextData(&bBattleShow, x, y, { 1.0f, 1.0f, 1.0f, 1.0f }, text);
	_stprintf_s(text, _T("%+d"), Delta);
	BattleDelta->SetTextData(&bDeltaShow, x + 80, y, Delta > 0 ? DELTA_PLUS : DELTA_MINUS, text);
}
