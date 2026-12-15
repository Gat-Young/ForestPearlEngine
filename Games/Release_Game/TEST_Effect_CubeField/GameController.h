#pragma once
#include "ForestPearlEngine/FPAController.h"

struct FInputValue;
class CannonFireFX;

class GameController : public FPAController
{
	private :
		// true면 합쳐진 Mesh(ACubeFieldMesh) 표시, false면 169개의 개별 Cube 표시
		bool bCubeFieldMerged = false;

		// F2로 토글 : true면 Tick에서 초당 1번씩 169개 전부 자동 발사
		bool bAutoFire = false;
		float AutoFireTimer = 0.0f;
		static constexpr float AutoFireInterval = 1.0f;	// 초당 1번 = 1초 간격

		// F3로 토글 : true면 바닥의 PlanarReflection(AReflectionFloor) On
		bool bReflectionOn = false;

		// 레벨에 한 개 놓인 발사 이펙트 액터 (연기 · 총구 섬광 · 점광원) : BeginPlay에서 찾아 캐시
		CannonFireFX* FireFX = nullptr;

	public :
		virtual void Initialize() override;
		virtual void BeginPlay() override;
		virtual void Tick() override;

		void ToggleCubeFieldMesh(FInputValue Value);

		// 스페이스바 : 169개 Cube 전부에서 위쪽으로 PROTO2 발사 이펙트 한 번
		void FireEffect(FInputValue Value);

		// F2 : 초당 1번 자동 발사 토글
		void ToggleAutoFire(FInputValue Value);

		// F3 : 바닥 PlanarReflection On/Off 토글
		void ToggleReflection(FInputValue Value);

		// 169개 Cube 전부의 위치에서 위쪽(Dir = +Y)으로 발사 이펙트 한 번씩
		void FireEffectOnAllCubes();
};
