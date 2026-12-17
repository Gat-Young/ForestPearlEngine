#include "BattleTimeHud.h"
#include "KMGameMode.h"
#include "ForestPearlEngine/FPCanvasPanel.h"
#include "ForestPearlEngine/FPWorld.h"
#include "ForestPearlEngine/FPGameInstance.h"
#include "ForestPearlEngine/FPGameProjectSetting.h"
#include <algorithm>
#include <cmath>
#include <cstring>

namespace
{
	//화면 위치 · 크기 (2560×1440 기준 픽셀)
	const float POS_X = 0.0f;			//가운데에서 오른쪽 +
	const float POS_Y = -623.0f;		//가운데에서 아래 + (패널 "남은 시간" 아래 빈칸)
	const float DIGIT_HEIGHT = 32.0f;	//숫자 높이 (붓글씨 시트 = 글자 띠 높이라 고딕보다 크게)

	//점수 : 타이머 패널 (P5_0) 바로 밑, 가운데
	const float SCORE_Y = -545.0f;		//가운데에서 아래 +
	const float SCORE_HEIGHT = 40.0f;
	//점수 색 = 지금 등급 (결과 인장 색 : 수 금 · 우 은 · 미 청동 · 양 회청 · 가 붉은). 판정 전 (MIN_SHOTS 발 전) = 흰색
	const FPVector4 GRADE_COLOR[5] = {
		{ 1.0f, 0.8f, 0.25f, 1.0f }, { 0.8f, 0.9f, 1.0f, 1.0f }, { 1.0f, 0.62f, 0.35f, 1.0f },
		{ 0.55f, 0.75f, 1.0f, 1.0f }, { 1.0f, 0.3f, 0.25f, 1.0f } };
	const FPVector4 SCORE_NO_GRADE = { 1.0f, 1.0f, 1.0f, 1.0f };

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
	//Canvas 는 자식을 지우지 않음 → 글자는 Digits 가 지움
	delete Canvas;
}

void BattleTimeHud::Initialize()
{
	Canvas = new FPCanvasPanel();
	Canvas->RegisterAsRootCanvas();
	Digits.Initialize(Canvas, MAX_GLYPH, ESpriteFont::Brush);	//P5 숫자 = 붓글씨 시트
	Score.Initialize(Canvas, 7, ESpriteFont::Brush);	//"-12345" 까지
}

void BattleTimeHud::Tick(FPWorld* World)
{
	KMGameMode* Mode = dynamic_cast<KMGameMode*>(World->GetAuthGameMode());
	bool bShown = Mode != nullptr && Mode->GetState().Phase == EPhase::Battle && !Mode->IsPaused();	//설정창 중엔 숨김 (설정창 이미지가 아래 캔버스라서)
	//보일 때만 Canvas 등록 : 엔진이 등록된 Canvas 는 안 보여도 매 프레임 자식 배치 · 정렬 · 화면 크기 RT 지우기 · 합성을 함 (프레임 크게 떨어짐)
	if (!bShown) Canvas->UnregisterAsRootCanvas();
	else if (!bHidden) Canvas->RegisterAsRootCanvas();	//다시 등록 = 그리기 목록 맨 뒤 → PhaseImageHud 다음 (UI::Tick 순서)
	if (!bShown)
	{
		Digits.Hide();
		Score.Hide();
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
		SetText(Text, W, H, Pop, OffX, OffY, Shown <= WARN_TIME ? WARN_COLOR : NORMAL_COLOR);	//10 이 보이는 순간부터 빨강
		LastText = Text; LastW = W; LastH = H;
	}
	//점수 : 바뀐 때만 다시 계산 (SpriteText 가 같은 값이면 건너뜀)
	if (Ship* P = Mode->GetPlayer())
	{
		static const char* GRADES = "SABCD";
		const char* G = strchr(GRADES, Mode->GetLiveGrade());	//0 = 판정 전 → 끝 글자 (\0) 를 가리킴
		const FPVector4& Color = (G != nullptr && *G != 0) ? GRADE_COLOR[G - GRADES] : SCORE_NO_GRADE;
		Score.Set(std::to_string(P->PlayerState.Score), 0.0f, SCORE_Y, SCORE_HEIGHT, 0, (std::min)(W / 2560.0f, H / 1440.0f), 0.0f, Color);
	}
	bLastShown = true;
}

void BattleTimeHud::SetText(const std::string& Text, float ScreenW, float ScreenH, float Pop, float OffX, float OffY, const FPVector4& Color)
{
	float Scale = (std::min)(ScreenW / 2560.0f, ScreenH / 1440.0f);	//PhaseImageHud 와 같은 비율
	Canvas->SetCanvasSize({ ScreenW, ScreenH });
	Digits.Set(Text, POS_X + OffX, POS_Y + OffY, DIGIT_HEIGHT * Pop, 0, Scale, 0.0f, Color);	//Pop = 가운데 기준 확대
}

void BattleTimeHud::SetHidden(bool bHide)
{
	bHidden = bHide;	//다시 켤 때 등록은 Tick 이 보일 때만 함
	if (bHide) Canvas->UnregisterAsRootCanvas();
}