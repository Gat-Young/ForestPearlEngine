#pragma once
#include "FPVisual.h"
#include "Define/FPMath.h"

class FPPanelWidget;
class FPCanvasPanel;
class FPMaterialInterface;

/////////////////////////////////////////////////////////////////////////////////////////////////////////
//모든 UI 요소가 공통으로 가지는 속성과 기능을 관리하는 Widget 기반 클래스
//Widget Tree상의 Parent 연결과 Layout 계산 결과(DesiredSize/LayoutPosition/LayoutSize)는
//FPPanelWidget::AddChild/RemoveChild, FPCanvasPanel::ArrangeChildren에서만 변경되도록 friend로 제한
class FPWidget : public FPVisual
{
	friend class FPPanelWidget;
	friend class FPCanvasPanel;

	protected:
		FPPanelWidget* Parent = nullptr;

		FPWidgetTransform RenderTransform;
		bool bVisible = true;
		float RenderOpacity = 1.0f;
		FPMaterialInterface* Material = nullptr;

		//Layout 계산 결과, Measure(DesiredSize)는 이후 Phase(Image/TextBlock)에서 구현
		FPVector2 DesiredSize = { 0.0f, 0.0f };
		//Arrange 결과 : 부모 Canvas 기준 LayoutPosition/LayoutSize
		FPVector2 LayoutPosition = { 0.0f, 0.0f };
		FPVector2 LayoutSize = { 0.0f, 0.0f };

		//Widget Tree상의 Parent 연결, FPPanelWidget만 호출
		void SetParent(FPPanelWidget* InParent) { Parent = InParent; }

		//Arrange 결과 반영, FPCanvasPanel::ArrangeChildren만 호출
		void SetLayoutPosition(const FPVector2& InPosition) { LayoutPosition = InPosition; }
		void SetLayoutSize(const FPVector2& InSize) { LayoutSize = InSize; }

	public:
		virtual ~FPWidget() = default;

		void SetRenderTransform(const FPWidgetTransform& InTransform) { RenderTransform = InTransform; }
		const FPWidgetTransform& GetRenderTransform() const { return RenderTransform; }

		void SetVisibility(bool bInVisible) { bVisible = bInVisible; }
		bool GetVisibility() const { return bVisible; }

		void SetRenderOpacity(float InOpacity) { RenderOpacity = InOpacity; }
		float GetRenderOpacity() const { return RenderOpacity; }

		void SetMaterial(FPMaterialInterface* InMaterial) { Material = InMaterial; }
		FPMaterialInterface* GetMaterial() const { return Material; }

		FPVector2 GetDesiredSize() const { return DesiredSize; }
		FPVector2 GetLayoutPosition() const { return LayoutPosition; }
		FPVector2 GetLayoutSize() const { return LayoutSize; }

		FPPanelWidget* GetParent() const { return Parent; }

		//Layout(Arrange) 결과 위에 RenderTransform(Translation/Scale/Angle/Pivot)을 적용한 최종 World Matrix
		//공용 QuadMesh(Quad2D)는 로컬 좌표가 -0.5~0.5인 중심(Center) 기준 Mesh이므로,
		//LayoutSize로 Scale한 뒤 Pivot 지점이 원점에 오도록 이동시켜 그 지점을 기준으로 RenderTransform(Scale/Rotate)을 적용하고,
		//다시 Pivot의 최종 위치(LayoutPosition + LayoutSize * Pivot)로 옮긴다
		//부모 Canvas와의 합성은 Rendering 단계(Canvas 합성 시점)에서 처리하므로 여기서는 상위 Tree를 거슬러 올라가지 않는다
		FPMatrix GetLayoutTransformMatrix() const
		{
			FPVector2 PivotWorld = { LayoutPosition.x + LayoutSize.x * RenderTransform.Pivot.x, LayoutPosition.y + LayoutSize.y * RenderTransform.Pivot.y };
			//Pivot이 (0.5, 0.5)면 Quad의 중심과 일치하므로 0이 되는 보정값
			FPVector2 CenterOffset = { LayoutSize.x * (0.5f - RenderTransform.Pivot.x), LayoutSize.y * (0.5f - RenderTransform.Pivot.y) };

			FPMatrix ScaleLayout = MatrixScaling(FPVector3(LayoutSize.x, LayoutSize.y, 1.0f));
			FPMatrix TranslateToPivotOrigin = MatrtixTranslation(CenterOffset.x, CenterOffset.y, 0.0f);
			FPMatrix ScaleRender = MatrixScaling(FPVector3(RenderTransform.Scale.x, RenderTransform.Scale.y, 1.0f));
			FPMatrix Rotation = FPMatrix(DirectX::XMMatrixRotationZ(DegToRad(RenderTransform.Angle)));
			//Z=0이면 DrawWidgetItem의 Ortho Projection(Near=1.0f)보다 카메라에 가까워 Near Plane에 Clip되어 아무것도 그려지지 않는다
			//(MakeQuad2DMVP가 전체화면 Quad를 Z=2.0f에 두는 것과 동일한 이유로, Near~Far 사이에 오도록 Z=2.0f를 사용)
			FPMatrix TranslateToPivotWorld = MatrtixTranslation(PivotWorld.x + RenderTransform.Translation.x, PivotWorld.y + RenderTransform.Translation.y, 2.0f);

			return ScaleLayout * TranslateToPivotOrigin * ScaleRender * Rotation * TranslateToPivotWorld;
		}

		//Widget Rendering Data 생성, 실제 Canvas/Rendering 연동은 이후 Phase에서 구현
		virtual void CreateRenderData() = 0;
};
