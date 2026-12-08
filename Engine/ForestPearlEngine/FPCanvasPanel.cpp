#include "FPCanvasPanel.h"
#include "FPImage.h"
#include "FPGameInstance.h"
#include "FPAssetManager.h"
#include "FPCanvasRenderProxyList.h"
#include "FPMaterialInterface.h"
#include "FPGameProjectSetting.h"
#include <algorithm>
#include <sstream>

FPCanvasPanel::FPCanvasPanel()
{
	//Canvas 인스턴스마다 고유한 RenderTarget 이름을 this 포인터 주소로 생성
	std::ostringstream NameStream;
	NameStream << "Canvas_RT_" << this;
	RenderTargetName = NameStream.str();
}

FPCanvasPanel::~FPCanvasPanel()
{
	UnregisterAsRootCanvas();
}

void FPCanvasPanel::RegisterAsRootCanvas()
{
	if (bRegisteredAsRoot) return;

	//RootCanvas의 CanvasSize를 아직 지정하지 않았다면 화면 해상도로 기본값을 채운다
	if (CanvasSize.x <= 0.0f || CanvasSize.y <= 0.0f)
	{
		FPGameProjectSetting* GameProjectSetting = static_cast<FPGameProjectSetting*>(FPGameInstance::Get().GetGameProjectSetting());
		CanvasSize = { (float)GameProjectSetting->GetDisplayWidth(), (float)GameProjectSetting->GetDeisplayHeight() };
	}

	FPCanvasRenderProxyList* CanvasRenderList = static_cast<FPCanvasRenderProxyList*>(FPGameInstance::Get().GetCanvasRenderList());
	CanvasRenderList->RegistRenderList(this);
	bRegisteredAsRoot = true;
}

void FPCanvasPanel::UnregisterAsRootCanvas()
{
	if (!bRegisteredAsRoot) return;

	FPCanvasRenderProxyList* CanvasRenderList = static_cast<FPCanvasRenderProxyList*>(FPGameInstance::Get().GetCanvasRenderList());
	CanvasRenderList->UnregistRenderList(this);
	bRegisteredAsRoot = false;
}

bool FPCanvasPanel::AddChild(FPWidget* Child)
{
	if (!FPPanelWidget::AddChild(Child)) return false;

	Slots[Child] = FPCanvasPanelSlot();
	return true;
}

bool FPCanvasPanel::RemoveChild(FPWidget* Child)
{
	if (!FPPanelWidget::RemoveChild(Child)) return false;

	Slots.erase(Child);
	return true;
}

void FPCanvasPanel::RemoveAllChildren()
{
	Slots.clear();
	FPPanelWidget::RemoveAllChildren();
}

FPCanvasPanelSlot* FPCanvasPanel::GetSlot(FPWidget* Child)
{
	auto It = Slots.find(Child);
	if (It == Slots.end()) return nullptr;

	return &It->second;
}

std::vector<FPWidget*> FPCanvasPanel::GetChildrenSortedByZOrder() const
{
	std::vector<FPWidget*> SortedChildren;
	SortedChildren.reserve(GetChildCount());

	for (int Index = 0; Index < GetChildCount(); ++Index)
	{
		SortedChildren.push_back(GetChildAt(Index));
	}

	//ZOrder로 정렬, 동일한 ZOrder끼리는 등록(Children) 순서를 유지하는 정렬(Stable Sort)
	std::stable_sort(SortedChildren.begin(), SortedChildren.end(), [this](FPWidget* A, FPWidget* B)
	{
		auto ItA = Slots.find(A);
		auto ItB = Slots.find(B);
		int ZOrderA = (ItA != Slots.end()) ? ItA->second.ZOrder : 0;
		int ZOrderB = (ItB != Slots.end()) ? ItB->second.ZOrder : 0;
		return ZOrderA < ZOrderB;
	});

	return SortedChildren;
}

void FPCanvasPanel::ArrangeChildren()
{
	for (int Index = 0; Index < GetChildCount(); ++Index)
	{
		FPWidget* Child = GetChildAt(Index);
		FPCanvasPanelSlot* Slot = GetSlot(Child);
		if (Slot == nullptr) continue;

		FPVector2 ChildLayoutPosition;
		FPVector2 ChildLayoutSize;

		//X축 : AnchorMin == AnchorMax면 고정 위치/크기, 다르면 Position/Size를 시작/종료 Margin으로 해석
		if (Slot->AnchorMin.x == Slot->AnchorMax.x)
		{
			float AnchorPointX = Slot->AnchorMin.x * CanvasSize.x;
			ChildLayoutSize.x = Slot->Size.x;
			ChildLayoutPosition.x = AnchorPointX + Slot->Position.x - Slot->Alignment.x * Slot->Size.x;
		}
		else
		{
			float AnchorMinX = Slot->AnchorMin.x * CanvasSize.x;
			float AnchorMaxX = Slot->AnchorMax.x * CanvasSize.x;
			ChildLayoutPosition.x = AnchorMinX + Slot->Position.x;
			ChildLayoutSize.x = (AnchorMaxX - AnchorMinX) - Slot->Position.x - Slot->Size.x;
		}

		//Y축 (X축과 동일한 규칙)
		if (Slot->AnchorMin.y == Slot->AnchorMax.y)
		{
			float AnchorPointY = Slot->AnchorMin.y * CanvasSize.y;
			ChildLayoutSize.y = Slot->Size.y;
			ChildLayoutPosition.y = AnchorPointY + Slot->Position.y - Slot->Alignment.y * Slot->Size.y;
		}
		else
		{
			float AnchorMinY = Slot->AnchorMin.y * CanvasSize.y;
			float AnchorMaxY = Slot->AnchorMax.y * CanvasSize.y;
			ChildLayoutPosition.y = AnchorMinY + Slot->Position.y;
			ChildLayoutSize.y = (AnchorMaxY - AnchorMinY) - Slot->Position.y - Slot->Size.y;
		}

		Child->SetLayoutPosition(ChildLayoutPosition);
		Child->SetLayoutSize(ChildLayoutSize);

		//하위 Canvas라면 그 Canvas의 CanvasSize를 이번에 계산한 LayoutSize로 갱신, 재귀적으로 Arrange 수행
		if (FPCanvasPanel* ChildCanvas = dynamic_cast<FPCanvasPanel*>(Child))
		{
			ChildCanvas->SetCanvasSize(ChildLayoutSize);
			ChildCanvas->ArrangeChildren();
		}
	}
}

void FPCanvasPanel::CreateRenderData()
{
	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	//CanvasSize에 맞는 RenderTarget을 확보, 처음 생성되거나 CanvasSize가 바뀐 경우에만 다시 만들어 매 프레임 재생성을 피한다
	if (!AssetManager->HasRenderTargetData(RenderTargetName) ||
		LastCreatedRTSize.x != CanvasSize.x || LastCreatedRTSize.y != CanvasSize.y)
	{
		FPRenderTargetTexture2DInfo RTInfo;
		RTInfo.Name = RenderTargetName;
		RTInfo.SizeX = CanvasSize.x > 0.0f ? (unsigned int)CanvasSize.x : 1;
		RTInfo.SizeY = CanvasSize.y > 0.0f ? (unsigned int)CanvasSize.y : 1;
		RTInfo.RenderTragetFormat = FPRenderTargetFormat::RGBA8;
		RTInfo.ClearColor = ClearColor;
		RTInfo.MSAA = 1;
		RTInfo.MipMap = false;
		RTInfo.Owner = AssetOwner::Engine;

		AssetManager->MakeRenderTarget(RTInfo);
		LastCreatedRTSize = CanvasSize;
	}

	//ZOrder 순으로 정렬된 Image Child들의 DrawItems를 다시 채운다 (하위 Canvas 합성은 이후 Phase에서 구현)
	DrawItems.clear();

	std::vector<FPWidget*> SortedChildren = GetChildrenSortedByZOrder();
	for (FPWidget* Child : SortedChildren)
	{
		if (!Child->GetVisibility()) continue;

		FPImage* ChildImage = dynamic_cast<FPImage*>(Child);
		if (ChildImage == nullptr) continue;

		ChildImage->CreateRenderData();

		FPMaterialInterface* ChildMaterial = ChildImage->GetMaterial();
		if (ChildMaterial == nullptr) continue;

		RenderingData::WidgetDrawItem DrawItem;
		DrawItem.WorldMatrix = ChildImage->GetCachedWorldMatrix();
		DrawItem.VertexShaderPath = *(ChildMaterial->GetVertexShader());
		DrawItem.PixelShaderPath = *(ChildMaterial->GetPixelShader());
		DrawItem.BlendState = *(ChildMaterial->GetBlendState());
		DrawItem.Resources = ChildMaterial->GetReflectionData()->Resources;
		DrawItem.Samplers = ChildMaterial->GetReflectionData()->Samplers;
		DrawItem.VertexConstBuffer = *(ChildMaterial->GetVertexConstantBufferRenderData());
		DrawItem.PixelConstBuffer = *(ChildMaterial->GetPixelConstantBufferRenderData());

		DrawItems.push_back(std::move(DrawItem));
	}
}
