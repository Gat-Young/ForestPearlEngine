#include "ScorePopupHud.h"
#include "KMGameMode.h"
#include "ShipModel.h"
#include "../Ship.h"
#include "ForestPearlEngine/FPCanvasPanel.h"
#include "ForestPearlEngine/FPCameraComponent.h"
#include "ForestPearlEngine/FPWorld.h"
#include "ForestPearlEngine/FPGameTimer.h"
#include "ForestPearlEngine/FPGameInstance.h"
#include "ForestPearlEngine/FPGameProjectSetting.h"
#include <algorithm>
#include <cmath>
#include <string>

namespace
{
	const float LIFE = 1.2f;			//나타나서 사라질 때까지 (초)
	const float MERGE_TIME = 0.2f;		//이 안에 같은 배 · 같은 부호가 또 오면 합침 (일제사격)
	const float POP_TIME = 0.2f;		//나타날 때 커졌다 줄어드는 시간 (초)
	const float POP_SCALE = 0.6f;		//나타난 순간 크기 = 1 + 이 값
	const float RISE_PX = 70.0f;		//사라질 때까지 올라가는 거리 (2560 기준 픽셀)
	const float FADE_START = 0.4f;		//이 초부터 서서히 사라짐 (그 전엔 시작 알파 그대로)
	const float STACK_TIME = 0.5f;		//이 초 안에 같은 배에서 뜬 숫자가 있으면 새 숫자는 한 줄 위에서 시작
	const float STACK_GAP = 1.1f;		//한 줄 = 숫자 높이 × 이 값
	const float HEAD_RATIO = 0.75f;		//배 높이 (바닥 = 0, 꼭대기 = 1) 중 숫자가 뜨는 높이

	//내 배 위 · 적 배 위 : 숫자 높이 (2560 기준 픽셀) · 시작 알파
	const float PLAYER_HEIGHT = 40.0f, PLAYER_ALPHA = 0.8f;
	const float ENEMY_HEIGHT = 26.0f, ENEMY_ALPHA = 0.55f;
	const FPVector3 PLUS_COLOR = { 0.35f, 0.65f, 1.0f };	//+ 파랑
	const FPVector3 MINUS_COLOR = { 1.0f, 0.3f, 0.25f };	//- 빨강
}

ScorePopupHud::~ScorePopupHud()
{
	//Canvas 먼저 (자식 목록 정리할 때 자식이 살아 있어야 함) → 글자는 SpriteText 가 지움
	delete Canvas;
}

void ScorePopupHud::Initialize()
{
	Canvas = new FPCanvasPanel();
	Canvas->RegisterAsRootCanvas();
	for (FPopup& P : Popups) P.Text.Initialize(Canvas, 6, ESpriteFont::Brush);	//"+1000" · "-200"
}

void ScorePopupHud::ClearAll()
{
	for (FPopup& P : Popups) { P.bActive = false; P.Text.Hide(); }
}

void ScorePopupHud::Add(ShipModel* Ship, int Delta, bool bPlayer)
{
	//같은 배 · 같은 부호 · 막 나타난 것 → 합침
	for (FPopup& P : Popups)
		if (P.bActive && P.Ship == Ship && P.bPlayer == bPlayer && (P.Value > 0) == (Delta > 0) && P.Age < MERGE_TIME) { P.Value += Delta; return; }

	//빈 칸, 없으면 가장 오래된 칸
	FPopup* Slot = &Popups[0];
	for (FPopup& P : Popups)
	{
		if (!P.bActive) { Slot = &P; break; }
		if (P.Age > Slot->Age) Slot = &P;
	}
	Slot->Stack = 0;
	for (FPopup& P : Popups)
		if (&P != Slot && P.bActive && P.Ship == Ship && P.bPlayer == bPlayer && P.Age < STACK_TIME) Slot->Stack = (std::max)(Slot->Stack, P.Stack + 1.0f);
	Slot->Ship = Ship;
	Slot->Value = Delta;
	Slot->Age = 0;
	Slot->bPlayer = bPlayer;
	Slot->bActive = true;
}

void ScorePopupHud::Tick(FPWorld* World)
{
	KMGameMode* Mode = dynamic_cast<KMGameMode*>(World->GetAuthGameMode());
	if (Mode == nullptr) return;
	std::vector<KMGameMode::FScoreEvent> Events = Mode->TakeScoreEvents();	//전투가 아니어도 비움 (쌓이지 않게)

	Ship* Player = Mode->GetPlayer();
	FPCameraComponent* Cam = Player != nullptr ? Player->GetPlayerCamera() : nullptr;
	if (Mode->GetState().Phase != EPhase::Battle || Mode->IsPaused() || Cam == nullptr)	//설정창 중엔 숨김
	{
		ClearAll();
		Canvas->UnregisterAsRootCanvas();
		return;
	}
	//보일 때만 Canvas 등록 : 엔진이 등록된 Canvas 는 안 보여도 매 프레임 자식 배치 · 정렬 · 화면 크기 RT 지우기 · 합성을 함 (프레임 크게 떨어짐)
	if (!bHidden) Canvas->RegisterAsRootCanvas();	//다시 등록 = 그리기 목록 맨 뒤 → BattleTimeHud 다음 (UI::Tick 순서)
	for (const KMGameMode::FScoreEvent& E : Events) Add(E.Ship, E.Delta, E.bPlayer);

	FPGameProjectSetting* Setting = static_cast<FPGameProjectSetting*>(FPGameInstance::Get().GetGameProjectSetting());
	float W = (float)Setting->GetDisplayWidth(), H = (float)Setting->GetDeisplayHeight();
	float Scale = (std::min)(W / 2560.0f, H / 1440.0f);	//PhaseImageHud 와 같은 비율
	Canvas->SetCanvasSize({ W, H });
	FPMatrix ViewProj = Cam->ViewMatrix * Cam->ProjectionMatrix;
	float Dt = World->GetGameTimer()->DeltaTime();

	for (FPopup& P : Popups)
	{
		if (!P.bActive) continue;
		P.Age += Dt;
		if (P.Age >= LIFE || P.Ship == nullptr) { P.bActive = false; P.Text.Hide(); continue; }

		//배 피벗 + 배 높이 3/4 (HitBox = 모델 기준, 모델 크기 안 곱함) → 화면
		FTransform T = P.Ship->GetActorTransform();
		const FPBoxSphereBounds& Box = P.Ship->GetHitBox();
		float HeadY = (Box.Origin.y - Box.BoxExtent.y + 2.0f * Box.BoxExtent.y * HEAD_RATIO) * T.Scale.y;
		FPVector4 Clip = FPVector4(T.Location.x, T.Location.y + HeadY, T.Location.z, 1.0f) * ViewProj;
		if (Clip.w <= 0.01f) { P.Text.Hide(); continue; }	//카메라 뒤
		float X = Clip.x / Clip.w * 0.5f * W / Scale;		//화면 가운데에서 떨어진 거리 (2560 기준)
		float Y = -Clip.y / Clip.w * 0.5f * H / Scale;

		//나타날 때 커졌다 줄어듦 → 위로 떠오름 (처음 빠르게) → FADE_START 부터 서서히 사라짐
		float t = P.Age / LIFE;
		float Pop = P.Age < POP_TIME ? 1.0f + POP_SCALE * (1.0f - P.Age / POP_TIME) * (1.0f - P.Age / POP_TIME) : 1.0f;
		float Rise = RISE_PX * (1.0f - (1.0f - t) * (1.0f - t));
		float StartAlpha = P.bPlayer ? PLAYER_ALPHA : ENEMY_ALPHA;
		float Alpha = StartAlpha * (P.Age < FADE_START ? 1.0f : 1.0f - (P.Age - FADE_START) / (LIFE - FADE_START));
		const FPVector3& C = P.Value > 0 ? PLUS_COLOR : MINUS_COLOR;

		float Height = P.bPlayer ? PLAYER_HEIGHT : ENEMY_HEIGHT;
		std::string Text = (P.Value > 0 ? "+" : "") + std::to_string(P.Value);
		P.Text.Set(Text, X, Y - Rise - P.Stack * Height * STACK_GAP, Height * Pop, 0, Scale, 0.0f, FPVector4(C.x, C.y, C.z, Alpha));
	}
}

void ScorePopupHud::SetHidden(bool bHide)
{
	bHidden = bHide;	//다시 켤 때 등록은 Tick 이 보일 때만 함
	if (bHide) Canvas->UnregisterAsRootCanvas();
}
