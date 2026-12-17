#pragma once
#include "ForestPearlEngine/Define/FPMath.h"
#include <vector>

class Ship;
class ShipModel;
class FPStaticMeshComponent;
class FPSceneComponent;
class FPMaterialInterface;

// 조준을 시작할 때 카메라와 가장 가까운 방향을 고르고 방향별 오프셋을 기억한다.
class PlayerAim
{
public:
	void Reset();
	void SetAiming(bool bInAiming);
	void SetAimInput(const FPVector2& Value) { AimInput = Value; }
	void Init(Ship* InOwner, FPSceneComponent* Root);	//Ship::Initialize : 타겟 구슬 4개를 Root 자식으로 만들기
	void Update(float dTime, const FPVector3& CamForward);	//Ship::Tick 에서 매 프레임
	bool IsAiming() const { return bAiming; }
	FPVector3 GetTarget() const;		//지금 고른 타겟의 월드 위치

private:
	static const int TARGET_COUNT = 4;	//앞 · 뒤 · 왼쪽 · 오른쪽

	int  PickByCamera(const FPVector3& CamForward) const;	//카메라가 보는 쪽에 가장 가까운 타겟
	void UpdateArc(const std::vector<ShipModel*>& Enemies);	//포물선 점선 : 배 피벗 → 고른 타겟. 적 배 상자 안 점은 진하게
	void Place(FPStaticMeshComponent* Mesh, const FPVector3& World, float Size);	//월드 위치 · 크기로 놓기 (배 회전 안 따라감)
	void CollectEnemies(std::vector<ShipModel*>& Out) const;	//보이는 적 배 전부
	bool IsOnEnemy(const FPVector3& World, float Radius, const std::vector<ShipModel*>& Enemies) const;	//구슬이 적 배 상자와 겹치나 (위에서 본 겹침)
	void SetMarkColor(int Index, int Color);	//MARK_COLORS 의 몇 번째 색 (바뀔 때만 머티리얼에 넣음)

	Ship* Owner = nullptr;
	FPStaticMeshComponent* Marks[TARGET_COUNT] = {};
	static const int ARC_DOTS = 30;		//포물선 점 개수
	FPStaticMeshComponent* ArcDots[ARC_DOTS] = {};
	FPMaterialInterface* ArcLight = nullptr;	//보통 점 (AimMarkMaterial, 점 전부가 같이 씀)
	FPMaterialInterface* ArcDark = nullptr;		//적 배 상자 안 점 (진하게)
	FPMaterialInterface* Mats[TARGET_COUNT] = {};	//구슬마다 따로 만든 AimMarkMaterial
	int MarkColor[TARGET_COUNT] = { -1, -1, -1, -1 };	//지금 넣어 둔 색 번호 (-1 = 아직 안 넣음)
	FPVector3 Offsets[TARGET_COUNT];	//배 피벗 → 타겟 (월드 축, 수평). 놓았던 위치를 기억 = "이전 위치"
	int Active = 0;						//지금 고른 타겟 (조준 중엔 고정, 아니면 카메라 쪽)

	FPVector2 AimInput = {};
	bool bPickTarget = false;
	bool bAiming = false;
};
