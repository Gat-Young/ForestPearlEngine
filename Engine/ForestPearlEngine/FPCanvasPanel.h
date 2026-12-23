#pragma once
#include "FPPanelWidget.h"
#include "Define/FPMath.h"
#include "Renderers/FPRenderingCommon.h"
#include "Renderers/FPReusableRenderList.h"
#include <unordered_map>
#include <vector>
#include <string>

/////////////////////////////////////////////////////////////////////////////////////////////////////////
//절대 위치와 Anchor 기반의 Layout을 담당하는 Panel Widget
//Layout 계산 결과(LayoutSize)에 맞는 RenderTarget을 확보하고, 자식 FPImage를 그 RenderTarget에 렌더링한다
//중첩(Nested)된 하위 Canvas는 Root로 등록하지 않고, 부모 Canvas가 그 RenderTarget을 샘플링하는 Quad로 합성한다
class FPCanvasPanel : public FPPanelWidget
{
	protected:
		//Canvas의 논리적 크기, RootCanvas는 Viewport/화면 해상도 또는 WidgetComponent DrawSize로, 하위 Canvas는 부모의 Layout 결과(LayoutSize)로 결정
		FPVector2 CanvasSize = { 0.0f, 0.0f };

		//RenderTarget 초기화 색상, UI의 Alpha 채널을 유지하기 위해 기본값은 Alpha 0
		FPVector4 ClearColor = { 0.0f, 0.0f, 0.0f, 0.0f };

		//자식 Widget의 Layout 데이터 (CanvasSlots)
		std::unordered_map<FPWidget*, FPCanvasPanelSlot> Slots;

		//AssetManager에 등록되는 RenderTarget 이름, Canvas 인스턴스마다 고유
		std::string RenderTargetName;

		//FPCanvasRenderProxyList에 Root Canvas로 등록되어 있는지 여부, 중복 등록/해제 방지
		bool bRegisteredAsRoot = false;

		//이번 프레임에 그릴 Image Child들의 Draw 데이터 (ZOrder로 정렬된 상태로 채워짐)
		FPReusableRenderList<RenderingData::WidgetDrawItem> DrawItems;

		//이번 프레임에 그릴 TextBlock Child들의 Draw 데이터 (DrawItems와 별도로 관리, DrawItems를 모두 그린 뒤에 그려진다)
		FPReusableRenderList<RenderingData::WidgetTextDrawItem> TextDrawItems;

		//RenderTarget을 실제로 만들었을 때의 CanvasSize, CanvasSize가 바뀔 때만 RenderTarget을 재생성하기 위한 캐시
		FPVector2 LastCreatedRTSize = { -1.0f, -1.0f };

		//중첩 Canvas가 자신의 RenderTarget을 샘플링하는 Quad로 그려지기 위해 쓰는 Material을 직접 만들었는지 여부 (소멸 시 해제 책임)
		bool bOwnsMaterial = false;

		//중첩 Canvas가 부모 Canvas에 Quad로 합류할 때 사용하는 최종 World Matrix (CreateSelfTextureRenderData에서 갱신)
		FPMatrix CachedWorldMatrix;

	public:
		FPCanvasPanel();
		virtual ~FPCanvasPanel();

		void SetCanvasSize(const FPVector2& InSize) { CanvasSize = InSize; }
		FPVector2 GetCanvasSize() const { return CanvasSize; }

		void SetClearColor(const FPVector4& InColor) { ClearColor = InColor; }
		FPVector4 GetClearColor() const { return ClearColor; }

		const std::string& GetRenderTargetName() const { return RenderTargetName; }

		//Screen Space UI의 Root Canvas로 등록/해제 (Renderer가 매 프레임 순회할 목록에 추가)
		void RegisterAsRootCanvas();
		void UnregisterAsRootCanvas();

		//Child 등록과 동시에 기본값의 FPCanvasPanelSlot을 생성, 이미 등록되어 있다면 base와 동일하게 거부
		bool AddChild(FPWidget* Child) override;
		//Child 제거와 동시에 Slot도 제거
		bool RemoveChild(FPWidget* Child) override;
		void RemoveAllChildren() override;

		//Child의 Layout 데이터 조회, Canvas에 등록되어 있지 않으면 nullptr
		FPCanvasPanelSlot* GetSlot(FPWidget* Child);

		//ZOrder(동일 ZOrder는 등록 순서 유지)로 정렬된 Child 목록, Stable Sort 기반
		std::vector<FPWidget*> GetChildrenSortedByZOrder() const;

		//RootCanvas부터 하위 Widget 방향으로 CanvasSize를 기준으로 모든 Child의 LayoutPosition/LayoutSize를 계산
		//하위 Canvas가 있다면 그 Canvas의 CanvasSize도 함께 갱신 (§5.1 : 하위 Canvas 크기는 부모 Layout 결과를 사용)
		void ArrangeChildren();

		//CanvasSize에 맞는 RenderTarget을 확보하고, Image/중첩 Canvas Child들의 DrawItems를 ZOrder 순으로 다시 채운다
		void CreateRenderData() override;

		//중첩 Canvas 자신을 부모 Canvas 안에서 자신의 RenderTarget을 샘플링하는 Quad로 그리기 위한 Material/WorldMatrix 준비 (RootCanvas는 호출되지 않음)
		void CreateSelfTextureRenderData();

		const FPMatrix& GetCachedWorldMatrix() const { return CachedWorldMatrix; }

		const FPReusableRenderList<RenderingData::WidgetDrawItem>& GetDrawItems() const { return DrawItems; }
		const FPReusableRenderList<RenderingData::WidgetTextDrawItem>& GetTextDrawItems() const { return TextDrawItems; }
};
