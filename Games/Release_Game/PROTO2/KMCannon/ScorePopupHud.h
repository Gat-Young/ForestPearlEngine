#pragma once
#include "SpriteText.h"

class FPWorld;
class FPCanvasPanel;
class ShipModel;

//전투 (P5) 배 위에 뜨는 점수 변화 (+100 파랑 / -50 빨강) : RPG 데미지 숫자처럼 커졌다 줄며 나타나 위로 떠오르며 사라짐
//  내 배 위 = 내 점수 변화 (크고 진하게), 적 배 위 = 그 적 입장 (맞으면 -, 나를 맞히면 +, 작고 흐리게)
//  자리 = 배 피벗 + 배 높이 3/4 (월드) → 지금 카메라로 화면에 투영. 배를 따라감
//  같은 배 · 같은 부호가 MERGE_TIME 안에 또 오면 한 숫자로 합침 (일제사격 4 발 = +400 하나)
//  KMGameMode::TakeScoreEvents 로 매 프레임 일을 받음. 숫자 칸은 시작할 때 POPUP_MAX 개 만들어 돌려 씀
//  UI 가 멤버로 들고 Initialize · Tick 에서 부름. 캔버스를 BattleTimeHud 다음에 등록
class ScorePopupHud
{
public:
	~ScorePopupHud();
	void Initialize();
	void Tick(FPWorld* World);
	void SetHidden(bool bHide);	//UI 전체 끄기 : Canvas 등록 해제 (안 그림)
	bool bHidden = false;	//UI 전체 꺼짐 (오른Shift + I)

private:
	static const int POPUP_MAX = 12;
	struct FPopup
	{
		SpriteText Text;
		ShipModel* Ship = nullptr;
		int Value = 0;
		float Age = 0;			//나타난 뒤 (초)
		float Stack = 0;		//나타날 때 같은 배에 아직 떠 있던 숫자 수 → 그만큼 위에서 시작 (안 겹치게)
		bool bPlayer = false;
		bool bActive = false;
	};
	FPCanvasPanel* Canvas = nullptr;
	FPopup Popups[POPUP_MAX];

	void Add(ShipModel* Ship, int Delta, bool bPlayer);
	void ClearAll();
};
