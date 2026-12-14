#pragma once
#include "ForestPearlEngine/Define/FPMath.h"

class ShipModel;

//화면 중심 모드 (Q 를 누르고 있거나 Tab 으로 고름)
//  시선이 처음 닿는 곳 (다른 팀 배 상자 · 수면) 이 직선 사거리 안이면 가장 가까운 포 1 문이 직선탄
//  배에 닿으면 그 배 속도 × 비행시간만큼 앞을 겨눔 → 포탄이 도착할 때 크로스헤어 밑이던 자리에 맞음
//  사거리 밖 · 닿는 곳 없음 = 포트리스 방식 (카메라 요 · 피치로 중력 있는 포탄)
//  Self = 쏘는 배, CamDir = 정규화된 시선
namespace ScreenFire
{
	//닿고 직선 사거리 안이면 true. OutPoint = 겨눌 점 (예측 포함), OutDist = 가장 가까운 포 → 겨눌 점 거리, OutLead = 움직이는 배라 앞을 겨눴나
	bool Aim(ShipModel& Self, const FPVector3& CamPos, const FPVector3& CamDir, FPVector3& OutPoint, float* OutDist = nullptr, bool* OutLead = nullptr);
	int Fire(ShipModel& Self, const FPVector3& CamPos, const FPVector3& CamDir);	//쏜 포 수 (0 · 1)
}
