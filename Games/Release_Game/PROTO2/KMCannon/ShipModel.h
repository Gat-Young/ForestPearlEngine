#pragma once
#include "ForestPearlEngine/Object/Actor.h"
#include "ForestPearlEngine/Define/FPMath.h"
#include "API_KMCannon.h"
#include "CannonBall.h"		//ETeam
#include <vector>

class FPStaticMeshComponent;

//////////////////////////////////////////////////////////////////////////////
//
// 배 모델 공통 부모 (Frigate, 나중의 다른 배) : 주인(Ship / EnemyShip) 이 모델 종류를 몰라도 시킬 수 있게
//
//  BeginPlay 에서 주인을 찾아 붙음 (레벨에 적은 월드 transform 유지)
//    이름이 "<EnemyShip 이름>_..." → 그 EnemyShip (적)   예) EnemyShip01_Frigate → EnemyShip01
//    아니면                        → Ship (플레이어)
//
//  ※ 자식 BeginPlay 맨 앞에서 __super::BeginPlay()
//  ※ 자식은 Initialize 에서 메쉬를 Meshes 에 넣음 → SetShown 이 켜고 끔
//
class ShipModel : public FPActor
{
protected:
	ETeam MyTeam = ETeam::Player;					//붙은 주인으로 정해짐
	std::vector<FPStaticMeshComponent*> Meshes;
	FPVector3 BaseRotation = { 0, 0, 0 };			//붙을 때 주인 기준 회전 (SetRoll 은 이 위에 롤만 더함)

public:
	virtual void BeginPlay() override;

	ETeam GetTeam() const { return MyTeam; }
	void SetShown(bool bShown);
	void SetRoll(float Degrees);					//모델만 앞뒤 축으로 기울임 (주인 · 카메라는 그대로)

	//모델마다 다름 : 쏜 개수 반환
	virtual int Fire(API_KMCannon::ESide Side, bool bLight = true) = 0;		//해당 뱃전 일제 사격
	virtual int FireAt(const FPVector3& Target, bool bLight = false) = 0;	//Target 쪽을 볼 수 있는 포만. 0 = 그쪽에 포 없음
	virtual void GetAimSides(const FPVector3& Target, bool& bLeft, bool& bRight) = 0;	//FireAt 하면 어느 뱃전이 쏘나 (안 쏘고 확인만, UI)

	FPVector3 ToLocal(const FPVector3& WorldPoint);	//월드 점 → 모델 기준 (모델 위치 · 회전을 뺌). x < 0 = 왼쪽, +z = 앞
};
