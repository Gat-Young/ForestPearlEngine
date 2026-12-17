#include "AimHud.h"
#include "PlayerAim.h"
#include "KMGameMode.h"
#include "ShipModel.h"
#include "TargetFire.h"
#include "ScreenFire.h"
#include "../Ship.h"
#include "ForestPearlEngine/FPTextComponent.h"
#include "ForestPearlEngine/FPCanvasPanel.h"
#include "ForestPearlEngine/FPImage.h"
#include "ForestPearlEngine/FPWorld.h"
#include "ForestPearlEngine/Utility/FPGameplayStatics.h"
#include "../GameFont.h"
#include <tchar.h>
#include <cmath>

namespace
{
	const float CROSSHAIR_SIZE = 64.0f;	//크로스헤어 크기 (픽셀)
	//크로스헤어 색 (R, G, B, A) : 흰 텍스처에 곱해짐
	const FPVector4 CROSSHAIR_READY = { 1.0f, 0.55f, 0.1f, 1.0f };	//직선탄으로 쏠 수 있음 (사거리 안 목표) : 주황
	const FPVector4 CROSSHAIR_OUT = { 1.0f, 0.95f, 0.2f, 1.0f };	//사거리 밖 · 목표 없음 (포트리스 방식) : 노랑
}

AimHud::~AimHud()
{
	//Canvas 는 자식을 지우지 않음 → 만든 쪽에서 지움
	delete Canvas;	//~FPCanvasPanel 이 화면 등록을 풂
	delete Crosshair;
	delete AimText;
}

void AimHud::Initialize()
{
	AimText = new FPTextComponent();
	AimText->SetFont(GameFont::NAME);
	AimText->SetFontScale(GameFont::SCALE_HUD);
	AimText->SetTextData(&bShow, 1, 43, { 1.0f, 0.7f, 0.4f, 1.0f }, _T(""));

	//크로스헤어 : 화면 가운데 고정. 켜고 끄기는 Tick (화면 중심 모드일 때만)
	Canvas = new FPCanvasPanel();
	Canvas->RegisterAsRootCanvas();
	Crosshair = new FPImage();
	Crosshair->SetTextureName("T_CircularProgress03_3_dds");
	Crosshair->SetVisibility(false);
	Canvas->AddChild(Crosshair);
	if (FPCanvasPanelSlot* Slot = Canvas->GetSlot(Crosshair))
	{
		Slot->AnchorMin = { 0.5f, 0.5f };
		Slot->AnchorMax = { 0.5f, 0.5f };
		Slot->Alignment = { 0.5f, 0.5f };
		Slot->Size = { CROSSHAIR_SIZE, CROSSHAIR_SIZE };
	}
}

void AimHud::Tick(FPWorld* World)
{
	Ship* PlayerShip = static_cast<Ship*>(FPGameplayStatics::GetActorOfClass(World, "Ship"));
	KMGameMode* Mode = dynamic_cast<KMGameMode*>(World->GetAuthGameMode());
	const bool bPlayUI = Mode == nullptr || Mode->IsPlayUI();	//타이틀 · 시작 연출 (Letterbox 가 남은 동안) · 결과에서는 크로스헤어 숨김. GameMode 없는 레벨은 항상
	bool bScreen = bPlayUI && PlayerShip != nullptr && PlayerShip->GetModel() != nullptr && PlayerShip->Aim.GetMode() == EFireMode::Screen;
	Crosshair->SetVisibility(bScreen);
	if (PlayerShip == nullptr || PlayerShip->GetModel() == nullptr)
	{
		return;
	}
	ShipModel* Model = PlayerShip->GetModel();
	FPVector3 Look = PlayerShip->GetLookTarget();

	if (bScreen)	//화면 중심 : 직선이면 거리, 아니면 포트리스 방식
	{
		FPVector3 Cam = PlayerShip->GetCameraLocation(), Point;
		float Dist = 0.0f;
		TCHAR text[128];
		bool bReady = ScreenFire::Aim(*Model, Cam, (Look - Cam).Normalize(), Point, &Dist);
		Crosshair->SetTintColor(bReady ? CROSSHAIR_READY : CROSSHAIR_OUT);
		if (bReady) _stprintf_s(text, _T("조준 [화면]  Space → 바로 명중 %.0fm"), Dist);
		else _stprintf_s(text, _T("조준 [화면]  Space → 각도 발사 (사거리 밖)"));
		AimText->SetTextData(&bShow, 1, 43, { 1.0f, 0.7f, 0.4f, 1.0f }, text);
		return;
	}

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
		int N = TargetFire::Count(*Model, T);

		TCHAR text[128];
		if (N < 0) _stprintf_s(text, _T("조준 [%s]%s %s %.0fm  Space → 베럴 준비 중"), PlayerAim::GetModeName(PlayerShip->Aim.GetMode()), PlayerShip->Aim.IsAiming() ? _T(" 조준중") : _T(""), Side, H.Length());
		else       _stprintf_s(text, _T("조준 [%s]%s %s %.0fm  Space → %s 뱃전 %d문"), PlayerAim::GetModeName(PlayerShip->Aim.GetMode()), PlayerShip->Aim.IsAiming() ? _T(" 조준중") : _T(""), Side, H.Length(), TL.x < 0 ? _T("왼쪽") : _T("오른쪽"), N);
		AimText->SetTextData(&bShow, 1, 43, { 1.0f, 0.7f, 0.4f, 1.0f }, text);
		return;
	}

	bool bLeft = false, bRight = false;
	Model->GetAimSides(Look, bLeft, bRight);
	const TCHAR* Fire = (bLeft && bRight) ? _T("양쪽 뱃전") : bLeft ? _T("왼쪽 뱃전") : bRight ? _T("오른쪽 뱃전") : _T("쏠 포 없음");

	TCHAR text[128];
	_stprintf_s(text, _T("조준 [%s] [%s %.0f°]  Space → %s"), PlayerAim::GetModeName(PlayerShip->Aim.GetMode()), Dir, Deg, Fire);
	AimText->SetTextData(&bShow, 1, 43, { 1.0f, 0.7f, 0.4f, 1.0f }, text);
}

void AimHud::SetHidden(bool bHide)
{
	if (bHide) Canvas->UnregisterAsRootCanvas();
	else Canvas->RegisterAsRootCanvas();	//다시 등록 = 그리기 목록 맨 뒤 → 켤 때 순서 지켜서 부름 (KMHud::Tick)
}
