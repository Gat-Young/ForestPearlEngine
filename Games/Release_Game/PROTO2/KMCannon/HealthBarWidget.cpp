#include "HealthBarWidget.h"
#include <algorithm>
#include <cmath>

namespace
{
	constexpr float DefaultBarWidth = 512.0f;
	constexpr float DefaultBarHeight = 18.0f;
}

HealthBarWidget::HealthBarWidget(float LabelHeight)
{
	SetCanvasSize({ DefaultBarWidth, DefaultBarHeight + LabelHeight });
	Background.SetTextureName("HP_Bar_BG");
	Fill.SetTextureName("HP_Bar");
	AddChild(&Background);
	AddChild(&Fill);

	//두 이미지를 같은 영역에 배치해 체력에 관계없이 프레임과 채움의 좌표가 일치한다.
	for (FPImage* Image : { &Background, &Fill })
	{
		auto& Slot = *GetSlot(Image);
		Slot.AnchorMax = { 1.0f, 1.0f };
		Slot.Position = { 0.0f, LabelHeight };
		Slot.Size = { 0.0f, 0.0f };
	}
	GetSlot(&Fill)->ZOrder = 1;
}

HealthBarWidget::~HealthBarWidget()
{
	if (FPPanelWidget* Parent = GetParent())
	{
		Parent->RemoveChild(this);
	}
	RemoveAllChildren();
}

void HealthBarWidget::SetHealth(float CurrentHealth, float MaxHealth)
{
	float Fraction = 0.0f;
	if (std::isfinite(CurrentHealth) && std::isfinite(MaxHealth) && MaxHealth > 0.0f)
	{
		Fraction = std::clamp(CurrentHealth, 0.0f, MaxHealth) / MaxHealth;
	}
	Fill.SetVisibility(Fraction > 0.0f);
	Fill.SetCropRight(1.0f - Fraction);
}
