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
		UIContextProxy* RenderItem = nullptr;

		void RegistTextRenderList();

	public:
		FPTextComponent();

		void SetTextData(bool* active, int x, int y, FPVector4 color, std::basic_string<TCHAR> msg);
		~FPTextComponent();
};