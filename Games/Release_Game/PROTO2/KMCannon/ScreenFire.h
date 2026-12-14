#pragma once
#include "ForestPearlEngine/Define/FPMath.h"

class ShipModel;

//화면 중심 모드 (Q 를 누르고 있거나 Tab 으로 고름)
//  시선이 처음 닿는 곳 (다른 팀 배 상자 · 수면) 이 직선 사거리 안이면 가장 가까운 포 1 문이 쏘고 그 자리에 바로 맞음 (히트스캔)
//  사거리 밖 · 닿는 곳 없음 = 포트리스 방식 (카메라 요 · 피치로 중력 있는 포탄)
//  Self = 쏘는 배, CamDir = 정규화된 시선
namespace ScreenFire
{
	//닿고 직선 사거리 안이면 true. OutPoint = 맞을 점, OutDist = 가장 가까운 포 → 맞을 점 거리, OutShip = 맞을 배 (물이면 nullptr)
	bool Aim(ShipModel& Self, const FPVector3& CamPos, const FPVector3& CamDir, FPVector3& OutPoint, float* OutDist = nullptr, ShipModel** OutShip = nullptr);
	int Fire(ShipModel& Self, const FPVector3& CamPos, const FPVector3& CamDir);	//쏜 포 수 (0 · 1)
}
