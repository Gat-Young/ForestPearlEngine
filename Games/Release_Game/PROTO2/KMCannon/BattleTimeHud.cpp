#include "BattleTimeHud.h"
#include "KMGameMode.h"
#include "ForestPearlEngine/FPCanvasPanel.h"
#include "ForestPearlEngine/FPImage.h"
#include "ForestPearlEngine/FPMaterialInterface.h"
#include "ForestPearlEngine/FPAssetManager.h"
#include "ForestPearlEngine/FPWorld.h"
#include "ForestPearlEngine/FPGameInstance.h"
#include "ForestPearlEngine/FPGameProjectSetting.h"
#include <algorithm>
#include <cmath>

namespace
{
	const char* SHEET = "P5_1_num_dds";			//숫자 시트 텍스처 이름
	const float SHEET_W = 1344.0f, SHEET_H = 756.0f;	//시트 크기 (픽셀)

	//시트 안 숫자 0 ~ 9 칸 (픽셀, 왼쪽 · 오른쪽 x). 세로는 모두 DIGIT_Y0 ~ DIGIT_Y1
	//  ponytail: 칸 간격이 고르지 않은 시트라 손으로 잰 값. 시트를 다시 뽑으면 여기도 다시 재기
	const float DIGIT_X[10][2] = { { 45, 142 }, { 186, 241 }, { 294, 381 }, { 423, 513 }, { 555, 650 },
								   { 692, 780 }, { 820, 912 }, { 951, 1034 }, { 1074, 1166 }, { 1207, 1298 } };
	const float DIGIT_Y0 = 216.0f, DIGIT_Y1 = 333.0f;
	const float PAD = 4.0f;			//칸 둘레 여유 (픽셀) : 글자 가장자리 번짐이 잘리지 않게

	//화면 위치 · 크기 (2560×1440 기준 픽셀)
	const float POS_X = 0.0f;			//가운데에서 오른쪽 +
	const float POS_Y = -623.0f;		//가운데에서 아래 + (패널 "남은 시간" 아래 빈칸)
	const float DIGIT_HEIGHT = 25.0f;	//숫자 높이
	const float GLYPH_GAP = 2.0f;		//글자 사이 간격

	//남은 시간 경고 : WARN_TIME 초 이하부터 글자색 (시트 색 × Tint)
	const float WARN_TIME = 10.0f;
	const FPVector4 NORMAL_COLOR = { 1.0f, 1.0f, 1.0f, 1.0f };	//시트 원래 색
	const FPVector4 WARN_COLOR = { 1.0f, 0.15f, 0.1f, 1.0f };	//빨강

	//마지막 몇 초 : 흔들림 + 숫자가 바뀔 때마다 커졌다 돌아옴 (매 프레임 위치 · 크기 다시 계산)
	const float URGENT_TIME = 5.0f;		//이 초 이하부터
	const float SHAKE_PX = 3.0f;		//흔들림 폭 (2560 기준 픽셀)
	const float SHAKE_SPEED = 40.0f;	//흔들림 빠르기 (클수록 빠름)
	const float BOUNCE_SCALE = 0.5f;	//바뀐 순간 크기 = 1 + 이 값 → 1 초 동안 1 로 돌아옴
}

BattleTimeHud::~BattleTimeHud()
{
	//Canvas 는 자식을 지우지 않음 → 만든 쪽에서 지움. 재질은 FPImage 가 안 지움 (직접 넣은 재질)
	for (int i = 0; i < MAX_GLYPH; i++) { delete Glyphs[i]; delete Mats[i]; }
	delete Canvas;
}

void BattleTimeHud::Initialize()
{
	FPAssetManager* Assets = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
	Canvas = new FPCanvasPanel();
	Canvas->RegisterAsRootCanvas();
	for (int i = 0; i < MAX_GLYPH; i++)
	{
		Mats[i] = Assets->MakeMaterial("UISpriteMaterial", true);
		Glyphs[i] = new FPImage();
		Glyphs[i]->SetMaterial(Mats[i]);
		Glyphs[i]->SetTextureName(SHEET);
		Glyphs[i]->SetVisibility(false);
		Canvas->AddChild(Glyphs[i]);
		if (FPCanvasPanelSlot* Slot = Canvas->GetSlot(Glyphs[i]))	//화면 가운데 기준
		{
			Slot->AnchorMin = { 0.5f, 0.5f };
			Slot->AnchorMax = { 0.5f, 0.5f };
			Slot->Alignment = { 0.5f, 0.5f };
		}
	}
}

void BattleTimeHud::Tick(FPWorld* World)
{
	KMGameMode* Mode = dynamic_cast<KMGameMode*>(World->GetAuthGameMode());
	bool bShown = Mode != nullptr && Mode->GetState().Phase == EPhase::Battle && !Mode->IsPaused();	//설정창 중엔 숨김 (설정창 이미지가 아래 캔버스라서)
	if (!bShown)
	{
		if (bLastShown) for (FPImage* G : Glyphs) G->SetVisibility(false);
		bLastShown = false;
		return;
	}

	FPGameProjectSetting* Setting = static_cast<FPGameProjectSetting*>(FPGameInstance::Get().GetGameProjectSetting());
	float W = (float)Setting->GetDisplayWidth(), H = (float)Setting->GetDeisplayHeight();
	float Left = Mode->GetState().BattleTimeLeft;
	float Shown = std::ceil(Left);	//화면 숫자 (올림 : 0 이 되는 순간 끝)
	std::string Text = std::to_string((int)Shown);
	bool bUrgent = Shown <= URGENT_TIME && Left > 0;
	if (bUrgent || Text != LastText || W != LastW || H != LastH || !bLastShown)
	{
		float Pop = 1.0f, OffX = 0.0f, OffY = 0.0f;
		if (bUrgent)
		{
			float k = 1.0f - (Shown - Left);			//숫자가 바뀐 순간 1 → 다음 숫자 직전 0
			Pop = 1.0f + BOUNCE_SCALE * k * k;			//처음 크게 → 빨리 줄다가 천천히 1 로
			OffX = SHAKE_PX * std::sin(Left * SHAKE_SPEED);	//남은 시간으로 흔듦 → 일시정지 중엔 멈춤
			OffY = SHAKE_PX * std::sin(Left * SHAKE_SPEED * 1.3f + 1.0f);
		}
		SetText(Text, W, H, Pop, OffX, OffY);
		LastText = Text; LastW = W; LastH = H;
		const FPVector4& Color = Shown <= WARN_TIME ? WARN_COLOR : NORMAL_COLOR;	//10 이 보이는 순간부터 빨강
		for (FPImage* G : Glyphs) G->SetTintColor(Color);
	}
	bLastShown = true;
}

void BattleTimeHud::SetText(const std::string& Text, float ScreenW, float ScreenH, float Pop, float OffX, float OffY)
{
	float Scale = (std::min)(ScreenW / 2560.0f, ScreenH / 1440.0f);	//PhaseImageHud 와 같은 비율
	Canvas->SetCanvasSize({ ScreenW, ScreenH });
	float GlyphScale = DIGIT_HEIGHT * Pop / (DIGIT_Y1 - DIGIT_Y0);		//시트 픽셀 → 화면 (2560 기준) 픽셀. Pop = 가운데 기준 확대
	float CellH = (DIGIT_Y1 - DIGIT_Y0 + PAD * 2) * GlyphScale;

	//전체 너비 → 가운데 맞춤 시작 위치
	int N = (std::min)((int)Text.size(), MAX_GLYPH);
	float Total = 0;
	for (int i = 0; i < N; i++) { int D = Text[i] - '0'; Total += (DIGIT_X[D][1] - DIGIT_X[D][0] + PAD * 2) * GlyphScale + (i > 0 ? GLYPH_GAP * Pop : 0); }

	float X = POS_X + OffX - Total * 0.5f;
	for (int i = 0; i < MAX_GLYPH; i++)
	{
		if (i >= N || Text[i] < '0' || Text[i] > '9') { Glyphs[i]->SetVisibility(false); continue; }
		int D = Text[i] - '0';
		float X0 = DIGIT_X[D][0] - PAD, X1 = DIGIT_X[D][1] + PAD, Y0 = DIGIT_Y0 - PAD, Y1 = DIGIT_Y1 + PAD;
		Mats[i]->SetParameter(FPShaderType::PS, "UIConstantBuffer", "UVRect", FPVector4(X0 / SHEET_W, Y0 / SHEET_H, (X1 - X0) / SHEET_W, (Y1 - Y0) / SHEET_H));
		float CellW = (X1 - X0) * GlyphScale;
		if (FPCanvasPanelSlot* Slot = Canvas->GetSlot(Glyphs[i]))
		{
			Slot->Size = { CellW * Scale, CellH * Scale };
			Slot->Position = { (X + CellW * 0.5f) * Scale, (POS_Y + OffY) * Scale };
		}
		Glyphs[i]->SetVisibility(true);
		X += CellW + GLYPH_GAP * Pop;
	}
}

void BattleTimeHud::SetHidden(bool bHide)
{
	if (bHide) Canvas->UnregisterAsRootCanvas();
	else Canvas->RegisterAsRootCanvas();	//다시 등록 = 그리기 목록 맨 뒤 → PhaseImageHud 다음에 부름 (UI::Tick)
}