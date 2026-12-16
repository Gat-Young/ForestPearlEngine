#pragma once
#include "ForestPearlEngine/Define/FPMath.h"

class FPSceneComponent;

//근처 물에 포탄이 떨어지거나 직접 맞으면 그쪽으로 배가 기울었다 천천히 돌아옴
//  부력이 정한 모델 회전 위에 모양으로만 덧씌움 (부력 계산에는 안 들어감)
//  ShipModel 이 멤버로 들고 OnSplash · OnHit 에서 같은 이름으로, ApplyHitRock 에서 Apply, 숨길 때 Reset
class ShipRock
{
public:
	//Local = 떨어진 자리 (모델 기준), HitBox = 충돌 상자 (모델 기준), Now = 게임 TotalTime
	void OnSplash(const FPVector3& Local, const FPBoxSphereBounds& HitBox, float Now);	//떨어진 쪽으로 (가까울수록 세게)
	void OnHit(const FPVector3& Local, const FPBoxSphereBounds& HitBox, float Now);		//롤 = 맞은 반대쪽으로 밀림, 피치 = 맞은 쪽으로
	//Root = 모델 루트 (부력이 이번 프레임 회전을 넣은 뒤), BaseRotation = 붙을 때 주인 기준 회전
	void Apply(FPSceneComponent* Root, const FPVector3& BaseRotation, float Now);
	void Reset() { HitTime = -1000.0f; }

private:
	void Start(const FPVector3& Local, const FPBoxSphereBounds& HitBox, float Now, float Strength, float RollSign);	//Local 쪽으로 기울기 시작 (RollSign -1 = 롤만 반대로)
	float HitTime = -1000.0f;				//흔들림 시작 시각 (게임 TotalTime)
	float HitRoll = 0.0f, HitPitch = 0.0f;	//끝까지 기울 각도 (도)
};
