#pragma once
#include "ForestPearlEngine/Object/Actor.h"

class FPStaticMeshComponent;
class FPAudioComponent;
class FPTextComponent;

// 좌우로 움직이며 Space로 발사하는 Cannon
//  - x : -10 에서 시작, 좌우 방향키로 x축 이동
//  - 발사 방향은 Cannon이 원점(x=0) 기준 어느 쪽에 있는지에 따라 결정되고,
//    원점을 지나는 순간(= x의 부호가 바뀌는 순간) 자동으로 반대가 된다
//  - Fire() 호출 시 Cannon1 / Cannon2 중 하나를 랜덤 재생하고, 발사 방향을 따라
//    날아가는 가상의 발사체 위치에서 Cannon_Whoosh를 재생해 지나가는 소리를 낸다
class ACannon : public FPActor
{
	private:
			FPStaticMeshComponent* CannonMesh = nullptr;
			FPAudioComponent* FireAudio = nullptr;
			FPAudioComponent* WhooshAudio = nullptr;
			FPTextComponent* PositionText = nullptr;

			bool bAlwaysShowText = true;

			float MoveSpeed = 15.0f;
			float MoveRangeMin = -20.0f;
			float MoveRangeMax = 20.0f;

			//발사체(Whoosh) 이동 상태
			bool bWhooshActive = false;
			float WhooshX = 0.0f;
			float WhooshDirection = 1.0f;
			float WhooshSpeed = 40.0f;
			float WhooshMaxDistance = 40.0f;
			float WhooshStartX = 0.0f;

	public:
			ACannon() = default;

			virtual void Initialize() override;
			virtual void BeginPlay() override;
			virtual void Tick() override;

			//좌우 방향키 : Axis < 0 좌측, Axis > 0 우측
			void Move(float Axis);

			//Space : Cannon1/Cannon2 랜덤 재생 + Whoosh 발사체 시작
			void Fire();

	private:
			//현재 x 위치 기준 발사 방향 (x >= 0 이면 음의 방향, x < 0 이면 양의 방향으로 원점을 가로질러 발사)
			float CalculateFireDirection(float CurrentX) const;
};
