#pragma once
#include "ForestPearlEngine/FPBuoyancyComponent.h"
#include "ForestPearlEngine/Object/Actor.h"
#include "ForestPearlEngine/Define/FPMath.h"
#include "API_KMCannon.h"
#include "CannonBall.h"		//ETeam
#include "ShipBurn.h"
#include "ShipRock.h"
#include "ShipModelSlot.h"
#include "../Ship.h"		//FCameraPreset
#include <string>
#include <vector>

class FPSceneComponent;
class FPStaticMeshComponent;
class FPWorld;
class CannonFireFX;

//포구 하나 (배 모델 기준)
struct FShipMuzzle
{
	FPVector3 Pos;			//배 모델 기준 위치 (엔진 축)
	FPQuaternion Rot;		//배 모델 기준 회전 (엔진 축), 앞 = 로컬 +Z
};

//부력 설정 (배 종류마다 ShipModel_<Id>.cpp 의 Build() 에 직접 적음). 기본값 = FPBuoyancyHull 의 기본값
struct FShipBuoyancy
{
	float MaxPitchDegrees = 20.0f;				//앞뒤 기울기 한계 (도)
	float MaxRollDegrees = 35.0f;				//좌우 기울기 한계 (도)
	float PointScale = 1.0f;					//부력 점 간격 배율
	float ReferenceDraft = 0.5f;				//정지 상태 흘수 (m)
	FPVector2 InertiaScale = { 1.0f, 1.0f };	//관성 배율 : x = 피치, y = 롤
	bool bCustomCenterOfMass = false;			//true 면 CenterOfMass 를 그대로 씀 (false = 부력 점 세 개의 평균 + 흘수 절반)
	FPVector3 CenterOfMass = { 0.0f, 0.0f, 0.0f };	//배 모델 기준 무게 중심
	//부력 삼각형 (모델 기준 · BaseRotation 0 · 선체 메쉬 전체 경계에서 구해 둔 값 : Front = (경계 중심 X, 바닥 Y, 최대 Z), BackLeft = (최소 X, 바닥 Y, 최소 Z), BackRight = (최대 X, 바닥 Y, 최소 Z)).
	//메쉬 경계를 매번 계산하지 않고 이 값을 쓰며, 주인에 붙일 때 정해진 Yaw 만 반영해 배 기준으로 바꿈
	FPVector3 Front = { 0.0f, 0.0f, 0.0f };
	FPVector3 BackLeft = { 0.0f, 0.0f, 0.0f };
	FPVector3 BackRight = { 0.0f, 0.0f, 0.0f };
	FPVector2 FrontOffset = { 0.0f, 0.0f };		//부력 점 위치 보정 (x = OffsetX, y = OffsetZ) : 앞
	FPVector2 BackLeftOffset = { 0.0f, 0.0f };	//뒤 왼쪽
	FPVector2 BackRightOffset = { 0.0f, 0.0f };	//뒤 오른쪽
};

//배 종류 하나 = Assets 폴더 이름 (id) 하나. 데이터는 전부 코드 (ShipModel_<Id>.cpp) 에서 등록
//  에셋 폴더 : Model · StaticMesh · Material · Texture · TextureResource / KM / <id>
struct FShipType
{
	std::string Id;							//폴더 이름 (frigate, turtleship …)
	std::string ClassName;					//이 종류의 ShipModel 자식 클래스 이름 (ShipModel_<Id>) : Ship 이 SpawnActor 로 만듦
	std::vector<std::string> MeshNames;		//메쉬 에셋 이름 "<id>_<파일 이름>" (컴포넌트가 이 이름으로 메쉬를 찾음). 에셋 로드는 GameProjectLoader.cpp
	std::vector<FCameraPreset> Camera;		//V+숫자 카메라 위치표 (비면 Ship 기본값)
	FPVector3 Offset;						//배 모델 기준 위치 보정 (엔진 축, Y 위). 메쉬 · 포구에 같이 더함
	std::string BowTexture = "ShipBowWaveFoam";	//뱃머리 물결 텍스처 = TextureResource/ShipWake/<이름>.png (확장자 뺌)
	float BowTipU = 0.18f;					//뱃머리 물결 텍스처의 앞 끝(뾰족한 끝 · 앞 가장자리) U 좌표 (0 = 텍스처 왼쪽 끝). BowWave 소켓 자리에 이 U 가 오도록 판을 놓음
	bool FoamSideOn = true;					//고물 양 옆 거품 조각을 낼지 (false = 가운데만)
	float FoamSide = 0.4f;					//양 옆 조각 자리 = 배 폭 × 이 값 (가운데에서). 작을수록 배에 가까움
	float FoamSideBack = 0.0f;				//양 옆 조각을 고물 끝보다 배 길이 × 이 값만큼 뒤에 (음수 = 배 앞쪽으로)
	float FoamCenterBack = 0.0f;			//가운데 조각을 고물 끝보다 배 길이 × 이 값만큼 뒤에 (음수 = 배 앞쪽으로)
	FShipBuoyancy Buoyancy;					//부력 설정 (자식 클래스의 Build() 에 하드 코딩)
};

//////////////////////////////////////////////////////////////////////////////
//
// 배 모델 : 배 종류(ID) 하나의 몸체. 종류마다 이 클래스를 상속한 Actor 를 만들어 관리 (ShipModel_Frigate …)
//
//  - 자식은 GetType() 하나만 만들면 됨 (ShipModel_<Id>.h / .cpp : 이름 목록 · 포구 · 카메라 · 뱃머리 값)
//  - 레벨에 놓지 않음 : 플레이어 Ship 은 ShipModelSlot 이 모든 종류를 BeginPlay 에서 SpawnActor 로 미리 만들어 RootComponent 에 붙여 두고
//    (종류를 바꿀 때는 새로 만들지 않고 SetShown 으로 메쉬 Active 만 켜고 끔), 적 EnemyShip_<Id> 는 자기 종류 하나만 만들어 붙임
//  - 메쉬 · 포구 · 카메라는 자기 종류 것만 들고 있음
//  - 클래스 등록 · 에셋 로드는 GameProjectLoader.cpp
//
//  ※ 특정 배만의 기능이 생기면 그 ID 의 자식 클래스에서 Fire · FireAt 등을 덮어씀
//
class ShipModel : public FPActor
{
public:
	//배 종류 등록 (GameProjectLoader.cpp) : 등록 순서 = 선택 순서
	static void RegisterType(const FShipType& Type);
	static const std::vector<const FShipType*>& GetShipTypes();
	static int TypeOrder(const std::string& Id);			//등록 순서 (없으면 -1)
	static void GetAll(FPWorld* World, std::vector<ShipModel*>& Out);	//레벨의 모든 ShipModel 자식 (플레이어 · 적 · 안 고른 종류 모두)

	using Muzzle = FShipMuzzle;

protected:

	FPSceneComponent* Root = nullptr;
	std::vector<FPStaticMeshComponent*> Meshes;
	std::vector<Muzzle> Muzzles;				//선체 소켓과 MuzzlePoint를 합성한 모델 기준 위치 및 회전
	FPBuoyancyHull Hull{};
	bool bHasBuoyancyPoints = false;
	std::string PivotMeshName;							//"BuoyancyPivot" 소켓을 가진 선체 StaticMesh 에셋 이름 (StaticMesh JSON 의 Sockets)
	FPStaticMeshComponent* BowWaveMesh = nullptr;		//"BowWave" 소켓을 가진 선체 메쉬
	FPVector3 BuoyancyPivot = { 0.0f, 0.0f, 0.0f };		//부력 기준점 (주인 기준) : Setup 때 "BuoyancyPivot" 소켓에서 한 번 구함
	std::vector<FCameraPreset> Camera;			//이 종류의 카메라 위치표 (GetType().Camera 에서 시작, SaveCameraPresets 로 바꾼 값이 있으면 그것). Setup 때 Ship 에 넘김 (비면 Ship 기본값)
	float FireArc = 0.707f;						//FireAt : cos(반각). 포가 향한 방향 수로 정함 : 4방향 = cos 45°, 2방향 = cos 90°
	FPBoxSphereBounds HitBox{};					//충돌 상자 (모델 기준) : Select 에서 GetHullBounds 로 채움 (매 프레임 메쉬를 훑지 않게)
	bool bShown = false;						//보이나 (주인이 정함 : ShipModelSlot::SetShown · Setup)
	FPVector3 Velocity = { 0, 0, 0 };			//수평 이동 속도 (m/s) : 프레임마다 위치가 바뀐 양 (Tick)
	FPVector3 LastPos = { 0, 0, 0 };
	bool bHasLastPos = false;

	ETeam MyTeam = ETeam::Player;				//붙은 주인으로 정해짐
	Ship* PlayerOwner = nullptr;				//플레이어 배일 때 주인 (종류 바꾸면 카메라 값 넘김)
	FPVector3 BaseRotation = { 0, 0, 0 };		//붙을 때 주인 기준 회전 (SetRoll 은 이 위에 롤만 더함)
	FPVector3 BaseLocation = { 0, 0, 0 };		//붙을 때 주인 기준 자리 (SetDepthOffset 이 이 아래로 내림)
	CannonFireFX* FireFX = nullptr;
	CannonBall* Balls = nullptr;

	ShipBurn Burn;		//맞은 자리에 붙는 불
	ShipRock Rock;		//근처 착수 파도 흔들림

	static float CalcFireArc(const std::vector<Muzzle>& Muzzles, const std::string& Id);	//포가 향한 방향 수로 FireAt 각도 (cos 반각) 계산
	void AttachCannons(FPStaticMeshComponent* HullMesh, const std::string& MeshName);
	void LoadBuoyancyPoints();
	void RefreshMeshes();						//메쉬 보임 = bShown

public:
	virtual const FShipType& GetType() const = 0;	//이 배 종류의 데이터 (자식이 돌려줌)

	virtual void Initialize() override;
	virtual void BeginPlay() override;
	virtual void Tick() override;				//붙은 불 뿜기

	const std::string& GetShipType() const { return GetType().Id; }
	const FShipType& GetCurrentType() const { return GetType(); }	//ShipWakeFX 가 BowTexture · BowTipU · FoamSideOn · FoamSide 를 씀
	void SaveCameraPresets(const std::vector<FCameraPreset>& Presets);	//이 종류의 카메라 위치표 교체 + 콘솔에 ShipModel_<Id>.cpp 에 붙여넣을 코드 출력 (파일은 안 씀)

	//주인에게 붙임 (ShipModelSlot 이 SpawnActor 직후에 부름) : 주인 RootComponent 에 붙고 · 충돌 상자 · 부력 준비 (처음엔 숨김)
	//  Player = 플레이어 배 주인 (nullptr = 적 EnemyShip 자식). Location · Yaw = 주인 기준 자리 · 앞 방향(도)
	void Setup(FPActor* Owner, Ship* Player, const FPVector3& Location, float Yaw);
	const std::vector<FCameraPreset>& GetCamera() const { return Camera; }	//이 종류의 카메라 위치표 (ShipModelSlot 이 고를 때 Ship 에 넘김)

	ETeam GetTeam() const { return MyTeam; }
	void SetShown(bool bInShown);
	void ClearDamage() { Burn.Clear(); Rock.Reset(); }	//맞은 불 · 흔들림 지움 (숨길 때 · 처음부터 하기)

	const FPBuoyancyPoints* GetBuoyancyPoints() const;
	const FPBuoyancyHull* GetBuoyancyHull() const;
	FPVector3 GetBuoyancyPivot() const;
	bool GetBowWaveSocket(FTransform& OutWorld) const;	//"BowWave" 소켓의 월드 Transform (위치 = 뱃머리 물결이 생기는 자리, 회전의 로컬 +Z = 뱃머리가 향하는 방향). 소켓이 없으면 false
	FPQuaternion GetSteeringRoll(float Degrees) const;
	void ApplyBuoyancyTilt(float Roll, float Pitch, const FPQuaternion& WaveTilt);

	bool IsShown() const { return bShown; }
	const FPVector3& GetVelocity() const { return Velocity; }	//수평 이동 속도 (m/s). 화면 중심 직선탄 예측 · 타겟자동이 씀

	//충돌 상자 : 이 종류 메쉬를 합친 상자 (모델 기준). 배가 돌고 기울어도 같이 따라감
	bool HitTest(const FPVector3& WorldPoint, float Radius);	//반지름 Radius 공이 상자에 닿았나 (구로 먼저 거르고 상자로 확인)
	const FPBoxSphereBounds& GetHitBox() const { return HitBox; }
	FPBoxSphereBounds GetHullBounds() const;	//이 종류 메쉬들을 합친 상자 (모델 기준, 모델 크기는 안 곱함). 물거품 크기 · 자리용
	void SetRoll(float Degrees, float Pitch = 0.0f);	//모델만 앞뒤 축(롤) · 좌우 축(피치)으로 기울임 (주인 · 카메라는 그대로)

	//쏜 개수 반환
	virtual int Fire(API_KMCannon::ESide Side);			//해당 뱃전 일제 사격
	virtual int FireAt(const FPVector3& Target);		//Target 쪽을 볼 수 있는 포만 (수평 ±반각 + 경계 겹침). 0 = 그쪽에 포 없음
	bool RayHit(const FPVector3& From, const FPVector3& Dir, float& OutT);	//광선 (Dir 정규화) 이 충돌 상자에 닿나. OutT = From 에서 거리 (m)
	//포구 : 사격 방식 (TargetFire · ScreenFire) 이 포를 골라 쏠 때 씀
	const std::vector<Muzzle>& GetMuzzles() const { return Muzzles; }	//포구 (모델 기준)
	void MuzzleWorld(const FTransform& Ship, const Muzzle& M, FPVector3& OutPos, FPVector3& OutDir) const;	//포구 월드 위치 · 방향
	void Shoot(const FPVector3& Pos, const FPVector3& Dir);	//포구 하나 : 이펙트 + 포탄
	void ShootInstant(const FPVector3& Pos, const FPVector3& Point, ShipModel* HitShip);	//포구 하나 : 이펙트 + Point 에 바로 맞음 (히트스캔, HitShip 없으면 물)
	bool NearestMuzzle(const FPVector3& P, const FPVector3* RayDir, FPVector3& OutPos);	//P 에 가장 가까운 포 (RayDir 있으면 P 에서 뻗은 시선에 가장 가까운 포)
	bool CanAim(const FTransform& Ship, const Muzzle& M, const FPVector3& Target, FPVector3& OutPos, FPVector3& OutDir) const;	//이 포가 Target 쪽을 보나 (수평 ±반각)
	void ChargeGlow(const FPVector3& MuzzlePos, float k);	//발포 예고 : 이 포 자리 선체 겉면이 빨개짐 (k = 0 → 1, 매 프레임)

	virtual void GetAimSides(const FPVector3& Target, bool& bLeft, bool& bRight);	//FireAt 하면 어느 뱃전이 쏘나 (안 쏘고 확인만, UI)

	void SetDepthOffset(float Depth);				//모델만 주인 기준 아래로 Depth (m) 내림 (가라앉는 연출. 주인 · 부력은 그대로). 0 = 원래 자리
	void SinkSmoke(const FPVector3& Local, float DeltaTime, float K, float WaterY);	//모델 기준 Local 자리에서 침몰 연기 (매 프레임). 그 자리가 수면 (WaterY) 아래면 안 뿜음
	void OnHit(const FPVector3& WorldPoint);		//포탄에 맞음 : 그 자리에 불 + 맞은 반대쪽으로 롤
	void OnSplash(const FPVector3& WorldPoint);		//근처 물에 포탄이 떨어짐 : 가까울수록 세게, 떨어진 반대쪽으로 흔들림
	void ApplyHitRock();							//파도 흔들림을 모델 회전에 덧씌움 (Ship · EnemyShip 이 UpdatePose 바로 뒤에 부름)

	FPVector3 ToLocal(const FPVector3& WorldPoint);	//월드 점 → 모델 기준 (모델 위치 · 회전을 뺌). x < 0 = 왼쪽, +z = 앞
	FPVector3 HullPoint(const FPVector3& WorldPoint);	//점 → 배 가운데로 수평으로 그은 선이 충돌 상자에 처음 닿는 점 (이미 상자 안이면 그대로)
};
