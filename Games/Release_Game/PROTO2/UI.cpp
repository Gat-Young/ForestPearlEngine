#include "UI.h"
#include "ForestPearlEngine/FPAController.h"
#include "ForestPearlEngine/InputValue.h"
#include "ForestPearlEngine/Object/Components/InputComponent.h"
#include "ForestPearlEngine/FPGameTimer.h"
#include "ForestPearlEngine/FPWorld.h"
#include "ForestPearlEngine/ForestPearlEngine.h"
#include <iostream>
#include <Windows.h>

void UI::Initialize()
{
	SetUIContext(&AlwaysOn, 1, 1, { 1.0f, 1.0f, 1.0f, 1.0f }, _T(""));
	FPSText = TextComponets.back();

	Hud.Initialize();	//게임 HUD : 카메라 줄 · 상태 줄 · 결과
	Aim.Initialize();	//조준 줄 · 크로스헤어
	PhaseImages.Initialize();	//상태별 UI 이미지 (크로스헤어보다 위)
	BattleTime.Initialize();	//전투 남은 시간 숫자 (타이머 패널 이미지보다 위)
	ScorePopups.Initialize();	//배 위 점수 변화
	Result.Initialize();	//결과 화면 이미지 UI (가장 위)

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
	Hud.Tick(GetWorld());
	Hud.SetShow(bShow);	//F1 → 카메라 줄 · 상태 줄
	Aim.SetShow(bShow);	//F1 → 조준 줄
	Aim.Tick(GetWorld());
	PhaseImages.Tick(GetWorld());
	BattleTime.Tick(GetWorld());
	ScorePopups.Tick(GetWorld());
	Result.Tick(GetWorld());

	//오른Shift + I : 상태와 관계없이 UI 전체 (글자 · 이미지 · 크로스헤어) 끄기 · 켜기
	bool bPrev = bHideAllHeld;
	bHideAllHeld = (GetAsyncKeyState(VK_RSHIFT) & 0x8000) && (GetAsyncKeyState('I') & 0x8000);
	if (bHideAllHeld && !bPrev)
	{
		bAllHidden = !bAllHidden;
		if (bAllHidden) bShowBeforeHide = bShow;
		bShow = bAllHidden ? false : bShowBeforeHide;
		AlwaysOn = !bAllHidden;
		Hud.SetHidden(bAllHidden);
		Aim.SetHidden(bAllHidden);			//크로스헤어 먼저 → 이미지 UI 가 위 (처음 등록 순서 그대로)
		PhaseImages.SetHidden(bAllHidden);
		BattleTime.SetHidden(bAllHidden);	//이미지 UI 다음 → 숫자가 패널 위
		ScorePopups.SetHidden(bAllHidden);
		Result.SetHidden(bAllHidden);
		std::cout << "[UI] 전체 " << (bAllHidden ? "끔" : "켬") << std::endl;
	}

	//오른Shift + G : 렌더 DrawCall 콘솔 로그 켜기 · 끄기 (기본 끔)
	bool bPrevLog = bDrawCallLogHeld;
	bDrawCallLogHeld = (GetAsyncKeyState(VK_RSHIFT) & 0x8000) && (GetAsyncKeyState('G') & 0x8000);
	if (bDrawCallLogHeld && !bPrevLog)
	{
		bool bOn = ForestPearlEngine::GetGameEngine().ToggleDrawCallLog();
		std::cout << "[Render] DrawCall 로그 " << (bOn ? "켬" : "끔") << std::endl;
	}
}

void UI::CalFPS(int x, int y)
{
	static UINT  frm = 0;
	static float fps = 0.0f;
	++frm;
	static ULONGLONG oldtime = static_cast<ULONGLONG>(GetWorld()->GetGameTimer()->DeltaTimeMS());
	ULONGLONG		 nowtime = static_cast<ULONGLONG>(GetWorld()->GetGameTimer()->DeltaTimeMS());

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
}

void UI::SetUIContext(bool* actieve, int x, int y, FPVector4 color, std::basic_string<TCHAR> text)
{
	FPTextComponent* TextComponet = new FPTextComponent();
	TextComponet->SetTextData(actieve, x, y, color, text);
	TextComponets.push_back(TextComponet);
}

void UI::SetActiveViewHelp(FInputValue Value)
{
	if (bAllHidden) return;	//UI 전체 꺼진 동안은 도움말도 안 켬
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
	this->SeasonCnt = static_cast<int>(SeasonCnt);
}