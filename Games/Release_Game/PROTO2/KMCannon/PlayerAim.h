#pragma once
#include "ForestPearlEngine/Define/FPMath.h"
#include <vector>

class Ship;
class ShipModel;
class FPSceneComponent;

// 조준을 시작할 때 카메라와 가장 가까운 면(앞 · 뒤 · 왼쪽 · 오른쪽)을 고른다.
// 목표는 고른 면 방향의 수면 위에 있고, 조준 중 R-Stick 위아래로 목표까지의 거리(= 발사 각도)만 바꾼다. 카메라는 Ship 이 그 면 쪽으로 돌려줌
class PlayerAim
{
public:
	void Reset();
	void SetAiming(bool bInAiming);
	void SetAimInput(const FPVector2& Value) { AimInput = Value; }
	void Init(Ship* InOwner, FPSceneComponent* Root);
	void PickFace(const FPVector3& CamForward);	//조준을 시작한 첫 프레임에 한 번 : 카메라가 보는 쪽에 가장 가까운 면을 고름 (이미 골랐으면 아무것도 안 함)
	void Update(float dTime);		//Ship::Tick 에서 매 프레임
	bool IsAiming() const { return bAiming; }
	FPVector3 GetTarget() const;		//지금 고른 타겟의 월드 위치
	bool IsFrontFace() const { return Active == 0; }	//앞쪽 면을 골랐는지 (Ship 이 충각 카메라 위치로 보냄)
	float GetFaceYaw() const;			//고른 면이 향하는 방향 (배 정면 기준 각도, 도 : 앞 0 · 오른쪽 90 · 뒤 180 · 왼쪽 -90)
	float GetDistanceRatio() const;		//목표 거리가 최소 ~ 최대 사이 어디쯤인지 (0 ~ 1). 카메라의 위아래 각도에 반영

private:
	static const int TARGET_COUNT = 4;	//앞 · 뒤 · 왼쪽 · 오른쪽

	FPVector3 GetFaceDirection() const;	//고른 면이 향하는 월드 방향 (수평, 단위 길이). 배가 돌면 같이 돎
	void UpdateArc(const std::vector<ShipModel*>& Enemies);	// 조준 리본의 궤적과 색상 갱신
	void CollectEnemies(std::vector<ShipModel*>& Out) const;	//보이는 적 배 전부

	Ship* Owner = nullptr;
	class FPRibbonMeshComponent* AimRibbon = nullptr;
	float Distances[TARGET_COUNT];		//면마다 배 피벗 → 타겟 수평 거리 (m). 놓았던 값을 기억 = "이전 위치"
	float DistanceLimit = 100.0f;		//거리 최댓값 : 지금 배 포들이 닿는 거리 (Update 에서 갱신)
	int Active = 0;						//지금 고른 면 (0 앞 · 1 뒤 · 2 왼쪽 · 3 오른쪽) : 조준 중엔 고정

	FPVector2 AimInput = {};
	bool bPickTarget = false;
	bool bAiming = false;
};
