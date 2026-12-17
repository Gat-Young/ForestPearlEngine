#pragma once

#include "ForestPearlEngine/FPCanvasPanel.h"
#include "ForestPearlEngine/FPImage.h"

//체력 바 공통 부모 : 배경 + 채움 이미지 두 장. 체력 비율만 받아 채움을 오른쪽부터 잘라 냄
//  플레이어용 PlayerHealthBarWidget · 적용 EnemyHealthBarWidget (이름 글자 포함) 이 이 클래스를 물려받음
class HealthBarWidget : public FPCanvasPanel
{
public:
	~HealthBarWidget() override;
	HealthBarWidget(const HealthBarWidget&) = delete;
	HealthBarWidget& operator=(const HealthBarWidget&) = delete;

	void SetHealth(float CurrentHealth, float MaxHealth);

protected:
	explicit HealthBarWidget(float LabelHeight);	//LabelHeight = 바 위에 비워 둘 글자 영역 높이 (px)

private:
	FPImage Background;
	FPImage Fill;
};
