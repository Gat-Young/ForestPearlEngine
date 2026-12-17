#pragma once
#include <string>
#include <vector>

class FPWorld;
class FPCanvasPanel;
class FPImage;

//상태별 UI 이미지 : Texture/KM/UI 안 json 중 이름이 "<키>_<순서>_..." 인 것을 자동으로 띄움
//  키   = P0 ~ P7 (그 상태일 때) · ESC (설정창 = 일시정지일 때)
//  순서 = 같은 키 안에서 그리는 순서 (작은 것 먼저 → 큰 것이 위)
//  위치 = 화면 가운데, 크기 = 2560×1440 기준 원래 크기 (DDS 머리에서 읽음) × 지금 해상도 비율
//  위치 = Model/KM/UI_Layout.json 에 이미지 이름별 {"X","Y"} (2560×1440 기준, 가운데에서 떨어진 픽셀, 오른쪽 · 아래 +)
//         오른Shift + O 로 게임 중에 다시 읽음. 없는 이미지는 시작할 때 0, 0 으로 채워 넣음
//  밀어내기 = cpp 의 GetSlideY 에 적은 이미지는 자기 상태가 끝날 때 숨지 않고 그만큼 SLIDE_SPEED 로 움직인 뒤 숨음 (P1 위 · 아래 검정 띠)
//  고정 UI 전용 : Tick 은 상태 · 일시정지 · 해상도가 바뀐 때만 처리 (매 프레임 움직이는 UI 는 각자 HUD 에서)
//  UI 가 멤버로 들고 Initialize · Tick 에서 부름
class PhaseImageHud
{
public:
	~PhaseImageHud();
	void Initialize();
	void Tick(FPWorld* World);
	void SetHidden(bool bHide);	//UI 전체 끄기 : Canvas 등록 해제 (안 그림)
	void FadeOut(const std::string& Name, float Seconds);	//이름 = 텍스처 이름. Seconds 동안 서서히 사라진 뒤 숨김 (일시정지 중엔 멈춤)

private:
	struct Entry
	{
		int Key = 0;		//0 ~ 7 = P0 ~ P7, ESC_KEY = 설정창
		int Order = 0;
		FPImage* Image = nullptr;
		float W = 0, H = 0;	//2560×1440 기준 크기
		float X = 0, Y = 0;	//2560×1440 기준 가운데에서 떨어진 위치
		std::string Name;	//텍스처 이름 = UI_Layout.json 의 키
		float FadeTime = 0, FadeLeft = 0;	//사라지기 전체 · 남은 시간 (초). FadeLeft > 0 = 사라지는 중
		float SlideY = 0;					//상태가 끝날 때 이동할 거리 (0 = 안 움직임, GetSlideY)
		float SlideOffset = 0;				//지금까지 움직인 거리
		bool bSliding = false;
	};
	static const int ESC_KEY = 100;	//상태 번호보다 크게 → 맨 위에 그림
	FPCanvasPanel* Canvas = nullptr;
	std::vector<Entry> Entries;
	//마지막으로 처리한 값 → 바뀐 때만 다시 처리 (처음엔 일부러 안 맞는 값)
	int LastPhase = -2;
	bool bLastPaused = false;
	float LastW = 0, LastH = 0;
	float Scale = 1.0f;	//2560×1440 기준 → 지금 해상도 비율
	bool bReloadHeld = false;
	void LoadLayout();
	void ApplyLayout(float ScreenW, float ScreenH);
	void ApplySlot(Entry& E);	//크기 · 위치 (밀어낸 거리 포함) 를 슬롯에
};
