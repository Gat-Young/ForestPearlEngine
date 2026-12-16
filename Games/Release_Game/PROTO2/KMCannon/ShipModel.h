#pragma once
#include "ForestPearlEngine/FPBuoyancyComponent.h"
#include "ForestPearlEngine/Object/Actor.h"
#include "ForestPearlEngine/Define/FPMath.h"
#include "API_KMCannon.h"
#include "CannonBall.h"		//ETeam
#include "ShipBurn.h"
#include "ShipRock.h"
#include "../Ship.h"		//FCameraPreset
#include <string>
#include <vector>

class FPSceneComponent;
class FPStaticMeshComponent;
class CannonFireFX;

//배 종류 하나 = Assets 폴더 이름 (id) 하나
//  Model/KM/<id>/Camera.json · Cannon_Muzzles.json, StaticMesh · Material · Texture/KM/<id>/
struct FShipType
{
	std::string Id;							//폴더 이름 (frigate, turtleship …)
	std::vector<std::string> MeshFiles;		//StaticMesh/KM/<id>/ 안 메쉬 json 파일 이름 (로더가 읽음)
	std::vector<std::string> MeshNames;		//그 안의 "Name" (컴포넌트가 이 이름으로 메쉬를 찾음)
	FPVector3 Offset;						//Ships.json "Offset" : 배 모델 기준 위치 보정 (엔진 축, Y 위). 메쉬 · 포구에 같이 더함
	std::string BowTexture;					//Ships.json "BowTexture" : 뱃머리 물결 텍스처 = TextureResource/ShipWake/<이름>.png (확장자 뺌). 없으면 ShipBowWaveFoam
	float BowWidth = 1.8f;					//Ships.json "BowWidth" : 뱃머리 판 폭 = 배 폭 × 이 값. 없으면 1.8
	float BowAhead = -0.03f;				//Ships.json "BowAhead" : 판 끝을 뱃머리보다 배 길이 × 이 값만큼 앞에 (음수 = 배 안쪽). 없으면 -0.03
	bool FoamSideOn = true;					//Ships.json "FoamSideOn" : 고물 양 옆 거품 조각을 낼지 (false = 가운데만). 없으면 true
	float FoamSide = 0.4f;					//Ships.json "FoamSide" : 양 옆 조각 자리 = 배 폭 × 이 값 (가운데에서). 작을수록 배에 가까움. 없으면 0.4
	float FoamSideBack = 0.0f;				//Ships.json "FoamSideBack" : 양 옆 조각을 고물 끝보다 배 길이 × 이 값만큼 뒤에 (음수 = 배 앞쪽으로). 없으면 0
	float FoamCenterBack = 0.0f;			//Ships.json "FoamCenterBack" : 가운데 조각을 고물 끝보다 배 길이 × 이 값만큼 뒤에 (음수 = 배 앞쪽으로). 없으면 0
};

//////////////////////////////////////////////////////////////////////////////
//
// 배 모델 : 레벨 JSON "class": "ShipModel". 배 종류(frigate, turtleship …)는 코드가 아니라 데이터(폴더)로 구분
//
//  - 배 목록 = Assets/Model/KM/Ships.json 의 "Ships" (순서 = 선택 순서, 처음 = 첫 줄)
//  - Initialize 에서 모든 종류의 메쉬를 미리 만들고 지금 종류만 보임 → SetShipType / NextShipType 로 바꿈
//  - 포구 · 카메라 위치도 종류마다 따로 (Cannon_Muzzles.json · Camera.json)
//
//  BeginPlay 에서 주인을 찾아 붙음 (레벨에 적은 월드 transform 유지)
//    이름이 "<EnemyShip 이름>_..." → 그 EnemyShip (적)   예) EnemyShip01_Frigate → EnemyShip01
//    아니면                        → Ship (플레이어)
//
//  ponytail: 배 종류 × 배 척수 만큼 메쉬 컴포넌트가 생김. 종류가 수십 개가 되면 바꿀 때 만드는 방식으로
//  ※ 특정 배만의 기능이 생기면 그때 자식 클래스를 만들고 Fire · FireAt 등을 덮어씀
//
class ShipModel : public FPActor
{
public:
	static const std::vector<FShipType>& GetShipTypes();	//Ships.json + 메쉬 폴더 (처음 한 번 읽음)

	struct Muzzle
	{
		FPVector3 Pos;			//배 모델 기준 위치 (엔진 축)
		FPQuaternion Rot;		//배 모델 기준 회전 (엔진 축), 앞 = 로컬 +Y
	};

protected:

	//종류 하나의 실제 데이터
	struct Variant
	{
		std::vector<FPStaticMeshComponent*> Meshes;
		std::vector<Muzzle> Muzzles;
		FPBuoyancyHull Hull{};
		bool HasBuoyancyPoints = false;
		float FireArc = 0.707f;					//FireAt : cos(반각). 포가 향한 방향 수로 정함 : 4방향 = cos 45°, 2방향 = cos 90°
		std::vector<FCameraPreset> Camera;		//플레이어일 때 Ship 에 넘김 (비면 Ship 기본값)
	};

	FPSceneComponent* Root = nullptr;
	std::vector<Variant> Variants;				//GetShipTypes() 와 같은 순서
	int Current = 0;							//지금 종류
	FPBoxSphereBounds HitBox{};					//지금 종류 충돌 상자 (모델 기준) : SelectVariant 에서 GetHullBounds 로 채움 (매 프레임 메쉬를 훑지 않게)
	bool bShown = true;
	FPVector3 Velocity = { 0, 0, 0 };			//수평 이동 속도 (m/s) : 프레임마다 위치가 바뀐 양 (Tick)
	FPVector3 LastPos = { 0, 0, 0 };
	bool bHasLastPos = false;

	ETeam MyTeam = ETeam::Player;				//붙은 주인으로 정해짐
	Ship* PlayerOwner = nullptr;				//플레이어 배일 때 주인 (종류 바꾸면 카메라 값 넘김)
	FPVector3 BaseRotation = { 0, 0, 0 };		//붙을 때 주인 기준 회전 (SetRoll 은 이 위에 롤만 더함)
	CannonFireFX* FireFX = nullptr;
	CannonBall* Balls = nullptr;

	ShipBurn Burn;		//맞은 자리에 붙는 불
	ShipRock Rock;		//근처 착수 파도 흔들림

	const Variant& Cur() const { return Variants[Current]; }
	static void LoadMuzzles(const std::string& Id, Variant& Out);	//Model/KM/<id>/Cannon_Muzzles.json → Out.Muzzles · Out.FireArc
	void LoadBuoyancyPoints();
	void SelectVariant(int Index);				//보이는 메쉬 바꾸기 + 플레이어면 카메라 값

public:
	virtual void Initialize() override;
	virtual void BeginPlay() override;
	virtual void Tick() override;				//붙은 불 뿜기

	//배 종류 : 플레이어(LShift + ← →) · 적(전투 데이터) 모두 이걸로
	bool SetShipType(const std::string& Id);	//없는 id = false (그대로)
	void NextShipType(int Dir);					//+1 다음 · -1 이전, 끝을 넘으면 반대 끝으로
	const std::string& GetShipType() const;
	const FShipType& GetCurrentType() const;	//지금 종류 (ShipWakeFX 가 BowTexture · BowWidth · BowAhead · FoamSideOn · FoamSide 를 씀)
	void SaveCameraPresets(const std::vector<FCameraPreset>& Presets);	//지금 종류의 카메라 위치표 교체 + Model/KM/<id>/Camera.json 덮어쓰기

	ETeam GetTeam() const { return MyTeam; }
	void SetShown(bool bInShown);
	void ClearDamage() { Burn.Clear(); Rock.Reset(); }	//맞은 불 · 흔들림 지움 (숨길 때 · 처음부터 하기)

	const FPBuoyancyPoints* GetBuoyancyPoints() const;
	const FPBuoyancyHull* GetBuoyancyHull() const;
	FPVector3 GetBuoyancyPivot() const;
	FPQuaternion GetSteeringRoll(float Degrees) const;
	void ApplyBuoyancyTilt(float Roll, float Pitch, const FPQuaternion& WaveTilt);

	bool IsShown() const { return bShown; }
	const FPVector3& GetVelocity() const { return Velocity; }	//수평 이동 속도 (m/s). 화면 중심 직선탄 예측 · 타겟자동이 씀

	//충돌 상자 : 지금 종류 메쉬를 합친 상자 (모델 기준). 배가 돌고 기울어도 같이 따라감
	bool HitTest(const FPVector3& WorldPoint, float Radius);	//반지름 Radius 공이 상자에 닿았나 (구로 먼저 거르고 상자로 확인)
	const FPBoxSphereBounds& GetHitBox() const { return HitBox; }
	FPBoxSphereBounds GetHullBounds() const;	//지금 종류 메쉬들을 합친 상자 (모델 기준, 모델 크기는 안 곱함). 물거품 크기 · 자리용
	void SetRoll(float Degrees, float Pitch = 0.0f);	//모델만 앞뒤 축(롤) · 좌우 축(피치)으로 기울임 (주인 · 카메라는 그대로)

	//쏜 개수 반환
	virtual int Fire(API_KMCannon::ESide Side);			//해당 뱃전 일제 사격
	virtual int FireAt(const FPVector3& Target);		//Target 쪽을 볼 수 있는 포만 (수평 ±반각 + 경계 겹침). 0 = 그쪽에 포 없음
	bool RayHit(const FPVector3& From, const FPVector3& Dir, float& OutT);	//광선 (Dir 정규화) 이 충돌 상자에 닿나. OutT = From 에서 거리 (m)
	//포구 : 사격 방식 (TargetFire · ScreenFire) 이 포를 골라 쏠 때 씀
	const std::vector<Muzzle>& GetMuzzles() const { static const std::vector<Muzzle> Empty; return Variants.empty() ? Empty : Cur().Muzzles; }	//지금 종류 포구 (모델 기준)
	void MuzzleWorld(const FTransform& Ship, const Muzzle& M, FPVector3& OutPos, FPVector3& OutDir) const;	//포구 월드 위치 · 방향
	void Shoot(const FPVector3& Pos, const FPVector3& Dir);	//포구 하나 : 이펙트 + 포탄
	void ShootInstant(const FPVector3& Pos, const FPVector3& Point, ShipModel* HitShip);	//포구 하나 : 이펙트 + Point 에 바로 맞음 (히트스캔, HitShip 없으면 물)
	bool NearestMuzzle(const FPVector3& P, const FPVector3* RayDir, FPVector3& OutPos);	//P 에 가장 가까운 포 (RayDir 있으면 P 에서 뻗은 시선에 가장 가까운 포)
	bool CanAim(const FTransform& Ship, const Muzzle& M, const FPVector3& Target, FPVector3& OutPos, FPVector3& OutDir) const;	//이 포가 Target 쪽을 보나 (수평 ±반각)
	void ChargeGlow(const FPVector3& MuzzlePos, float k);	//발포 예고 : 이 포 자리 선체 겉면이 빨개짐 (k = 0 → 1, 매 프레임)

	virtual void GetAimSides(const FPVector3& Target, bool& bLeft, bool& bRight);	//FireAt 하면 어느 뱃전이 쏘나 (안 쏘고 확인만, UI)

	void OnHit(const FPVector3& WorldPoint);		//포탄에 맞음 : 그 자리에 불 + 맞은 반대쪽으로 롤
	void OnSplash(const FPVector3& WorldPoint);		//근처 물에 포탄이 떨어짐 : 가까울수록 세게, 떨어진 반대쪽으로 흔들림
	void ApplyHitRock();							//파도 흔들림을 모델 회전에 덧씌움 (Ship · EnemyShip 이 UpdatePose 바로 뒤에 부름)

	FPVector3 ToLocal(const FPVector3& WorldPoint);	//월드 점 → 모델 기준 (모델 위치 · 회전을 뺌). x < 0 = 왼쪽, +z = 앞
	FPVector3 HullPoint(const FPVector3& WorldPoint);	//점 → 배 가운데로 수평으로 그은 선이 충돌 상자에 처음 닿는 점 (이미 상자 안이면 그대로)
};
