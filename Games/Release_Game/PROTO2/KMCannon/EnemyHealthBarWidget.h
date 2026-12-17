#pragma once

#include "HealthBarWidget.h"
#include "ForestPearlEngine/FPTextBlock.h"
#include <string>

//적 체력 바 : 바 위에 적 이름 글자. 이름은 Actor 이름 (EnemyShip::GetName) 을 그대로 씀
class EnemyHealthBarWidget final : public HealthBarWidget
{
public:
	static constexpr float NameHeight = 22.0f;	//이름 글자 영역 높이 (px, 해상도 비율로 안 바뀜). 위젯 전체 높이 = NameHeight + 바 높이

	EnemyHealthBarWidget();
	~EnemyHealthBarWidget() override;
	void SetEnemyName(const std::basic_string<TCHAR>& Name);
#ifdef UNICODE
	void SetEnemyName(const std::string& ActorName);	//Actor 이름 (UTF-8) 을 글자로 바꿔 넣음 (Unicode 빌드. 아니면 위 함수가 std::string 을 받음)
#endif

private:
	FPTextBlock EnemyName;
};
