#include "PlayerAttackUIWidget.h"
#include <algorithm>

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
	Selection.SetTextureName("Attack_Wheel_Select");

	for (FPImage* Image : { &Wheel, &Front, &Left, &Right, &Selection })
	{
		AddChild(Image);
		FPCanvasPanelSlot* Slot = GetSlot(Image);
		Slot->AnchorMin = Slot->AnchorMax = { 0.0f, 1.0f };
		Slot->Alignment = { 0.5f, 0.5f };
	}
	Wheel.SetOpacity(0.65f);
	GetSlot(&Selection)->ZOrder = 1;
}

PlayerAttackUIWidget::~PlayerAttackUIWidget()
{
	RemoveAllChildren();
}

void PlayerAttackUIWidget::UpdateLayout(const FPVector2& ScreenSize, EPlayerAttackDirection Direction, bool bShow)
{
	if (!bShow || ScreenSize.x <= 0.0f || ScreenSize.y <= 0.0f)
	{
		UnregisterAsRootCanvas();
		return;
	}

	SetCanvasSize(ScreenSize);
	RegisterAsRootCanvas();
	const float Scale = (std::min)(ScreenSize.x / 1920.0f, ScreenSize.y / 1080.0f);

	auto Place = [&](FPImage& Image, float X, float Y, float Width, float Height)
	{
		FPCanvasPanelSlot* Slot = GetSlot(&Image);
		Slot->Position = { (WheelCenter.x + X) * Scale, (WheelCenter.y + Y) * Scale };
		Slot->Size = { Width * Scale, Height * Scale };
	};
	Place(Wheel, 0.0f, 0.0f, 222.0f, 222.0f);
	Place(Front, 0.0f, -IconRadius, 68.0f, 68.0f);
	Place(Left, -IconRadius, 0.0f, 68.0f, 68.0f);
	Place(Right, IconRadius, 0.0f, 68.0f, 68.0f);
	Front.SetOpacity(Direction == EPlayerAttackDirection::Front ? 1.0f : 0.55f);
	Left.SetOpacity(Direction == EPlayerAttackDirection::Left ? 1.0f : 0.55f);
	Right.SetOpacity(Direction == EPlayerAttackDirection::Right ? 1.0f : 0.55f);

	Selection.SetVisibility(Direction != EPlayerAttackDirection::None);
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
	case EPlayerAttackDirection::None:
		break;
	}
	Selection.SetRenderTransform(Transform);
}
