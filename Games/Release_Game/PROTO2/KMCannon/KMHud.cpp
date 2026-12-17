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
#include "ForestPearlEngine/FPGameTimer.h"
#include "ForestPearlEngine/FPGameProjectSetting.h"
#include "ForestPearlEngine/InputValue.h"
#include <iostream>
#include <Windows.h>
#include <tchar.h>

FPTextComponent* KMHud::MakeText(bool* Active, int X, int Y, FPVector4 Color, float FontScale)
{
	auto Text = std::make_unique<FPTextComponent>();
	Text->SetFont(GameFont::NAME);
	Text->SetFontScale(FontScale);
	Text->SetTextData(Active, X, Y, Color, _T(""));
	FPTextComponent* Component = Text.get();
	OwnedText.push_back(std::move(Text));
	return Component;
}

void KMHud::Initialize()
{
	CameraInfoText = MakeText(&bShow, 1, 15, { 1.0f, 1.0f, 0.4f, 1.0f }, GameFont::SCALE_HUD);
	PhaseText = MakeText(&bShow, 1, 29, { 0.6f, 1.0f, 0.6f, 1.0f }, GameFont::SCALE_HUD);
	StartPrompt = MakeText(&bPromptShow, 0, 0, { 1.0f, 1.0f, 1.0f, 1.0f }, GameFont::SCALE_PROMPT);
	ResultTitle = MakeText(&bResultShow, 0, 0, { 1.0f, 0.9f, 0.3f, 1.0f }, GameFont::SCALE_RESULT);
	ResultScore = MakeText(&bResultShow, 0, 0, { 1.0f, 1.0f, 1.0f, 1.0f }, GameFont::SCALE_RESULT);
	ResultDetail = MakeText(&bResultShow, 0, 0, { 0.8f, 0.8f, 0.8f, 1.0f }, GameFont::SCALE_RESULT);
	ResultSave = MakeText(&bResultShow, 0, 0, { 0.6f, 1.0f, 1.0f, 1.0f }, GameFont::SCALE_RESULT);
	ResultMessage = MakeText(&bResultShow, 0, 0, { 1.0f, 1.0f, 0.6f, 1.0f }, GameFont::SCALE_RESULT);
	RankingTitle = MakeText(&bRankingShow, 0, 0, { 1.0f, 0.9f, 0.3f, 1.0f }, GameFont::SCALE_RESULT);
	for (FPTextComponent*& T : RankingLines) T = MakeText(&bRankingShow, 0, 0, { 1.0f, 1.0f, 1.0f, 1.0f }, GameFont::SCALE_RESULT);

	FPSText = MakeText(&bShow, 0, 0, { 1.0f, 1.0f, 1.0f, 1.0f }, GameFont::SCALE_HUD);
	Text1 = MakeText(&bShow, 0, 0, { 1.0f, 1.0f, 1.0f, 1.0f }, GameFont::SCALE_HUD);
	SystemTitle = MakeText(&bShow, 0, 0, { 1.0f, 1.0f, 1.0f, 1.0f }, GameFont::SCALE_HUD);
	GPUDescriptionText = MakeText(&bShow, 0, 0, { 1.0f, 1.0f, 1.0f, 1.0f }, GameFont::SCALE_HUD);
	FeatText = MakeText(&bShow, 0, 0, { 1.0f, 1.0f, 1.0f, 1.0f }, GameFont::SCALE_HUD);
	ResText = MakeText(&bShow, 0, 0, { 1.0f, 1.0f, 1.0f, 1.0f }, GameFont::SCALE_HUD);
	CullText = MakeText(&bShow, 0, 0, { 1.0f, 1.0f, 1.0f, 1.0f }, GameFont::SCALE_HUD);
	DepthText = MakeText(&bShow, 0, 0, { 1.0f, 1.0f, 1.0f, 1.0f }, GameFont::SCALE_HUD);
	FillText = MakeText(&bShow, 0, 0, { 1.0f, 1.0f, 1.0f, 1.0f }, GameFont::SCALE_HUD);
	NormalText = MakeText(&bShow, 0, 0, { 1.0f, 1.0f, 1.0f, 1.0f }, GameFont::SCALE_HUD);
	LightText = MakeText(&bShow, 0, 0, { 1.0f, 1.0f, 1.0f, 1.0f }, GameFont::SCALE_HUD);
	TorchText = MakeText(&bShow, 0, 0, { 1.0f, 1.0f, 1.0f, 1.0f }, GameFont::SCALE_HUD);
	SeasonText = MakeText(&bShow, 0, 0, { 1.0f, 1.0f, 1.0f, 1.0f }, GameFont::SCALE_HUD);

	Aim.Initialize();
	Health.Initialize();
	PhaseImages.Initialize();
}

void KMHud::Tick()
{
	//오른Shift + I : 상태와 관계없이 UI 전체 (글자 · 이미지 · 크로스헤어) 끄기 · 켜기
	bool bPrev = bHideAllHeld;
	bHideAllHeld = (GetAsyncKeyState(VK_RSHIFT) & 0x8000) && (GetAsyncKeyState('I') & 0x8000);
	if (bHideAllHeld && !bPrev)
	{
		bAllHidden = !bAllHidden;
		if (bAllHidden) bShowBeforeHide = bShow;
		bShow = bAllHidden ? false : bShowBeforeHide;
		Aim.SetHidden(bAllHidden);			//크로스헤어 먼저 → 체력 바 → 이미지 UI 가 위 (처음 등록 순서 그대로)
		Health.SetHidden(bAllHidden);
		PhaseImages.SetHidden(bAllHidden);
		std::cout << "[HUD] 전체 " << (bAllHidden ? "끔" : "켬") << std::endl;
	}

	ShowInfo();
	CalFPS(1, 1);
	ShowCameraInfo(GetWorld());
	ShowGameState(GetWorld());
	Aim.SetShow(bShow);	//F1 → 조준 줄
	Aim.Tick(GetWorld());
	Health.Tick(GetWorld());
	PhaseImages.Tick(GetWorld());

	Ship* Player = static_cast<Ship*>(FPGameplayStatics::GetActorOfClass(GetWorld(), "Ship"));
	KMGameMode* Mode = dynamic_cast<KMGameMode*>(GetWorld()->GetAuthGameMode());
	const bool bPlayUI = Mode != nullptr && Mode->IsPlayUI()	//Letterbox 가 다 사라진 직후 (Sail) 부터 UI 켬
		&& !Mode->IsPaused() && !bAllHidden;
	const bool bShowAttackWheel = bPlayUI && Mode->CanFire() && Player != nullptr
		&& Player->GetModel() != nullptr && Player->UsesAttackWheel();
	auto* Setting = static_cast<FPGameProjectSetting*>(FPGameInstance::Get().GetGameProjectSetting());
	const FPVector2 ScreenSize = { (float)Setting->GetDisplayWidth(), (float)Setting->GetDeisplayHeight() };
	const auto Direction = bShowAttackWheel ? Player->GetAttackDirection() : EPlayerAttackDirection::None;
	AttackWheel.UpdateLayout(ScreenSize, Direction, bShowAttackWheel);
	UpdateMatchWidgets(Mode, ScreenSize);
}

void KMHud::UpdateMatchWidgets(KMGameMode* Mode, const FPVector2& ScreenSize)
{
	const KMGameState* State = Mode != nullptr ? &Mode->GetState() : nullptr;
	if (State != nullptr && Mode->IsPlayUI() && !bAllHidden && !Mode->IsPaused())
		BattleTimer.Show(ScreenSize, State->BattleTimeLeft);
	else
		BattleTimer.Hide();

	const bool bShowResult = Mode != nullptr && Mode->IsResultReady() && !bAllHidden;
	if (bShowResult && State->Result == EResult::Win)
		GameWin.Show(ScreenSize, State->DefeatedShips);
	else
		GameWin.Hide();
	if (bShowResult && State->Result == EResult::Lose)
		GameLose.Show(ScreenSize, State->DefeatedShips);
	else
		GameLose.Hide();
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
	else if (Mode->IsPlayUI()) _stprintf_s(text, _T("[P+%d %s] 남은 시간 %.0f   발사 %d"), (int)S.Phase + 1, PHASE_NAME[(int)S.Phase], S.BattleTimeLeft, PlayerShip->PlayerState.Shots);
	else                           _stprintf_s(text, _T("[P+%d %s]"), (int)S.Phase + 1, PHASE_NAME[(int)S.Phase]);
	PhaseText->SetTextData(&bShow, 1, 29, { 0.6f, 1.0f, 0.6f, 1.0f }, text);

	ShowStartPrompt(Mode);

	bResultShow = (S.Phase == EPhase::Result) && S.Result == EResult::Draw && !bAllHidden;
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
	bRankingShow = R.IsRankingOpen() && !bAllHidden;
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

	bPromptShow = Alpha > 0.0f && !bAllHidden;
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

void KMHud::CalFPS(int x, int y)
{
	static UINT  frm = 0;
	static float fps = 0.0f;
	++frm;
	time += static_cast<unsigned int>(GetWorld()->GetGameTimer()->DeltaTimeMS());
	if (time >= 1000)
	{
		fps = (float)(frm * 1000) / (float)time;
		frm = 0;
		time = 0;
	}

	TCHAR text[64];
	_stprintf_s(text, _T("FPS=%.1f/%d"), fps, time);
	FPSText->SetTextData(&bShow, x, y, { 1.0f, 1.0f, 1.0f, 1.0f }, text);
}

void KMHud::SystemInfo(int x, int y, FPVector4 col)
{
	y += 14;
	y += 14;
	y += 14;
	y += 14;

	FPVector4 Col2 = col * 0.7f;
	SystemTitle->SetTextData(&bShow, x, y += 14, col, _T("[SYSTEM]"));

	TCHAR text[1024];

	_stprintf_s(text, _T("GPU: %s"), ForestPearlEngine::GetGameEngine().GetAdapterDescription(0));
	GPUDescriptionText->SetTextData(&bShow, x, y += 14, col, text);

	_stprintf_s(text, _T("Feat: %s"), ForestPearlEngine::GetGameEngine().GetSrtFeatureLevel());
	FeatText->SetTextData(&bShow, x, y += 14, col, text);

	_stprintf_s(text, _T("Res: %dx%d"), ForestPearlEngine::GetGameEngine().GetWidth(), ForestPearlEngine::GetGameEngine().GetHeight());
	ResText->SetTextData(&bShow, x, y += 14, col, text);

	_stprintf_s(text, _T("뒷면 제거:F4 (%s)"), ((isCull == true) ? _T("ON") : _T("OFF")));
	CullText->SetTextData(&bShow, x, y += 14, col, text);

	_stprintf_s(text, _T("깊이테스트:F5 (%s)"), ((ZEnable == true) ? _T("ON") : _T("OFF")));
	DepthText->SetTextData(&bShow, x, y += 14, col, text);

	_stprintf_s(text, _T("채우기:SPACE (%s)"), ((isFill == true) ? _T("SOLID") : _T("WIRE")));
	FillText->SetTextData(&bShow, x, y += 14, col, text);

	_stprintf_s(text, _T("Normal:F6 (%s)"), ((bNormal == true) ? _T("ON") : _T("OFF")));
	NormalText->SetTextData(&bShow, x, y += 14, col, text);

	if (LightCnt == 0) {
		_stprintf_s(text, _T("시간 광원 변경:F7 (%s)"), _T("낮"));
	}
	if (LightCnt == 1) {
		_stprintf_s(text, _T("시간 광원 변경:F7 (%s)"), _T("석양"));
	}
	if (LightCnt == 2) {
		_stprintf_s(text, _T("시간 광원 변경:F7 (%s)"), _T("한 밤"));
	}
	if (LightCnt == 3) {
		_stprintf_s(text, _T("시간 광원 변경:F7 (%s)"), _T("새벽"));
	}
	LightText->SetTextData(&bShow, x, y += 14, col, text);

	_stprintf_s(text, _T("Torch: 1 (%s)"), ((TorchOn == true) ? _T("ON") : _T("OFF")));
	TorchText->SetTextData(&bShow, x, y += 14, col, text);

	if (SeasonCnt == 0) {
		_stprintf_s(text, _T("계절 변경:F8 (%s)"), _T("여름"));
	}
	if (SeasonCnt == 1) {
		_stprintf_s(text, _T("계절 변경:F8 (%s)"), _T("가을"));
	}
	if (SeasonCnt == 2) {
		_stprintf_s(text, _T("계절 변경:F8 (%s)"), _T("겨울"));
	}
	SeasonText->SetTextData(&bShow, x, y += 14, col, text);
}

void KMHud::ShowInfo()
{
	int x = 300, y = 5;

	FPVector4 col = { 1.0f, 1.0f, 1.0f, 1.0f };
	TCHAR text[1024];
	_stprintf_s(text, _T("■ %s"), _T("VVS PROTOTYPE v1"));
	Text1->SetTextData(&bShow, x, y, col, text);
	y += 15;
}

void KMHud::SetActiveViewHelp(FInputValue Value)
{
	if (bAllHidden) return;	//UI 전체 꺼진 동안은 도움말도 안 켬
	std::cout << "F1 : ";
	bShow = !(bShow);
	std::cout << bShow << "\n";
}

void KMHud::SetActiveDepthStencilBuffer(FInputValue Value)
{
	std::cout << "F5 : ";
	ZEnable = !(ZEnable);
	ForestPearlEngine::GetGameEngine().SetZEnable(ZEnable);
	std::cout << ZEnable << "\n";
}

void KMHud::SetCull(struct FInputValue Value)
{
	isCull = !(isCull);
}
void KMHud::SetFill(struct FInputValue Value)
{
	isFill = !(isFill);
}

void KMHud::SetNormalLine(FInputValue Value)
{
	bNormal = !(bNormal);
}

void KMHud::SetDirectionalLightColor(FInputValue Value)
{
	LightCnt++;
	LightCnt %= LightCntMAX;
}

void KMHud::OnTorch(struct FInputValue Value)
{
	TorchOn = !TorchOn;
}

void KMHud::ChangeSeason(float SeasonCnt)
{
	this->SeasonCnt = static_cast<int>(SeasonCnt);
}
