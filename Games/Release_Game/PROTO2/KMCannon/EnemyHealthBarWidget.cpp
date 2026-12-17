#include "EnemyHealthBarWidget.h"
#include "../GameFont.h"
#include <Windows.h>

namespace
{
	//Actor 이름 (std::string, UTF-8) → 글자 (TCHAR). Unicode 빌드는 UTF-8 → UTF-16
	std::basic_string<TCHAR> ToTString(const std::string& Text)
	{
#ifdef UNICODE
		if (Text.empty()) return {};
		const int Length = MultiByteToWideChar(CP_UTF8, 0, Text.c_str(), (int)Text.size(), nullptr, 0);
		if (Length <= 0) return {};
		std::wstring Wide(Length, L'\0');
		MultiByteToWideChar(CP_UTF8, 0, Text.c_str(), (int)Text.size(), Wide.data(), Length);
		return Wide;
#else
		return Text;
#endif
	}
}

EnemyHealthBarWidget::EnemyHealthBarWidget() : HealthBarWidget(NameHeight)
{
	EnemyName.SetFont(GameFont::NAME);
	EnemyName.SetFontScale(GameFont::SCALE_RESULT);
	EnemyName.SetCenterHorizontally(true);
	AddChild(&EnemyName);
	auto& Slot = *GetSlot(&EnemyName);
	Slot.AnchorMax = { 1.0f, 0.0f };
	Slot.Size = { 0.0f, NameHeight };
}

EnemyHealthBarWidget::~EnemyHealthBarWidget()
{
	RemoveChild(&EnemyName);
}

void EnemyHealthBarWidget::SetEnemyName(const std::basic_string<TCHAR>& Name)
{
	EnemyName.SetText(Name);
}

#ifdef UNICODE
void EnemyHealthBarWidget::SetEnemyName(const std::string& ActorName)
{
	EnemyName.SetText(ToTString(ActorName));
}
#endif
