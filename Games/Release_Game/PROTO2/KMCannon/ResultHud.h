#pragma once
#include "SpriteText.h"
#include "ResultRecord.h"

class FPWorld;
class FPCanvasPanel;
class FPImage;
class FPMaterialInterface;

//결과 화면 (P6) 이미지 UI : 등급 인장 · 결과 패널 · 참가 번호 칸 · 최고 기록 배너 (+ 신기록 표시) · 명예의 전당 (L)
//  이미지 = Texture/KM/UI 의 RES_*.dds (이름이 P숫자_ 가 아니라 PhaseImageHud 가 자동으로 안 띄움 → 여기서 띄우고 숨김)
//  숫자 = 숫자 시트 (SpriteText). 숫자 자리 = 각 이미지 안 픽셀 위치 (cpp 상수) → 이미지를 옮기거나 키우면 같이 따라감
//  이미지 위치 · 크기 = Model/KM/UI_Layout.json 의 RES_Grade · RES_Panel · RES_Number · RES_Best · RES_Rank
//         {"X","Y" = 2560×1440 기준 가운데에서 떨어진 픽셀, "S" = 배율}. 오른Shift + O 로 다시 읽음. 없으면 시작할 때 기본값으로 채움
//  랭킹이 열리면 (L) 결과 패널들은 숨기고 명예의 전당만. 설정창 (Esc) 중엔 전부 숨김
//  UI 가 멤버로 들고 Initialize · Tick 에서 부름. 캔버스를 BattleTimeHud 다음에 등록 → 가장 위
class ResultHud
{
public:
	~ResultHud();
	void Initialize();
	void Tick(FPWorld* World);
	void SetHidden(bool bHide);	//UI 전체 끄기 : Canvas 등록 해제 (안 그림)
	bool bHidden = false;	//UI 전체 꺼짐 (오른Shift + I)

private:
	enum EImage { GRADE_S, GRADE_A, GRADE_B, GRADE_C, GRADE_D, PANEL, NUMBER, BEST, NEW_BEST, RANK, IMAGE_COUNT };
	enum ELayout { L_GRADE, L_PANEL, L_NUMBER, L_BEST, L_RANK, LAYOUT_COUNT };
	struct FLayout { const char* Key; float X, Y, S; };
	FLayout Layouts[LAYOUT_COUNT] = {
		{ "RES_Grade", -380.0f, -60.0f, 0.9f },
		{ "RES_Panel", 220.0f, -60.0f, 1.1f },
		{ "RES_Number", 0.0f, 380.0f, 1.0f },
		{ "RES_Best", 891.0f, -532.0f, 1.0f },
		{ "RES_Rank", 0.0f, 0.0f, 1.75f },
	};

	//등급 도장 (작은 것) : 시트 (RES_GradeSheet) 에서 한 칸
	struct FStamp { FPImage* Image = nullptr; FPMaterialInterface* Mat = nullptr; };
	struct FRankLine { SpriteText No, Score, Number, Acc, Time; FStamp Stamp; };

	FPCanvasPanel* Canvas = nullptr;
	FPImage* Images[IMAGE_COUNT] = {};
	SpriteText ScoreText, HitsText, AccText, DamagedText, NumberText;	//결과 패널 · 번호 칸
	SpriteText BestScore, BestNumber, BestTime;							//최고 기록 배너
	FStamp BestStamp;
	FRankLine Lines[ResultRecord::RANK_MAX];							//명예의 전당 1 ~ 10위
	bool bLastShown = false;
	bool bReloadHeld = false;

	void LoadLayout(bool bAddMissing);	//UI_Layout.json → Layouts (bAddMissing = 없는 키를 기본값으로 써 넣음)
	FStamp MakeStamp();
	void HideAll();
	void PlaceImage(EImage Img, ELayout L, float Scale);
	//이미지 안 픽셀 (Px, Py) → 화면 (2560 기준, 가운데에서 떨어진) 좌표
	void ToScreen(ELayout L, EImage Img, float Px, float Py, float& OutX, float& OutY) const;
	void SetStamp(FStamp& St, char Grade, ELayout L, EImage Img, float Px, float Py, float Size, float Scale);	//Grade 0 = 숨김
};
