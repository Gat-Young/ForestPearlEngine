#include "FPPanelWidget.h"
#include <algorithm>

FPPanelWidget::~FPPanelWidget()
{
	RemoveAllChildren();
}

bool FPPanelWidget::AddChild(FPWidget* Child)
{
	if (Child == nullptr || Child == this) return false;

	//순환 참조 검사 : Child가 this의 상위(조상) Panel 중 하나라면 등록을 거부
	for (FPPanelWidget* Ancestor = this->GetParent(); Ancestor != nullptr; Ancestor = Ancestor->GetParent())
	{
		if (Ancestor == Child) return false;
	}

	//Widget은 하나의 부모 Panel만 가질 수 있으므로, 기존 Parent가 있다면 먼저 떼어낸다
	if (FPPanelWidget* OldParent = Child->GetParent())
	{
		OldParent->RemoveChild(Child);
	}

	Children.push_back(Child);
	Child->SetParent(this);
	return true;
}

bool FPPanelWidget::RemoveChild(FPWidget* Child)
{
	auto It = std::find(Children.begin(), Children.end(), Child);
	if (It == Children.end()) return false;

	Children.erase(It);
	Child->SetParent(nullptr);
	return true;
}

void FPPanelWidget::RemoveAllChildren()
{
	for (FPWidget* Child : Children)
	{
		Child->SetParent(nullptr);
	}
	Children.clear();
}

FPWidget* FPPanelWidget::GetChildAt(int Index) const
{
	if (Index < 0 || Index >= (int)Children.size()) return nullptr;
	return Children[Index];
}
