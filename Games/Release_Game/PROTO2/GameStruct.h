#pragma once
#include "ForestPearlEngine/Define/FPMath.h"
#include <string>
#include <vector>

//GameProject 공용 구조체 모음 (데이터 정의만 둠. Ship · ShipModel · EnemyShip 같은 Actor 클래스 헤더는 Include 하지 않음)
//특정 클래스 안에서만 쓰는 구조체는 그 클래스에 두고, 여기에는 여러 클래스가 함께 쓰는 것만 둠

struct FBattleAreaConfig
{
	FPVector2 CenterXZ = { 0.0f, 0.0f };
	float HalfExtent = 1500.0f;		//작전 구역 경계 (3000 x 3000m 맵의 절반). 이 안쪽은 경고 없음
	float WarningStart = 1600.0f;	//경고 시작 거리 : 경계를 100m 넘은 곳부터 "작전 구역을 벗어났습니다"
	float DefeatExtent = 2000.0f;	//이 거리에 닿으면 패배
};

//////////////////////////////////////////////////////////////////////////////
// 카메라
//////////////////////////////////////////////////////////////////////////////

// 카메라 위치 하나 : V + 숫자 로 고름 (모드마다 따로)
struct FCameraPreset
{
	float ArmLength;	// 스프링암 길이
	FPVector3 Pivot;	// 회전 중심 (CameraPivot 상대 위치 = 배 기준)
	FPVector3 Rotation;	// 스프링암 상대 회전 (x = 위아래 기울기). 화살표 회전 위에 더해짐
};

//////////////////////////////////////////////////////////////////////////////
// 배 (ShipModel · Ship · EnemyShip 이 공용으로 씀)
//////////////////////////////////////////////////////////////////////////////

//포구 하나 (배 모델 기준)
enum class EShipHitFace { Unknown, Front, Rear, Left, Right, Top, Bottom };

struct FShipHitResult
{
	FPVector3 Position;
	EShipHitFace Face = EShipHitFace::Unknown;
	float HitT = 1;
};

// 모든 배 · 모든 방향 포의 최대 사격 사거리 (m)
// 실제로 닿는 거리는 이 값과 포탄 속도(ProjectileSpeed)로 정해지는 물리 사거리(약 V²/G) 중 더 짧은 쪽임
constexpr float ShipMaxFireRange = 200.0f;

// 플레이어를 포함한 모든 배의 최대 체력 (선박 종류와 무관하게 같음)
constexpr float ShipMaxHealth = 1000.0f;

// 모든 배 · 모든 방향 포의 포탄 속도 (m/s)
// 45° 로 쐈을 때 물리 사거리 = V²/G (G = 9.8) 이므로, 최대 사거리(200m)에 닿으려면 V >= 약 44.3 이 필요함 (45 → 약 207m : 여유가 거의 없음)
// 사거리 끝(수평 · 포구 높이가 같을 때)은 거의 45° 고각으로만 닿고, 포구가 수면보다 높으면 조금 더 멀리, 낮으면 덜 닿음
// 포탄은 10초(CannonBall.cpp 의 LIFE) 뒤에 회수되는데, 45 m/s 로 45° 로 쏜 포탄의 비행 시간은 약 6.5초라 안에 들어옴
constexpr float ShipProjectileSpeed = 45.0f;

struct FShipCannonConfig
{
	float Damage = 10.0f;
	float MaxRange = ShipMaxFireRange;
	float ProjectileSpeed = ShipProjectileSpeed;
	float Cooldown = 5.0f;
};

struct FShipCannonSettings
{
	FShipCannonConfig Front, Left, Right, Rear;
};

struct FShipDamageSettings
{
	float Front = 0.8f, Rear = 1.5f, Left = 1.0f, Right = 1.0f, Top = 1.2f, Bottom = 1.0f;
};

struct FShipRamConfig
{
	float MaxGauge = 100.0f, MinStartGauge = 10.0f;
	float ConsumePerSecond = 25.0f, RegenPerSecond = 15.0f, RegenDelay = 2.0f;
	float SpeedMultiplier = 2.5f, TurnMultiplier = 0.5f;
	float SelfDamage = 5.0f, EnemyDamage = 30.0f, MinImpactSpeed = 3.0f;
};

struct FShipRamCameraConfig
{
	FPVector3 Offset = { 0, 6, -3 };
	float Pitch = 6.0f, BlendIn = 0.35f, BlendOut = 0.45f, FovBonus = 8.0f;
};

struct FCannonStatus
{
	int TotalCount = 0, ReadyCount = 0;
	float NextReadyTime = 0, AllReadyTime = 0, NextReadyProgress = 1;
};

struct FShipMuzzle
{
	FPVector3 Pos;			//배 모델 기준 위치 (엔진 축)
	FPQuaternion Rot;
	float NextFireTime = 0;
	bool bReserved = false;		//배 모델 기준 회전 (엔진 축), 앞 = 로컬 +Z
};

//부력 설정 (배 종류마다 ShipModel_<Id>.cpp 의 Build() 에 직접 적음). 값은 모델이 정해질 때 FPBuoyancyComponent 에 복사됨 (SetupBuoyancy)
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
	std::string DisplayName;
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
	FShipBuoyancy Buoyancy;
	FShipCannonSettings CannonSettings;
	FShipDamageSettings DamageSettings;
	float SailSpeed = 10.0f;
	float SailSpeedMultipliers[3] = { 0.6f, 1.0f, 1.3f };
	FShipRamConfig RamConfig;
	FShipRamCameraConfig RamCameraConfig;					//부력 설정 (자식 클래스의 Build() 에 하드 코딩)
};
