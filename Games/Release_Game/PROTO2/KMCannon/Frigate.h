#pragma once
#include "ForestPearlEngine/Object/Actor.h"
#include "ForestPearlEngine/Define/FPMath.h"
#include "ShipModel.h"		//공통 부모 : 주인에 붙기 · 팀 · 보이기 (API_KMCannon · ETeam 도 여기서)
#include <vector>

class FPSceneComponent;
class FPStaticMeshComponent;
class CannonFireFX;
class CannonBall;

//////////////////////////////////////////////////////////////////////////////
//
// 배 모델 (frigate.fbx) : 노드 41개 = StaticMesh 41개 (Object_2 ~ Object_42) 를 한 루트에 붙여 그림
//
//  - 위치 · 회전 · 크기는 레벨 JSON 의 transform (다시 빌드 안 해도 됨)
//  - BeginPlay 에서 주인에 붙음 (ShipModel) : 이름 "EnemyShip01_..." → 그 EnemyShip, 아니면 Ship → 주인이 움직이면 같이 감
//  - 포구 34개 : Assets/Model/KM/frigate/Cannon_Muzzles.json (Blender 에서 내보낸 값) 을 읽어 "배 모델 기준" 으로 저장
//    소켓(컴포넌트) 없이, 쏠 때마다 배의 지금 월드 transform 을 곱해 월드 위치 · 방향을 구함 → 배가 움직여도 따라감
//
class Frigate : public ShipModel
{
	public:
		static constexpr int MESH_FIRST = 2, MESH_LAST = 42;	//Object_2_StaticMesh ~ Object_42_StaticMesh
		static constexpr int IMAGE_COUNT = 64;				//Image_0 ~ Image_63

	private:
		struct Muzzle
		{
			FPVector3 Pos;			//배 모델 기준 위치 (엔진 축)
			FPQuaternion Rot;		//배 모델 기준 회전 (엔진 축), 앞 = 로컬 +Y
		};

		FPSceneComponent* Root = nullptr;
		std::vector<Muzzle> Muzzles;
		float FireArc = 0.707f;		//FireAt : cos(반각). 포가 향한 방향 수로 정함 (LoadMuzzles) : 4방향 = cos 45°, 2방향 = cos 90°
		CannonFireFX* FireFX = nullptr;
		CannonBall* Balls = nullptr;

		void LoadMuzzles();
		void MuzzleWorld(const FTransform& Ship, const Muzzle& M, FPVector3& OutPos, FPVector3& OutDir) const;	//포구 월드 위치 · 방향
		void Shoot(const FPVector3& Pos, const FPVector3& Dir, bool bLight);	//포구 하나 : 이펙트 + 포탄
		bool CanAim(const FTransform& Ship, const Muzzle& M, const FPVector3& Target, FPVector3& OutPos, FPVector3& OutDir) const;	//이 포가 Target 쪽을 보나 (수평 ±반각)

	public:
		virtual void Initialize() override;
		virtual void BeginPlay() override;

		int Fire(API_KMCannon::ESide Side, bool bLight = true) override;	//해당 뱃전 포구에서 발사 (이펙트 + 포탄, bLight = 포구마다 빛), 쏜 개수 반환
		int FireAt(const FPVector3& Target, bool bLight = false) override;	//Target 쪽을 볼 수 있는 포만 발사 (수평 ±반각 + 경계 겹침, FireArc), 쏜 개수 반환. 0 = 그쪽에 포 없음
		void GetAimSides(const FPVector3& Target, bool& bLeft, bool& bRight) override;
};
