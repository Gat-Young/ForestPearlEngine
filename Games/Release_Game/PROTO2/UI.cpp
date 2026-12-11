#include "UI.h"
#include "ForestPearlEngine/FPAController.h"
#include "ForestPearlEngine/InputValue.h"
#include "ForestPearlEngine/Object/Components/InputComponent.h"
#include "ForestPearlEngine/FPGameTimer.h"
#include "ForestPearlEngine/FPWorld.h"
#include "ForestPearlEngine/ForestPearlEngine.h"
#include <iostream>
#include <Windows.h>
#include "Ship.h"
#include "ForestPearlEngine/Utility/FPGameplayStatics.h"
#include "KMCannon/KMGameMode.h"
#include "KMCannon/ShipModel.h"
#include <cmath>

void UI::Initialize()
{
	SetUIContext(&AlwaysOn, 1, 1, { 1.0f, 1.0f, 1.0f, 1.0f }, _T(""));
	FPSText = TextComponets.back();

	SetUIContext(&AlwaysOn, 1, 15, { 1.0f, 1.0f, 0.4f, 1.0f }, _T(""));
	CameraInfoText = TextComponets.back();

	SetUIContext(&AlwaysOn, 1, 29, { 0.6f, 1.0f, 0.6f, 1.0f }, _T(""));
	PhaseText = TextComponets.back();
	SetUIContext(&AlwaysOn, 1, 43, { 1.0f, 0.7f, 0.4f, 1.0f }, _T(""));
	AimText = TextComponets.back();
	SetUIContext(&bResultShow, 0, 0, { 1.0f, 0.9f, 0.3f, 1.0f }, _T(""));
	ResultTitle = TextComponets.back();
	SetUIContext(&bResultShow, 0, 0, { 1.0f, 1.0f, 1.0f, 1.0f }, _T(""));
	ResultScore = TextComponets.back();
	SetUIContext(&bResultShow, 0, 0, { 0.8f, 0.8f, 0.8f, 1.0f }, _T(""));
	ResultDetail = TextComponets.back();

	SetUIContext(&bShow, 0, 0, { 1.0f, 1.0f, 1.0f, 1.0f }, _T(""));
	Text1 = TextComponets.back();

	SetUIContext(&bShow, 0, 0, { 1.0f, 1.0f, 1.0f, 1.0f }, _T(""));
	Text2 = TextComponets.back();

	SetUIContext(&bShow, 0, 0, { 1.0f, 1.0f, 1.0f, 1.0f }, _T(""));
	Text3 = TextComponets.back();

	SetUIContext(&bShow, 0, 0, { 1.0f, 1.0f, 1.0f, 1.0f }, _T(""));
	Text4 = TextComponets.back();

	SetUIContext(&bShow, 0, 0, { 1.0f, 1.0f, 1.0f, 1.0f }, _T(""));
	Text5 = TextComponets.back();

	SetUIContext(&bShow, 0, 0, { 1.0f, 1.0f, 1.0f, 1.0f }, _T(""));
	Text6 = TextComponets.back();

	SetUIContext(&bShow, 0, 0, { 1.0f, 1.0f, 1.0f, 1.0f }, _T(""));
	Text7 = TextComponets.back();

	SetUIContext(&bShow, 0, 0, { 1.0f, 1.0f, 1.0f, 1.0f }, _T(""));
	Text8 = TextComponets.back();

	SetUIContext(&bShow, 0, 0, { 1.0f, 1.0f, 1.0f, 1.0f }, _T(""));
	Text9 = TextComponets.back();

	SetUIContext(&bShow, 0, 0, { 1.0f, 1.0f, 1.0f, 1.0f }, _T(""));
	SystemTitle = TextComponets.back();

	SetUIContext(&bShow, 0, 0, { 1.0f, 1.0f, 1.0f, 1.0f }, _T(""));
	GPUDescriptionText = TextComponets.back();

	SetUIContext(&bShow, 0, 0, { 1.0f, 1.0f, 1.0f, 1.0f }, _T(""));
	FeatText = TextComponets.back();

	SetUIContext(&bShow, 0, 0, { 1.0f, 1.0f, 1.0f, 1.0f }, _T(""));
	ResText = TextComponets.back();

	SetUIContext(&bShow, 0, 0, { 1.0f, 1.0f, 1.0f, 1.0f }, _T(""));
	GridText = TextComponets.back();

	SetUIContext(&bShow, 0, 0, { 1.0f, 1.0f, 1.0f, 1.0f }, _T(""));
	AxisText = TextComponets.back();

	SetUIContext(&bShow, 0, 0, { 1.0f, 1.0f, 1.0f, 1.0f }, _T(""));
	CullText = TextComponets.back();

	SetUIContext(&bShow, 0, 0, { 1.0f, 1.0f, 1.0f, 1.0f }, _T(""));
	DepthText = TextComponets.back();

	SetUIContext(&bShow, 0, 0, { 1.0f, 1.0f, 1.0f, 1.0f }, _T(""));
	FillText = TextComponets.back();

	SetUIContext(&bShow, 0, 0, { 1.0f, 1.0f, 1.0f, 1.0f }, _T(""));
	NormalText = TextComponets.back();

	SetUIContext(&bShow, 0, 0, { 1.0f, 1.0f, 1.0f, 1.0f }, _T(""));
	LightText = TextComponets.back();

	SetUIContext(&bShow, 0, 0, { 1.0f, 1.0f, 1.0f, 1.0f }, _T(""));
	TorchText = TextComponets.back();

	SetUIContext(&bShow, 0, 0, { 1.0f, 1.0f, 1.0f, 1.0f }, _T(""));
	SeasonText = TextComponets.back();
}

void UI::BeginPlay()
{
}

void UI::Tick()
{
	ShowInfo();
	CalFPS(1, 1);
	ShowCameraInfo();
	ShowGameState();
	ShowAim();
}

void UI::ShowAim()
{
	Ship* PlayerShip = static_cast<Ship*>(FPGameplayStatics::GetActorOfClass(GetWorld(), "Ship"));
	if (PlayerShip == nullptr || PlayerShip->GetModel() == nullptr)
	{
		return;
	}
	ShipModel* Model = PlayerShip->GetModel();
	FPVector3 Look = PlayerShip->GetLookTarget();

	//보는 방향 : 모델 기준 수평 각도 (0 = 앞(+z), + = 오른쪽)
	FPVector3 L = Model->ToLocal(Look);
	float Deg = atan2f(L.x, L.z) * 180.0f / 3.14159265f;
	const TCHAR* Dir = (fabsf(Deg) <= 45.0f) ? _T("앞") : (fabsf(Deg) >= 135.0f) ? _T("뒤") : (Deg < 0) ? _T("왼쪽") : _T("오른쪽");

	if (PlayerShip->Aim.FiresAtTarget())	//타겟 모드, 또는 혼합 모드 + 왼Shift : 타겟 구슬 기준 문구
	{
		FPVector3 T = PlayerShip->Aim.GetTarget();
		FPVector3 TL = Model->ToLocal(T);
		float TDeg = atan2f(TL.x, TL.z) * 180.0f / 3.14159265f;
		const TCHAR* Side = (fabsf(TDeg) <= 45.0f) ? _T("앞") : (fabsf(TDeg) >= 135.0f) ? _T("뒤") : (TDeg < 0) ? _T("왼쪽") : _T("오른쪽");
		FPVector3 H = T - PlayerShip->GetActorTransform().Location;	H.y = 0;
		int N = Model->CountTargetCannons(T);

		TCHAR text[128];
		if (N < 0) _stprintf_s(text, _T("조준 [%s]%s %s %.0fm  Space → 베럴 준비 중"), PlayerAim::GetModeName(PlayerShip->Aim.GetMode()), PlayerShip->Aim.IsAiming() ? _T(" 조준중") : _T(""), Side, H.Length());
		else       _stprintf_s(text, _T("조준 [%s]%s %s %.0fm  Space → %s 뱃전 %d문"), PlayerAim::GetModeName(PlayerShip->Aim.GetMode()), PlayerShip->Aim.IsAiming() ? _T(" 조준중") : _T(""), Side, H.Length(), TL.x < 0 ? _T("왼쪽") : _T("오른쪽"), N);
		AimText->SetTextData(&AlwaysOn, 1, 43, { 1.0f, 0.7f, 0.4f, 1.0f }, text);
		return;
	}

	bool bLeft = false, bRight = false;
	Model->GetAimSides(Look, bLeft, bRight);
	const TCHAR* Fire = (bLeft && bRight) ? _T("양쪽 뱃전") : bLeft ? _T("왼쪽 뱃전") : bRight ? _T("오른쪽 뱃전") : _T("쏠 포 없음");

	TCHAR text[128];
	_stprintf_s(text, _T("조준 [%s] [%s %.0f°]  Space → %s"), PlayerAim::GetModeName(PlayerShip->Aim.GetMode()), Dir, Deg, Fire);
	AimText->SetTextData(&AlwaysOn, 1, 43, { 1.0f, 0.7f, 0.4f, 1.0f }, text);
}

void UI::ShowGameState()
{
	KMGameMode* Mode = dynamic_cast<KMGameMode*>(GetWorld()->GetAuthGameMode());
	Ship* PlayerShip = static_cast<Ship*>(FPGameplayStatics::GetActorOfClass(GetWorld(), "Ship"));
	if (Mode == nullptr || PlayerShip == nullptr)
	{
		return;
	}

	static const TCHAR* PHASE_NAME[] = { _T("로비 (Enter 시작)"), _T("출항"), _T("항해"), _T("적 출현"), _T("전투"), _T("결과 (Enter 로비로)"), _T("귀환") };
	static const TCHAR* RESULT_NAME[] = { _T(""), _T("승리"), _T("패배"), _T("무승부") };
	static_assert(sizeof(PHASE_NAME) / sizeof(PHASE_NAME[0]) == (int)EPhase::COUNT, "PHASE_NAME 줄 수 = EPhase 개수");

	const KMGameState& S = Mode->GetState();
	TCHAR text[128];
	if (S.Phase == EPhase::Battle) _stprintf_s(text, _T("[P+%d %s] 남은 시간 %.0f   발사 %d"), (int)S.Phase + 1, PHASE_NAME[(int)S.Phase], S.BattleTimeLeft, PlayerShip->PlayerState.Shots);
	else                           _stprintf_s(text, _T("[P+%d %s]"), (int)S.Phase + 1, PHASE_NAME[(int)S.Phase]);
	PhaseText->SetTextData(&AlwaysOn, 1, 29, { 0.6f, 1.0f, 0.6f, 1.0f }, text);

	bResultShow = (S.Phase == EPhase::Result);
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
	_stprintf_s(text, _T("발사 %d   명중 %d   크리티컬 %d   명중률 %.0f%%"), P.Shots, P.Hits, P.CriticalHits, Acc);
	ResultDetail->SetTextData(&bResultShow, x, y + 40, { 0.8f, 0.8f, 0.8f, 1.0f }, text);
}

void UI::ShowCameraInfo()
{
	Ship* PlayerShip = static_cast<Ship*>(FPGameplayStatics::GetActorOfClass(GetWorld(), "Ship"));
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
	CameraInfoText->SetTextData(&AlwaysOn, 1, 15, { 1.0f, 1.0f, 0.4f, 1.0f }, text);
}

void UI::CalFPS(int x, int y)
{
	static UINT  frm = 0;
	static float fps = 0.0f;
	++frm;
	static ULONGLONG oldtime = GetWorld()->GetGameTimer()->DeltaTimeMS();
	ULONGLONG		 nowtime = GetWorld()->GetGameTimer()->DeltaTimeMS();

	time += GetWorld()->GetGameTimer()->DeltaTimeMS();
	if (time >= 1000)
	{
		fps = (float)(frm * 1000) / (float)time;
		frm = 0;
		time = 0;
	}

	TCHAR text[64];
	_stprintf_s(text, _T("FPS=%.1f/%d"), fps, time);
	FPSText->SetTextData(&AlwaysOn, x, y, { 1.0f, 1.0f, 1.0f, 1.0f }, text);
}

void UI::SystemInfo(int x, int y, FPVector4 col)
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

	_stprintf_s(text, _T("Grid:F2"));
	GridText->SetTextData(&bShow, x, y += 14, (GridOn == true) ? col : Col2, text);

	_stprintf_s(text, _T("Axis:F3"));
	AxisText->SetTextData(&bShow, x, y += 14, (AxisOn == true) ? col : Col2, text);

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

void UI::AdapterInfo(int index, int x, int& y, FPVector4 col)
{
}

void UI::ShowInfo()
{
	int x = 300, y = 5;

	FPVector4 col = { 1.0f, 1.0f, 1.0f, 1.0f };
	TCHAR text[1024];
	_stprintf_s(text, _T("■ %s"), _T("VVS PROTOTYPE v1"));
	Text1->SetTextData(&bShow, x, y, col, text);
	y += 15;

	SystemInfo(1, 20, { 1.0f, 1.0f, 0.0f, 1.0f });
}

void UI::SetUIContext(bool* actieve, int x, int y, FPVector4 color, std::basic_string<TCHAR> text)
{
	FPTextComponent* TextComponet = new FPTextComponent();
	TextComponet->SetTextData(actieve, x, y, color, text);
	TextComponets.push_back(TextComponet);
}

void UI::SetActiveViewHelp(FInputValue Value)
{
	std::cout << "F1 : ";
	bShow = !(bShow);
	std::cout << bShow << "\n";
}

void UI::SetActiveDepthStencilBuffer(FInputValue Value)
{
	std::cout << "F5 : ";
	ZEnable = !(ZEnable);
	ForestPearlEngine::GetGameEngine().SetZEnable(ZEnable);
	std::cout << ZEnable << "\n";
}

void UI::SetGridOn(struct FInputValue Value)
{
	GridOn = !(GridOn);
}
void UI::SetAxisOn(struct FInputValue Value)
{
	AxisOn = !(AxisOn);
}
void UI::SetCull(struct FInputValue Value)
{
	isCull = !(isCull);
}
void UI::SetFill(struct FInputValue Value)
{
	isFill = !(isFill);
}

void UI::SetNormalLine(FInputValue Value)
{
	bNormal = !(bNormal);
}

void UI::SetDirectionalLightColor(FInputValue Value)
{
	LightCnt++;
	LightCnt %= LightCntMAX;
}

void UI::OnTorch(struct FInputValue Value)
{
	TorchOn = !TorchOn;
}

void UI::ChangeSeason(float SeasonCnt)
{
	this->SeasonCnt = SeasonCnt;
}