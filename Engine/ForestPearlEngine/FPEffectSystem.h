#pragma once
#include "FPGameInstanceSubSystem.h"

class FPEffectRenderList;

//////////////////////////////////////////////////////////////////////////////
//
// FPEffectSystem : 특정 Actor/Component에 종속되지 않는 Effect 전용 SubSystem
//
//  - Client는 이 클래스를 상속받아 Effect별 데이터 구조, Pool, 수명, 시뮬레이션을 직접 구현한다.
//  - Emit()은 공용 가상 함수로 두지 않는다 : 각 Custom EffectSystem이 자신만의 파라미터로 독립 구현한다.
//  - Effect를 발생시킨 Actor가 소멸해도, 이미 발생한 Effect는 자체 수명이 끝날 때까지 시뮬레이션을 유지한다.
//
class FPEffectSystem : public FPGameInstanceSubSystem
{
	public:
		virtual ~FPEffectSystem() override;

		//System 최초 생성 시 1회 호출 : Material 등 리소스 초기화
		virtual void Initialize() {}

		//Effect 시뮬레이션 및 수명 관리 (World Tick 이후 매 프레임 호출)
		virtual void Update(float DeltaTime) = 0;

		//현재 프레임에 활성화된 Effect의 렌더링 데이터를 RenderList에 제출 (Simulation과는 별도 단계)
		virtual void CollectRenderData(FPEffectRenderList& RenderList) = 0;

		//World 전환 시 : 활성화된 Effect 및 시뮬레이션 데이터 초기화
		virtual void Reset() = 0;

		//Engine 종료 시 : System이 소유한 리소스 정리
		virtual void Finalize() {}
};
