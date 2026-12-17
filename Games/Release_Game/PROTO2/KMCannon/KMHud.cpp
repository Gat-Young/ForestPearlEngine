#include "KMHud.h"
#include "KMGameMode.h"
#include "../Ship.h"
#include "ForestPearlEngine/FPTextComponent.h"
#include "ForestPearlEngine/FPWorld.h"
#include "ForestPearlEngine/ForestPearlEngine.h"
#include "ForestPearlEngine/FPAssetManager.h"
#include "ForestPearlEngine/FPGameInstance.h"
#include "ForestPearlEngine/Utility/FPGameplayStatics.h"
#include "../GameFont.h"
#include <tchar.h>

namespace
{
	FPTextComponent* MakeText(bool* Active, int x, int y, FPVector4 Color, float FontScale = GameFont::SCALE_HUD)
	{
		FPTextComponent* T = new FPTextComponent();
		T->SetFont(GameFont::NAME);
		T->SetFontScale(FontScale);
		T->SetTextData(Active, x, y, Color, _T(""));
		return T;
	}
}

void KMHud::Initialize()
{
	CameraInfoText = MakeText(&bShow, 1, 15, { 1.0f, 1.0f, 0.4f, 1.0f });
	PhaseText = MakeText(&bShow, 1, 29, { 0.6f, 1.0f, 0.6f, 1.0f });
	StartPrompt = MakeText(&bPromptShow, 0, 0, { 1.0f, 1.0f, 1.0f, 1.0f }, GameFont::SCALE_PROMPT);
	ResultTitle = MakeText(&bResultShow, 0, 0, { 1.0f, 0.9f, 0.3f, 1.0f }, GameFont::SCALE_RESULT);
	ResultScore = MakeText(&bResultShow, 0, 0, { 1.0f, 1.0f, 1.0f, 1.0f }, GameFont::SCALE_RESULT);
	ResultDetail = MakeText(&bResultShow, 0, 0, { 0.8f, 0.8f, 0.8f, 1.0f }, GameFont::SCALE_RESULT);
	ResultSave = MakeText(&bResultShow, 0, 0, { 0.6f, 1.0f, 1.0f, 1.0f }, GameFont::SCALE_RESULT);
	ResultMessage = MakeText(&bResultShow, 0, 0, { 1.0f, 1.0f, 0.6f, 1.0f }, GameFont::SCALE_RESULT);
	RankingTitle = MakeText(&bRankingShow, 0, 0, { 1.0f, 0.9f, 0.3f, 1.0f }, GameFont::SCALE_RESULT);
	for (FPTextComponent*& T : RankingLines) T = MakeText(&bRankingShow, 0, 0, { 1.0f, 1.0f, 1.0f, 1.0f }, GameFont::SCALE_RESULT);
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

	static const TCHAR* PHASE_NAME[] = { _T("로비 (Enter 시작)"), _T("출항"), _T("항해"), _T("적 출현"), _T("전투"), _T("결과 (Enter 로비로)"), _T("귀환") };
	static const TCHAR* RESULT_NAME[] = { _T(""), _T("승리"), _T("패배"), _T("무승부") };
	static_assert(sizeof(PHASE_NAME) / sizeof(PHASE_NAME[0]) == (int)EPhase::COUNT, "PHASE_NAME 줄 수 = EPhase 개수");

	const KMGameState& S = Mode->GetState();
	TCHAR text[128];
	if (Mode->IsPaused())          _stprintf_s(text, _T("[Esc 설정]"));
	else if (S.Phase == EPhase::Battle) _stprintf_s(text, _T("[P+%d %s] 남은 시간 %.0f   발사 %d"), (int)S.Phase + 1, PHASE_NAME[(int)S.Phase], S.BattleTimeLeft, PlayerShip->PlayerState.Shots);
	else                           _stprintf_s(text, _T("[P+%d %s]"), (int)S.Phase + 1, PHASE_NAME[(int)S.Phase]);
	PhaseText->SetTextData(&bShow, 1, 29, { 0.6f, 1.0f, 0.6f, 1.0f }, text);

	ShowStartPrompt(Mode);

	bResultShow = (S.Phase == EPhase::Result) && !bHidden;
	bRankingShow = false;
	if (!bResultShow)
	{
		return;
	}

	const KMPlayerState& P = PlayerShip->PlayerState;
	float Acc = (P.Shots > 0) ? 100.0f * P.Hits / P.Shots : 0.0f;
	int x = ForestPearlEngine::GetGameEngine().GetWidth() / 2 - 150;	// 화면 가운데쯤 : 보면서 조절
	int y = ForestPearlEngine::GetGameEngine().GetHeight() / 3;
	ResultTitle->SetTextData(&bResultShow, x, y, { 1.0f, 0.9f, 0.3f, 1.0f }, RESULT_NAME[(int)S.Result]);
	_stprintf_s(text, _T("점수 %d"), P.Score);
	ResultScore->SetTextData(&bResultShow, x, y + 20, { 1.0f, 1.0f, 1.0f, 1.0f }, text);
	_stprintf_s(text, _T("발사 %d   명중 %d   크리티컬 %d   명중률 %.0f%%   맞은 수 %d"), P.Shots, P.Hits, P.CriticalHits, Acc, P.Damaged);
	ResultDetail->SetTextData(&bResultShow, x, y + 40, { 0.8f, 0.8f, 0.8f, 1.0f }, text);

	const ResultRecord& R = Mode->GetRecord();
	if (R.IsOpen()) _stprintf_s(text, _T("기록 저장 - 번호 : [%s_]   (숫자 입력 · Enter 저장 · Esc 취소)"), R.GetNumber().c_str());
	else if (R.IsSaved()) _stprintf_s(text, _T("기록 저장 완료"));
	else            _stprintf_s(text, _T("R : 기록 저장   L : 랭킹"));
	ResultSave->SetTextData(&bResultShow, x, y + 70, { 0.6f, 1.0f, 1.0f, 1.0f }, text);
	ResultMessage->SetTextData(&bResultShow, x, y + 90, { 1.0f, 1.0f, 0.6f, 1.0f }, R.GetNotice());

	//랭킹 (L) : 결과 아래에 1위부터. ponytail: 글자 줄, 이미지 UI 로 바꿀 때 R.GetRanking() 만 그리면 됨
	bRankingShow = R.IsRankingOpen() && !bHidden;
	if (!bRankingShow) return;
	RankingTitle->SetTextData(&bRankingShow, x, y + 120, { 1.0f, 0.9f, 0.3f, 1.0f }, _T("[랭킹]  (L · Esc 닫기)"));
	const std::vector<std::wstring>& Lines = R.GetRanking();
	for (int i = 0; i < ResultRecord::RANK_MAX; i++)
		RankingLines[i]->SetTextData(&bRankingShow, x, y + 140 + i * 18, { 1.0f, 1.0f, 1.0f, 1.0f }, (i < (int)Lines.size()) ? Lines[i] : std::wstring());
}

//타이틀(로비) 하단 안내 문구 : 화면 가로 가운데, 세로 아래쪽에 JeonjuBold 로 출력
//시작(P+2 LobbyToSail) 동안에는 타이틀 이미지 · Letterbox 와 똑같이(1 → 0 직선, 같은 시간) 서서히 사라짐
void KMHud::ShowStartPrompt(const KMGameMode* Mode)
{
	static const TCHAR* PROMPT = _T("- 아무 버튼이나 눌러서 시작 -");
	const KMGameState& S = Mode->GetState();

	float Alpha = 0.0f;
	if (S.Phase == EPhase::Lobby)
	{
		Alpha = 1.0f;
	}
	else if (S.Phase == EPhase::LobbyToSail)
	{
		const float Duration = Mode->GetPhaseDuration();
		Alpha = (Duration > 0.0f) ? (std::max)(1.0f - S.PhaseTime / Duration, 0.0f) : 0.0f;
	}

	bPromptShow = Alpha > 0.0f && !bHidden;
	if (!bPromptShow) return;

	//크기 : 1080p 높이 기준 SCALE_PROMPT 를 지금 해상도 높이 비율만큼 키우거나 줄임 (PhaseImageHud 의 이미지 크기와 같은 방식)
	const float W = (float)ForestPearlEngine::GetGameEngine().GetWidth();
	const float H = (float)ForestPearlEngine::GetGameEngine().GetHeight();
	const float Scale = GameFont::SCALE_PROMPT * (H / 1080.0f);

	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
	const FPVector2 Size = AssetManager->MeasureText(GameFont::NAME, PROMPT, Scale);

	const int x = (int)((W - Size.x) * 0.5f);
	const int y = (int)(H * 0.90f - Size.y * 0.5f);		//세로 위치 : 화면 높이의 90% 근처 (보면서 조절)

	StartPrompt->SetFontScale(Scale);
	StartPrompt->SetTextData(&bPromptShow, x, y, { 1.0f, 1.0f, 1.0f, Alpha }, PROMPT);
}

void KMHud::ShowCameraInfo(FPWorld* World)
{
	Ship* PlayerShip = static_cast<Ship*>(FPGameplayStatics::GetActorOfClass(World, "Ship"));
	if (PlayerShip == nullptr)
	{
		return;
	}

	// Arm · Pivot · Rotation = ShipModel_<Id>.cpp 의 Camera 프리셋에 그대로 옮겨 적는 값. Turn = 화살표 · 마우스로 그 위에 더 돌린 양 (요, 피치)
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