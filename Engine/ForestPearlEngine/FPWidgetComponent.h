#pragma once
#include "FPMeshComponent.h"
#include "Define/FPMath.h"

class FPCanvasPanel;

/////////////////////////////////////////////////////////////////////////////////////////////////////////
//소유하거나 참조하는 FPWidget Tree(Widget)를 World Space Quad에 표현하는 Component
//FPMeshComponent를 상속받아 WorldTransform/Active 상태는 재사용하지만, 일반 MeshRenderList에는 등록하지 않고
//별도의 FPWidgetComponentRenderProxyList에만 등록한다 (설계서 §17 : FPMeshComponent의 일반 MeshRenderList와 중복 등록 금지)
class FPWidgetComponent : public FPMeshComponent
{
	protected:
		//Rendering할 Root Widget (FPCanvasPanel), 소유권은 갖지 않는다
		FPCanvasPanel* Widget = nullptr;

		//Widget Tree를 그릴 Canvas RenderTarget의 해상도 (Pixel 단위)
		FPVector2 DrawSize = { 512.0f, 512.0f };

		//World Space Quad의 표시 크기 (World 단위)
		FPVector2 WidgetSize = { 1.0f, 1.0f };

		//World Space Quad 기준점 (Quad 크기에 대한 상대 좌표, FPWidgetTransform.Pivot과 동일한 규약)
		FPVector2 Pivot = { 0.5f, 0.5f };

		//Material을 직접 지정하지 않았을 때 DefaultWidgetComponentMaterial을 만들어 썼는지 여부 (소멸 시 해제 책임)
		bool bOwnsMaterial = false;

		//일반 Mesh RenderProxy에는 참여하지 않으므로 아무것도 하지 않는다
		void SetRenderItemData() override {}

	public:
		FPWidgetComponent(FPActor* Owner);
		~FPWidgetComponent();

		void SetWidget(FPCanvasPanel* InWidget) { Widget = InWidget; }
		FPCanvasPanel* GetWidget() const { return Widget; }

		void SetDrawSize(const FPVector2& InDrawSize) { DrawSize = InDrawSize; }
		FPVector2 GetDrawSize() const { return DrawSize; }

		void SetWidgetSize(const FPVector2& InWidgetSize) { WidgetSize = InWidgetSize; }
		FPVector2 GetWidgetSize() const { return WidgetSize; }

		void SetPivot(const FPVector2& InPivot) { Pivot = InPivot; }
		FPVector2 GetPivot() const { return Pivot; }

		//Renderer가 isActive(FPMeshComponent 보호 멤버)를 읽기 위한 Public Getter
		bool GetActive() const { return isActive; }

		//Material이 지정되지 않았으면 DefaultWidgetComponentMaterial을 만들어 반환 (FPImage/FPCanvasPanel과 동일한 지연 생성 패턴)
		FPMaterialInterface* GetOrCreateMaterial();
};
