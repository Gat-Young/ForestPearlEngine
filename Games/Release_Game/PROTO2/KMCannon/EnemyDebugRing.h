#pragma once
#include "ForestPearlEngine/FPGizmoComponent.h"
#include <string>

//////////////////////////////////////////////////////////////////////////////
//
// 적 AI 디버그용 원 : 수평 (XZ 평면) 으로 눕힌 선 원 (Gizmo 선 렌더링 사용)
//
//  - 단위 반지름 원을 한 번만 만들고 (색마다 메쉬 하나), Place 로 위치 · 반지름만 바꿈 (크기 = Scale)
//  - EnemyShip 이 Debug 빌드에서만 만들어 영역을 그림 (EnemyAI.h 의 ENEMY_AI_DEBUG). 오른Shift + N 으로 켬/끔
//
class EnemyDebugRing : public FPGizmoComponent
{
public:
	EnemyDebugRing(FPActor* Owner, const std::string& MeshPath, float R, float G, float B);

	void Place(const FPVector3& Center, float Radius);	//월드 중심 · 반지름 (m)
};
