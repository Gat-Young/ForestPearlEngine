#include "PlayerAttackUIWidget.h"
#include "../Ship.h"
#include "ShipModel.h"
#include "../GameFont.h"
#include <algorithm>
#include <cmath>

namespace
{
	constexpr FPVector2 WheelCenter = { 142.0f, -152.0f };
	constexpr float IconRadius = 74.0f;
	constexpr float SelectionOffset = 34.0f;
}

PlayerAttackUIWidget::PlayerAttackUIWidget()
{
	Wheel.SetTextureName("Attack_Wheel_BG");
	Front.SetTextureName("Front_Attack");
	Left.SetTextureName("Left_Attack");
	Right.SetTextureName("Right_Attack");
	Rear.SetTextureName("Front_Attack");
	FPWidgetTransform Back;
	Back.Angle = 180;
	Rear.SetRenderTransform(Back);
	Selection.SetTextureName("Attack_Wheel_Select");

	for (FPImage* Image : { &Wheel, &Front, &Left, &Right, &Rear, &Selection })
	{
		AddChild(Image);
		FPCanvasPanelSlot* Slot = GetSlot(Image);
		Slot->AnchorMin = Slot->AnchorMax = { 0.0f, 1.0f };
		Slot->Alignment = { 0.5f, 0.5f };
	}
	auto Add = [&](FPWidget* W, int Z)
	{
		AddChild(W);
		auto* Slot = GetSlot(W);
		Slot->AnchorMin = Slot->AnchorMax = { 0, 1 };
		Slot->Alignment = { 0.5f, 0.5f };
		Slot->ZOrder = Z;
	};
	for (int i = 0; i < 4; ++i)
	{
		Reload[i].SetTextureName("HP_Bar");
		Count[i].SetFont(GameFont::NAME);
		Count[i].SetCenterHorizontally(true);
		Add(&Reload[i], 2);
		Add(&Count[i], 3);
	}
	RamFrame.SetTextureName("HP_Bar_BG");
	RamFill.SetTextureName("HP_Bar");
	RamButton.SetTextureName("T_CircularProgress03_3_dds");
	RamKey.SetFont(GameFont::NAME);
	RamKey.SetCenterHorizontally(true);
	RamKey.SetText(_T("A"));
	Add(&RamFrame, 1);
	Add(&RamFill, 2);
	Add(&RamButton, 2);
	Add(&RamKey, 3);
	Wheel.SetOpacity(0.65f);
	GetSlot(&Selection)->ZOrder = 1;
}

PlayerAttackUIWidget::~PlayerAttackUIWidget()
{
	RemoveAllChildren();
}

void PlayerAttackUIWidget::UpdateLayout(const FPVector2& ScreenSize, EPlayerAttackDirection Direction, Ship* Player)
{
	if (!Player || !Player->GetModel() || ScreenSize.x <= 0.0f || ScreenSize.y <= 0.0f)
	{
		UnregisterAsRootCanvas();
		return;
	}

	SetCanvasSize(ScreenSize);
	RegisterAsRootCanvas();
	const float Scale = (std::min)(ScreenSize.x / 1920.0f, ScreenSize.y / 1080.0f);

	auto Place = [&](FPWidget& Image, float X, float Y, float Width, float Height)
	{
		FPCanvasPanelSlot* Slot = GetSlot(&Image);
		Slot->Position = { (WheelCenter.x + X) * Scale, (WheelCenter.y + Y) * Scale };
		Slot->Size = { Width * Scale, Height * Scale };
	};
	Place(Wheel, 0.0f, 0.0f, 222.0f, 222.0f);
	Place(Front, 0.0f, -IconRadius, 68.0f, 68.0f);
	Place(Left, -IconRadius, 0.0f, 68.0f, 68.0f);
	Place(Right, IconRadius, 0.0f, 68.0f, 68.0f);
	Place(Rear, 0, IconRadius, 68, 68);
	FPImage* Icons[] = { &Front, &Left, &Right, &Rear };
	const EPlayerAttackDirection Sides[] = { EPlayerAttackDirection::Front, EPlayerAttackDirection::Left,
		EPlayerAttackDirection::Right, EPlayerAttackDirection::Rear };
	const FPVector2 Offset[] = { { 0, -IconRadius }, { -IconRadius, 0 }, { IconRadius, 0 }, { 0, IconRadius } };
	bool ShowSelection = false;
	for (int i = 0; i < 4; ++i)
	{
		auto S = Player->GetModel()->GetCannonStatus(Sides[i]);
		bool Visible = i != 3 || S.TotalCount > 0;
		bool Selected = Direction == Sides[i];
		if (Visible && Selected) ShowSelection = true;
		auto& Icon = *Icons[i];
		Icon.SetVisibility(Visible);
		Icon.SetOpacity(S.TotalCount == 0 ? 0.22f : Selected ? 1.0f : 0.68f);
		float Value = S.ReadyCount ? 1.0f : 0.32f;
		Icon.SetTintColor({ Value, Value, Value, 1 });
		bool Waiting = S.NextReadyTime > 0;
		Reload[i].SetVisibility(Waiting);
		Reload[i].SetCropRight(1 - std::clamp(S.NextReadyProgress, 0.0f, 1.0f));
		Count[i].SetVisibility(Visible && S.TotalCount > 0);
		if (!Visible || !S.TotalCount) continue;
		TCHAR Text[32];
		if (!S.ReadyCount && Waiting) _stprintf_s(Text, _T("%.1fs"), ceilf(S.NextReadyTime * 10) / 10);
		else _stprintf_s(Text, _T("%d/%d"), S.ReadyCount, S.TotalCount);
		Count[i].SetText(Text);
		Count[i].SetFontScale(0.48f * Scale);
		Count[i].SetColor(S.ReadyCount ? FPVector4(1, 1, 1, 1) : FPVector4(1, 0.8f, 0.4f, 1));
		Place(Count[i], Offset[i].x, Offset[i].y + 9, 76, 18);
		Place(Reload[i], Offset[i].x, Offset[i].y + 22, 54, 7);
	}
	UpdateRamGauge(*Player, Scale);
	Selection.SetVisibility(ShowSelection);
	FPWidgetTransform Transform;
	const float Reach = IconRadius + SelectionOffset;
	switch (Direction)
	{
	case EPlayerAttackDirection::Front:
		Place(Selection, 0.0f, -Reach, 78.0f, 22.0f);
		break;
	case EPlayerAttackDirection::Left:
		Place(Selection, -Reach, 0.0f, 78.0f, 22.0f);
		Transform.Angle = -90.0f;
		break;
	case EPlayerAttackDirection::Right:
		Place(Selection, Reach, 0.0f, 78.0f, 22.0f);
		Transform.Angle = 90.0f;
		break;
	case EPlayerAttackDirection::Rear:
		Place(Selection, 0, Reach, 78, 22);
		Transform.Angle = 180;
		break;
	case EPlayerAttackDirection::None:
		break;
	}
	Selection.SetRenderTransform(Transform);
}

void PlayerAttackUIWidget::UpdateRamGauge(Ship& Player, float Scale)
{
	auto Place = [&](FPWidget& W, float X, float Width, float Height)
	{
		auto* Slot = GetSlot(&W);
		Slot->Position = { X * Scale, -48 * Scale };
		Slot->Size = { Width * Scale, Height * Scale };
	};
	Place(RamFrame, 400, 280, 18);
	Place(RamFill, 400, 280, 18);
	Place(RamButton, 240, 34, 34);
	Place(RamKey, 240, 34, 22);
	float Ratio = Player.GetRamGaugeRatio();
	FPVector4 Color = Player.IsRamming() ? FPVector4(1, 0.68f, 0.18f, 1)
		: !Player.CanRam() ? FPVector4(0.5f, 0.5f, 0.5f, 1)
		: Player.IsRecovering() ? FPVector4(0.45f, 1, 0.8f, 1) : FPVector4(1, 1, 1, 1);
	RamKey.SetFontScale(0.6f * Scale);
	RamKey.SetColor(Color);
	RamButton.SetTintColor(Color);
	RamFill.SetTintColor(Color);
	RamFill.SetVisibility(Ratio > 0);
	RamFill.SetCropRight(1 - Ratio);
	RamFrame.SetOpacity(Player.CanRam() || Player.IsRamming() ? 1.0f : 0.45f);
}
