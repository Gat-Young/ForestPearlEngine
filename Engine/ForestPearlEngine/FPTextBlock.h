#pragma once
#include "FPWidget.h"
#include "tchar.h"
#include <string>

/////////////////////////////////////////////////////////////////////////////////////////////////////////
//단일 문자열을 Canvas RenderTarget에 SpriteFont/SpriteBatch로 그리는 Widget
//Material/Mesh를 쓰지 않고, LayoutPosition을 그대로 Canvas 좌상단 기준 Pixel 좌표로 사용한다
class FPTextBlock : public FPWidget
{
	protected:
		std::basic_string<TCHAR> Text;
		FPVector4 Color = { 1.0f, 1.0f, 1.0f, 1.0f };
		std::string FontName = "DefaultFont";	//사용할 Font Asset 이름 (지정하지 않으면 DefaultFont)
		float FontScale = 1.0f;
		bool bCenterHorizontally = false;

		//CreateRenderData에서 갱신되는, 이번 프레임에 그릴 Canvas 좌상단 기준 Pixel 좌표
		FPVector2 CachedScreenPosition = { 0.0f, 0.0f };

	public:
		FPTextBlock() = default;
		virtual ~FPTextBlock() override = default;

		void SetText(const std::basic_string<TCHAR>& InText) { Text = InText; }
		const std::basic_string<TCHAR>& GetText() const { return Text; }

		void SetColor(const FPVector4& InColor) { Color = InColor; }
		FPVector4 GetColor() const { return Color; }

		void SetFont(const std::string& InFontName) { FontName = InFontName; }
		const std::string& GetFontName() const { return FontName; }

		void SetFontScale(float InScale) { FontScale = InScale; }
		float GetFontScale() const { return FontScale; }

		void SetCenterHorizontally(bool bCentered) { bCenterHorizontally = bCentered; }

		const FPVector2& GetCachedScreenPosition() const { return CachedScreenPosition; }

		void CreateRenderData() override;
};
