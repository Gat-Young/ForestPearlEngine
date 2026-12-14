#pragma once
#include "ForestPearlEngine/Object/Actor.h"

struct FInputValue;
class FPDecalComponent;

// 방향키로 바닥 Plane 위를 이동시켜 볼 수 있는 Screen Space Decal 테스트용 Actor
class ADecal : public FPActor
{
	private:
		FPDecalComponent* DecalComponent;

		// 바닥 Plane을 벗어나지 않도록 이동 범위를 제한 (Plane_StaticMesh의 Scale 기준)
		float MoveLimit = 90.0f;

	public:
		ADecal() = default;
		virtual void Initialize() override;
		virtual void BeginPlay() override;
		virtual void Tick() override;

		// 방향키(←↑→↓) 입력을 받아 바닥 평면(X-Z) 위에서 Decal을 이동
		void Move(FInputValue Value);
};
