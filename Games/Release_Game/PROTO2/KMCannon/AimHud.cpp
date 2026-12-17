#include "AimHud.h"
#include "KMGameMode.h"
#include "../GameFont.h"
#include <algorithm>

AimHud::~AimHud()
{
	Canvas.RemoveAllChildren();
}

void AimHud::Initialize()
{
	for (auto& Line : Lines)
	{
		Line.SetFont(GameFont::NAME);
		Line.SetCenterHorizontally(true);
		Line.SetVisibility(false);
		Canvas.AddChild(&Line);
		auto* Slot = Canvas.GetSlot(&Line);
		Slot->AnchorMin = Slot->AnchorMax = { 0.5f, 0.5f };
		Slot->Alignment = { 0.5f, 0.5f };
	}
	Canvas.RegisterAsRootCanvas();
}

void AimHud::Update(const KMGameMode& Mode, const FPVector2& Size)
{
	Canvas.SetCanvasSize(Size);
	const float Scale = (std::min)(Size.x / 1920.0f, Size.y / 1080.0f);
	for (auto& Line : Lines) Line.SetVisibility(false);
	auto Show = [&](int Index, const TCHAR* Text, float Y, float FontScale)
	{
		auto& Line = Lines[Index];
		Line.SetText(Text);
		Line.SetVisibility(true);
		Line.SetFontScale(FontScale * Scale);
		Line.SetColor(Index == 0 ? FPVector4{ 1.0f, 0.84f, 0.45f, 1.0f } : FPVector4{ 1, 1, 1, 1 });
		auto* Slot = Canvas.GetSlot(&Line);
		Slot->Size = { Size.x, 48.0f * Scale };
		Slot->Position = { 0, Y * Scale };
	};

	switch (Mode.GetInputMode())
	{
	case EGameInputMode::Title:
		Show(0, _T("A  또는 아무 버튼으로 시작"), 336, 0.9f);
		Show(1, _T("RT  일제 발사      D-Pad 좌우  선박 선택      Start  메뉴"), 416, 0.58f);
		Show(2, _T("항해 중    D-Pad ↑↓  속도 1~3단계      A 유지  돌진"), 466, 0.52f);
		break;
	case EGameInputMode::FreeCam:
		Show(1, _T("L-Stick  이동     R-Stick  시점     Start  메뉴"), 485, 0.52f);
		break;
	default: break;
	}
}
