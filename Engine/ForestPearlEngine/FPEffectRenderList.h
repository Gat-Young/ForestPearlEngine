#pragma once
#include <vector>
#include "Renderers/FPRenderingCommon.h"
#include "FPGameInstanceSubSystem.h"

//////////////////////////////////////////////////////////////////////////////
//
// FPEffectRenderList : 프레임 단위 Effect 렌더링 데이터 제출소
//
//  - 기존 RenderProxyList(영구 등록 방식)와 달리, 매 프레임 EffectSystem이 Submit()으로
//    현재 활성화된 Effect의 렌더링 데이터를 채워 넣는 방식으로 동작한다.
//  - 여기 담기는 데이터는 EffectSystem의 시뮬레이션 데이터와 독립적인 값 복사본이다.
//  - 모든 관련 RenderPass가 끝난 뒤 Clear()로 비우며, 이는 EffectSystem 내부 시뮬레이션에는 영향을 주지 않는다.
//
class FPEffectRenderList : public FPGameInstanceSubSystem
{
	private:
		std::vector<FPEffectRenderData> RenderList;

	public:
		FPEffectRenderList() = default;
		~FPEffectRenderList() = default;

		void Submit(const FPEffectRenderData& Data);

		const std::vector<FPEffectRenderData>& GetRenderList() const;

		//RenderPass 완료 후 호출 : 기존 메모리 할당 공간은 최대한 재사용 (vector::clear)
		void Clear();
};
