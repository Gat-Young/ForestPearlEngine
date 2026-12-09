#pragma once
#include "ForestPearlEngine/Object/Actor.h"

class FPStaticMeshComponent;
class FPWidgetComponent;
class FPCanvasPanel;
class FPImage;
class FPTextBlock;

// FPWidgetComponent(World Space UI)를 테스트하기 위한 Actor
// 기준이 되는 Cube Mesh 위에, 자신만의 FPCanvasPanel(Root로 등록하지 않음)을 그려 보여주는 World Space Widget을 붙인다
class AUIReferenceCube : public FPActor
{
	private:
		FPStaticMeshComponent* CubeMesh = nullptr;
		FPWidgetComponent* LabelWidgetComponent = nullptr;

		//LabelWidgetComponent가 그리는 Widget Tree (Root Canvas로 등록하지 않음 : FPWidgetComponent가 매 프레임 직접 Arrange/CreateRenderData)
		FPCanvasPanel* LabelCanvas = nullptr;
		FPImage* LabelBackground = nullptr;
		FPTextBlock* LabelText = nullptr;

	public:
		AUIReferenceCube() = default;
		~AUIReferenceCube();

		virtual void Initialize() override;
		virtual void BeginPlay() override;
		virtual void Tick() override;

		//F4 : World Space Widget On/Off (FPWidgetComponent::SetActive)
		void ToggleWorldWidget();
};
