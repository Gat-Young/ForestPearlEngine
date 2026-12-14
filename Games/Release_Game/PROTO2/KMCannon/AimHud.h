#pragma once

class FPWorld;
class FPTextComponent;
class FPCanvasPanel;
class FPImage;

//조준 HUD : 조준 줄 (y 43, 모드 · 보는 방향 · 쏠 포) + 크로스헤어 (화면 중심 모드일 때만)
//  UI 가 멤버로 들고 Initialize · Tick 에서 부름
class AimHud
{
public:
	~AimHud();
	void Initialize();
	void Tick(FPWorld* World);

private:
	bool AlwaysOn = true;
	FPTextComponent* AimText = nullptr;
	FPCanvasPanel* Canvas = nullptr;	//화면 UI 판 (크로스헤어)
	FPImage* Crosshair = nullptr;		//화면 가운데
};
