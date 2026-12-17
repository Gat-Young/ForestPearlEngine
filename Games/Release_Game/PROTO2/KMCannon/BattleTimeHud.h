#pragma once
#include <string>
#include <vector>

class FPWorld;
class FPCanvasPanel;
class FPImage;
class FPMaterialInterface;

//전투 (P5) 남은 시간 숫자 : 숫자 시트 (P5_1_num) 에서 글자 칸만 잘라 한 글자 = FPImage 하나로 그림
//  위치 · 크기 = 2560×1440 기준 (cpp 상수), 지금 해상도 비율로 늘림. 타이머 패널 (P5_0) "남은 시간" 아래
//  글자마다 UISpriteMaterial 을 따로 가짐 (UVRect = 시트 안 칸 위치)
//  UI 가 멤버로 들고 Initialize · Tick 에서 부름. 캔버스를 PhaseImageHud 다음에 등록 → 패널 위에 그림
class BattleTimeHud
{
public:
	~BattleTimeHud();
	void Initialize();
	void Tick(FPWorld* World);
	void SetHidden(bool bHide);	//UI 전체 끄기 : Canvas 등록 해제 (안 그림)

private:
	static const int MAX_GLYPH = 3;	//90 초 → 최대 3 자리
	FPCanvasPanel* Canvas = nullptr;
	FPImage* Glyphs[MAX_GLYPH] = {};
	FPMaterialInterface* Mats[MAX_GLYPH] = {};
	std::string LastText;		//바뀐 때만 칸 · 위치 다시 계산
	float LastW = 0, LastH = 0;
	bool bLastShown = false;

	void SetText(const std::string& Text, float ScreenW, float ScreenH, float Pop, float OffX, float OffY);	//Pop = 크기 배율, Off = 흔들림 (2560 기준 픽셀)
};
