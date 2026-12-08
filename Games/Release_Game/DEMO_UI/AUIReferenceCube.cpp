#include "AUIReferenceCube.h"
#include "ForestPearlEngine/FPStaticMeshComponent.h"
#include "ForestPearlEngine/FPWidgetComponent.h"
#include "ForestPearlEngine/FPCanvasPanel.h"
#include "ForestPearlEngine/FPImage.h"
#include "ForestPearlEngine/FPTextBlock.h"

AUIReferenceCube::~AUIReferenceCube()
{
	//LabelCanvas의 Child는 소유권이 없는 참조 목록이므로, Image/TextBlock은 여기서 직접 해제
	delete LabelBackground;
	delete LabelText;
	delete LabelCanvas;
}

void AUIReferenceCube::Initialize()
{
	//World Space Widget의 기준점이 되는 Cube (Engine 기본 StaticMesh/Material)
	CubeMesh = new FPStaticMeshComponent(this, "Cube_StaticMesh");
	CubeMesh->SetupAttachment(RootComponent);

	//Cube 위에 떠 있는 World Space 라벨 Widget
	LabelWidgetComponent = new FPWidgetComponent(this);
	LabelWidgetComponent->SetupAttachment(RootComponent);
	LabelWidgetComponent->SetRelativeLocation(FPVector3{ 0.0f, 3.2f, 0.0f });
	LabelWidgetComponent->SetDrawSize(FPVector2{ 320.0f, 140.0f });
	LabelWidgetComponent->SetWidgetSize(FPVector2{ 3.2f, 1.4f });
	LabelWidgetComponent->SetPivot(FPVector2{ 0.5f, 1.0f });	// 하단 중앙 기준 : Cube 바로 위에서 시작해 위로 펼쳐짐

	//FPWidgetComponent가 매 프레임 직접 Arrange/CreateRenderData를 호출하므로 RegisterAsRootCanvas는 호출하지 않는다
	LabelCanvas = new FPCanvasPanel();

	LabelBackground = new FPImage();
	LabelBackground->SetTintColor(FPVector4{ 0.05f, 0.05f, 0.08f, 0.75f });
	LabelCanvas->AddChild(LabelBackground);
	if (FPCanvasPanelSlot* Slot = LabelCanvas->GetSlot(LabelBackground))
	{
		Slot->AnchorMin = { 0.0f, 0.0f };
		Slot->AnchorMax = { 1.0f, 1.0f };	// 전체 Stretch (상하좌우 Margin 0)
		Slot->ZOrder = 0;
	}

	LabelText = new FPTextBlock();
	LabelText->SetText(_T("World Space Widget (FPWidgetComponent)"));
	LabelText->SetColor(FPVector4{ 1.0f, 0.9f, 0.4f, 1.0f });
	LabelText->SetFontScale(0.6f);
	LabelCanvas->AddChild(LabelText);
	if (FPCanvasPanelSlot* Slot = LabelCanvas->GetSlot(LabelText))
	{
		Slot->AnchorMin = { 0.0f, 0.0f };
		Slot->AnchorMax = { 0.0f, 0.0f };	// 고정 위치
		Slot->Position = { 14.0f, 56.0f };
		Slot->ZOrder = 1;
	}

	LabelWidgetComponent->SetWidget(LabelCanvas);
}

void AUIReferenceCube::BeginPlay()
{
}

void AUIReferenceCube::Tick()
{
	__super::Tick();
}

void AUIReferenceCube::ToggleWorldWidget()
{
	if (LabelWidgetComponent == nullptr) return;
	LabelWidgetComponent->SetActive(!LabelWidgetComponent->GetActive());
}
