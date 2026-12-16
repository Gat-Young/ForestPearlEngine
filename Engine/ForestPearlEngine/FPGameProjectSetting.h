#pragma once
#include <string>
#include <unordered_map>
#include <Windows.h>
#include "../ForestPearlEngine/Define/FPMath.h"
#include "FPGameInstanceSubSystem.h"

class FPGameProjectSetting : public FPGameInstanceSubSystem
{
	private:
		std::wstring WinClassName;
		std::wstring WinName;
		int WinWidth = 960;		//기본 윈도우 사이즈
		int WinHeight = 600;	//기본 윈도우 사이즈
		int DisplayWidth;
		int DisplayHeight;
		float DisplayAspect = 960.0f / 600.0f;		//기본 가로:세로 비율
		int MSAA = 1;
		int AF = 1;
		bool FullScreen = false;
		bool VSync = true;
		int Hz = 60;
		bool bShowCursor = true;	//창 클라이언트 영역 위에서 마우스 커서 표시 여부

		HWND hwnd;


	public:
		FPGameProjectSetting() = default;
		~FPGameProjectSetting() = default;

		void SetHWND(HWND hwnd);
		
		void SetWinClassName(std::wstring WinClassName);
		void SetWinName(std::wstring WinName);
		void SetWinWidth(int WinWidth);
		void SetWinHeight(int WinHeight);
		void SetDisplayWidth(int DisplayWidth);
		void SetDisplayHeight(int DisplayHeight);
		void SetMSAA(int MSAA);
		void SetAF(int AF);
		void SetFullScreen(bool FullScreen);
		void SetVSync(bool VSync);
		void SetHz(int Hz);
		//커서 표시 여부를 바꾸고, 커서가 창 클라이언트 영역 안에 있으면 즉시 반영한다.
		void SetShowCursor(bool bShowCursor);
		void ProjectSetting();
		void SyncGameSettingData();

		std::wstring GetWinClassName();
		std::wstring GetWinName();
		int GetWinWidth();
		int GetWinHeight();
		int GetDisplayWidth();
		int GetDeisplayHeight();
		float GetDisplayAspect();
		int GetMSAA();
		int GetAF();
		bool GetFullScreen();
		bool GetVSync();
		int GetHz();
		bool GetShowCursor();
		HWND GetHWND();

		void CalculateDisplaySize();
};