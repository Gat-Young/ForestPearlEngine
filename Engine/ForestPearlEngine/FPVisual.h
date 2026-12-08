#pragma once
#include "Object/Object.h"

/////////////////////////////////////////////////////////////////////////////////////////////////////////
//UI 시스템에 속하는 모든 객체의 최상위 기반 클래스
//FPObject와 FPWidget 사이에 위치하며, 이후 UI 전용 공통 기능이 추가될 확장 지점으로 사용
class FPVisual : public FPObject
{
	public:
		virtual ~FPVisual() = default;
};
