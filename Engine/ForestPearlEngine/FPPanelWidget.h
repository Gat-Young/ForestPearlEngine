#pragma once
#include "FPWidget.h"
#include <vector>

/////////////////////////////////////////////////////////////////////////////////////////////////////////
//여러 개의 자식 Widget을 관리하는 Panel Widget 기반 클래스
//Children은 소유권을 갖지 않는 참조 목록 (FPSceneComponent의 ChildComponent와 동일한 방식), 메모리 해제는 생성한 쪽에서 담당
class FPPanelWidget : public FPWidget
{
	protected:
		std::vector<FPWidget*> Children;

	public:
		virtual ~FPPanelWidget();

		//Child를 등록, 이미 다른 Parent에 속해 있다면 먼저 떼어내고(단일 부모 규칙), 순환 참조가 발생하면 등록을 거부
		//FPCanvasPanel 등 하위 Panel이 자신만의 Slot 데이터를 함께 관리할 수 있도록 virtual로 선언
		virtual bool AddChild(FPWidget* Child);
		//Child를 제거, Children에 없으면 false 반환
		virtual bool RemoveChild(FPWidget* Child);
		//모든 Child의 Parent 연결을 끊고 목록을 비움
		virtual void RemoveAllChildren();

		FPWidget* GetChildAt(int Index) const;
		int GetChildCount() const { return (int)Children.size(); }
};
