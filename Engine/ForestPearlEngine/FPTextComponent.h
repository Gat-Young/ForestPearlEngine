#pragma once
#include "FPTextRenderProxyList.h"

class FPTextComponent
{
	private:
		int priority = 0;
		bool* active;
		int x;
		int y;
		FPVector4 color;
		std::basic_string<TCHAR> msg;
		std::string FontName = "DefaultFont";	//사용할 Font Asset 이름 (지정하지 않으면 DefaultFont)
		float FontScale = 1.0f;					//만들어진 글자를 화면에서 확대 · 축소하는 배율
		UIContextProxy* RenderItem = nullptr;

		void RegistTextRenderList();

	public:
		FPTextComponent();

		void SetTextData(bool* active, int x, int y, FPVector4 color, std::basic_string<TCHAR> msg);

		//Font 선택 : FPAssetManager 에 등록된 Font Asset 이름 (RenderProxy 는 이 멤버의 주소를 가리키므로 바꿔도 다시 등록하지 않음)
		void SetFont(const std::string& InFontName);
		void SetFontScale(float InFontScale);

		const std::string& GetFontName() const { return FontName; }
		float GetFontScale() const { return FontScale; }
		~FPTextComponent();
};