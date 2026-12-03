#pragma once
#include "ForestPearlEngine/Object/Actor.h"
#include "ForestPearlEngine/Define/FPMath.h"
#include "API_KMCannon.h"
#include "CannonBall.h"		//ETeam
#include "EnemyAI.h"		//EnemyAI.h 는 Frigate 를 앞선 선언만 → 서로 include 꼬이지 않음
#include <memory>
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
//  - 레벨에 Ship(조종하는 폰) 이 있으면 BeginPlay 에서 거기에 붙음 → 배를 움직이면 같이 감
//  - 포구 34개 : Assets/Model/KM/frigate/Cannon_Muzzles.json (Blender 에서 내보낸 값) 을 읽어 "배 모델 기준" 으로 저장
//    소켓(컴포넌트) 없이, 쏠 때마다 배의 지금 월드 transform 을 곱해 월드 위치 · 방향을 구함 → 배가 움직여도 따라감
//
class Frigate : public FPActor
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
		std::vector<FPStaticMeshComponent*> Meshes;
		std::vector<Muzzle> Muzzles;
		CannonFireFX* FireFX = nullptr;
		CannonBall* Balls = nullptr;
		ETeam MyTeam = ETeam::Player;	//플레이어 · 적 모두 이 클래스 : 레벨 JSON 이름이 "Enemy" 로 시작하면 Enemy (BeginPlay)

		std::unique_ptr<EnemyAI> AI;	//적 배만 가짐 (플레이어 배 = nullptr) : 언제 · 누구를 쏠지는 AI 가, 쏘기는 이 배가

		void LoadMuzzles();
		void MuzzleWorld(const FTransform& Ship, const Muzzle& M, FPVector3& OutPos, FPVector3& OutDir) const;	//포구 월드 위치 · 방향
		void Shoot(const FPVector3& Pos, const FPVector3& Dir, bool bLight);	//포구 하나 : 이펙트 + 포탄

	public:
		virtual void Initialize() override;
		virtual void BeginPlay() override;
		virtual void Tick() override;

		ETeam GetTeam() const { return MyTeam; }
		int Fire(API_KMCannon::ESide Side, bool bLight = true);	//해당 뱃전 포구에서 발사 (이펙트 + 포탄, bLight = 포구마다 빛), 쏜 개수 반환
		int FireAt(const FPVector3& Target, bool bLight = false);	//Target 쪽을 볼 수 있는 포만 발사 (수평 ±FIRE_ARC), 쏜 개수 반환. 0 = 그쪽에 포 없음
};
