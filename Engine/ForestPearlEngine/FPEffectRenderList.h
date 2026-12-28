#pragma once
#include "Renderers/FPRenderingCommon.h"
#include "Renderers/FPReusableRenderList.h"
#include "FPGameInstanceSubSystem.h"

//////////////////////////////////////////////////////////////////////////////
//
// FPEffectRenderList : 프레임 단위 Effect 렌더링 데이터 제출소
//
//  - 기존 RenderProxyList(영구 등록 방식)와 달리, 매 프레임 EffectSystem이 Submit()으로
//    현재 활성화된 Effect의 렌더링 데이터를 채워 넣는 방식으로 동작한다.
//  - 여기 담기는 데이터는 EffectSystem의 시뮬레이션 데이터와 독립적인 값 복사본이다.
//  - 모든 관련 RenderPass가 끝난 뒤 Reset()으로 유효 개수를 초기화하며, 이는 EffectSystem 내부 시뮬레이션에는 영향을 주지 않는다.
//
class FPEffectRenderList : public FPGameInstanceSubSystem
{
	private:
		FPReusableRenderList<FPEffectRenderData> RenderList;

	public:
		FPEffectRenderList() = default;
		~FPEffectRenderList() = default;

		void Submit(const FPEffectRenderData& Data);

		//슬롯을 받아 직접 기록 : 재사용하는 객체이므로 모든 멤버를 써야 함
		FPEffectRenderData& Acquire();

		const FPReusableRenderList<FPEffectRenderData>& GetRenderList() const;

		//RenderPass 완료 후 호출 : 객체는 남기고 유효 개수만 초기화
		void Reset();

		//Level 전환 : Material 참조까지 끊고 비움
		void Invalidate();
};
