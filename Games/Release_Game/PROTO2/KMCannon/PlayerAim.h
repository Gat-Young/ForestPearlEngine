#pragma once
#include "ForestPearlEngine/Define/FPMath.h"
#include <vector>

class Ship;
class ShipModel;
class FPSceneComponent;

// 조준을 시작할 때 카메라와 가장 가까운 방향을 고르고 방향별 오프셋을 기억한다.
class PlayerAim
{
public:
	void Reset();
	void SetAiming(bool bInAiming);
	void SetAimInput(const FPVector2& Value) { AimInput = Value; }
	void Init(Ship* InOwner, FPSceneComponent* Root);
	void Update(float dTime, const FPVector3& CamForward);	//Ship::Tick 에서 매 프레임
	bool IsAiming() const { return bAiming; }
	FPVector3 GetTarget() const;		//지금 고른 타겟의 월드 위치

private:
	static const int TARGET_COUNT = 4;	//앞 · 뒤 · 왼쪽 · 오른쪽

	int  PickByCamera(const FPVector3& CamForward) const;	//카메라가 보는 쪽에 가장 가까운 타겟
	void UpdateArc(const std::vector<ShipModel*>& Enemies);	// 조준 리본의 궤적과 색상 갱신
	void CollectEnemies(std::vector<ShipModel*>& Out) const;	//보이는 적 배 전부

	Ship* Owner = nullptr;
	class FPRibbonMeshComponent* AimRibbon = nullptr;
	FPVector3 Offsets[TARGET_COUNT];	//배 피벗 → 타겟 (월드 축, 수평). 놓았던 위치를 기억 = "이전 위치"
	int Active = 0;						//지금 고른 타겟 (조준 중엔 고정, 아니면 카메라 쪽)

	FPVector2 AimInput = {};
	bool bPickTarget = false;
	bool bAiming = false;
};
