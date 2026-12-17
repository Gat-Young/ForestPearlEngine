#pragma once
#include "ForestPearlEngine/Object/FPPawn.h"
#include "ForestPearlEngine/Define/FPMath.h"
#include "ForestPearlEngine/FTransform.h"
#include "ForestPearlEngine/FPBuoyancyComponent.h"
#include "GameStruct.h"
#include "KMCannon/ShipWeapons.h"
#include "KMCannon/PlayerAim.h"
#include "KMCannon/CameraShake.h"
#include "KMCannon/SequenceFire.h"
#include "KMCannon/KMGameState.h"
#include "KMCannon/ShipHealth.h"
#include <string>
#include <vector>

class FPSpringArmComponent;
class FPCameraComponent;
class ShipModel;
class KMGameMode;

// 카메라 모드 : 3인칭 = 배 주위를 돌며 배를 봄 / 1인칭 = 배 근처에서 주변을 둘러봄
enum class ECameraMode { ThirdPerson, FirstPerson };

class Ship : public FPPawn
{
private:
	// 부력 컴포넌트 (부력 설정은 종류가 바뀔 때 OnShipModelChanged 가 넘기고, 수면은 BeginPlay 에서 연결)
	FPBuoyancyComponent Buoyancy{ this };

	// 배 모델 목록 (GetModel 이 Models[CurrentModelIndex] 를 돌려줌)
	std::vector<ShipModel*> Models;		// ShipModel::GetShipTypes() 와 같은 순서 (만들지 못한 종류는 빠짐)
	int CurrentModelIndex = -1;
	void InitializeShipModels();		// BeginPlay : 등록한 모든 종류를 만들어 RootComponent 에 붙이고 첫 종류를 고름
	void ApplyShipModelVisibility();	// 지금 종류만 보이고 나머지는 숨김. 이미 같은 상태인 모델은 건드리지 않음
	void OnShipModelChanged();			// 종류가 실제로 바뀐 때만 : 카메라 위치표 · 부력 설정을 새 모델 것으로 갱신하고 부력 물리 상태 초기화
	void UpdateBuoyancy();		// 부력 물리 계산 → Root 높이 변화 적용 → 파도 기울기와 조향 기울기를 모델에 합성

	FTransform InitialShipTransform;	// 처음 배 위치·회전·크기
	FTransform InitialArmTransform;		// 처음 스프링암 상대 위치·회전·크기
	float InitialArmLength = 0.0f;	// 처음 카메라 거리
	FPVector3 InitialPivotLocation;		// 처음 회전 중심 (CameraPivot 상대 위치)

	float CameraYawOffset = 0.0f;	// 시작 후 변경한 좌우 시선 회전량
	float CameraPitchOffset = 0.0f;	// 시작 후 변경한 상하 시선 회전량

	// 카메라가 늦게 따라가는 배 요 : 컨트롤러 요 = CameraFollowYaw + CameraYawOffset
	float CameraFollowYaw = 0.0f;	// 카메라가 지금 따라와 있는 배 요 (도)
	void FollowShipYaw(float DeltaTime, bool bSnap = false);	// CameraFollowYaw → 배 요 쪽으로 (bSnap = 바로)
	void StopFollowShipYaw();
	// 조준 카메라 : 조준한 면 쪽으로 시선을 돌리고 가까이 다가감. 상하 시선은 발사 각도(목표 거리)에 따라 움직임. 조준을 끝내면 원래 시점으로 돌아감
	bool bAimCamera = false;		// 조준 카메라 적용 중 (조준을 끝내고 원래 시점으로 돌아오는 동안도 true)
	float AimSavedYaw = 0.0f;		// 조준 전 좌우 시선 회전량 (CameraYawOffset)
	float AimSavedDown = 0.0f;		// 조준 전 내려다보는 각도 (도)
	float AimArmBlend = 0.0f;		// 0 = 원래 거리 · 1 = 조준 거리
	float AimArmApplied = 1.0f;		// 지금 카메라 거리에 곱해 둔 배율 (되돌릴 때 이만큼 나눔)
	void UpdateAimCamera(float DeltaTime);
	void ResetAimCamera();			// 곱해 둔 거리 배율을 바로 되돌리고 조준 카메라를 끔 (충돌 카메라 · 연출이 카메라 거리를 직접 정하기 전에)

	float TurnInput = 0.0f;
#if defined(_DEBUG)
	bool bDebugTeleported = false;
#endif
	int SailSpeedLevel = 2;
	float CurrentSailSpeed = 10.0f;
	float TargetSailSpeed = 10.0f;
	bool bRamming = false;
	float RamRatio = 1, RegenWait = 0;
	std::vector<ShipModel*> Contacts;
	bool bRamView = false;
	FCameraPreset SavedView{};
	float SavedYaw = 0, SavedPitch = 0, SavedFov = 0, RamBlend = 0;
	bool bAimBow = false;			// 앞쪽 면을 조준 중 : 충돌(램) 카메라와 같은 뱃머리 위치로 감 (충돌 중이 아니어도)
	float AimBowPitchExtra = 0.0f;	// 뱃머리 카메라를 목표 거리에 따라 더 내려다보는 각도 (도, 부드럽게 따라감)
	void BeginRamView();			// 충돌 카메라 시점으로 가기 전의 카메라를 저장 (충돌 · 앞쪽 조준이 같이 씀)
	void UpdateRamCamera(float Dt);
	void RestoreRamCamera();
	void KeepCameraAboveWater();	// 카메라가 수면(파도 포함) 아래로 내려가지 않게 시선을 위로 들어 줌
	void Sail(float Dt);
	enum class EFireRequest { None, Sequence, Target };	//이번 프레임에 들어온 발사 요청 (순차 발사 · 조준 발사)
	EFireRequest FireRequest = EFireRequest::None;
	void UpdateMovement(float DeltaTime);
	void FinishFire(int Count, bool bSequence);
	float ShipRoll = 0.0f;			// 지금 롤 (도)
	float ShipPitch = 0.0f;
	void UpdateRoll(float DeltaTime);
	bool IsResultSequence();
private:

	FPSceneComponent* CameraPivot;		// 카메라 회전 중심 (배 기준). SpringArm 이 상대 위치 0 으로 붙음
	FPSpringArmComponent* SpringArm;
	FPCameraComponent* PlayerCamera = nullptr;

	float angle = 0;

	float AngleSpeed = 0.25f;

public:
	FPCameraComponent* GetPlayerCamera() const { return PlayerCamera; }

	//영화 같은 위 · 아래 검정 Letterbox (Cinema_Letterbox_Material) : 0 = 없음, 1 = 위 · 아래가 가운데에서 만나 화면 전체가 가려짐
	void SetLetterboxMargin(float Margin);
	void ResetToStart();					// 배 · 카메라 처음 상태
	void ResetShipToStart();				// 배만 처음 위치 · 회전 (로비로 돌아갈 때, 카메라는 그대로)
#if defined(_DEBUG)
	void DebugTeleportTo(const FPVector2& PositionXZ);
#endif
	void ClearCameraTurn();
	void GetCameraTurn(float& Yaw, float& Pitch) const { Yaw = CameraYawOffset; Pitch = CameraPitchOffset; }
	void SetCameraTurn(float Yaw, float Pitch);
	void TurnCamera(float X, float Y);
	void AddCameraTurn(float YawDelta);

	// 게임 상태 (쓰는 곳 = KMGameMode)
	KMPlayerState PlayerState;				// 쏜 수 · 맞힌 수 · 점수
	ShipHealth Health;						// 체력 (맞으면 KMGameMode::ApplyHitDamage 가 깎음 · 처음부터 하면 가득)
	float SailSpeed = 10.0f;
	void SetSailSpeedLevel(int Level);
	void IncreaseSailSpeedLevel() { SetSailSpeedLevel(SailSpeedLevel + 1); }
	void DecreaseSailSpeedLevel() { SetSailSpeedLevel(SailSpeedLevel - 1); }
	int GetSailSpeedLevel() const { return SailSpeedLevel; }
	float GetSailSpeedMultiplier() const;
	float GetCurrentSailSpeed() const;
	float GetRamGaugeRatio() const { return RamRatio; }
	bool IsRamming() const { return bRamming; }
	bool CanRam() const;
	bool IsRecovering() const { return !bRamming && RamRatio < 1 && RegenWait <= 0; }
	float DebugSpeedScale = 1.0f;			// 디버그 : 이동속도 배율 (PageUp / PageDown 으로 조절. 1.0 = 기본)
	void AdjustDebugSpeed(int Direction);	// 디버그 : 이동속도 배율을 한 단계 올리거나(+1) 내림(-1)
	void SetTurnInput(float Value);
	void StartRam();
	void StopRam();
	void ResolveRamContact(ShipModel* Other, EShipHitFace OwnFace, EShipHitFace OtherFace,
		const FPVector3& Normal, const FPVector3& OtherVelocity);
	void ClearInput();
	void ResetShake();
	void RequestFire() { if (!Volley.IsFiring()) FireRequest = EFireRequest::Sequence; }			//카메라가 보는 쪽 포를 순차 발사
	void RequestTargetFire() { if (!Volley.IsFiring()) FireRequest = EFireRequest::Target; }	//조준한 목표 위치로 발사
	void FireAllCannons();
	void FireNormal();
	void FireAtTarget();

	float ShipTurnSpeed = 15.0f;			// 배 요 회전 속도 (도/초)
	float CameraFollowRate = 2.0f;			// 카메라가 배 정면으로 따라오는 빠르기 (클수록 빨리. 1/초)
	float ShipRollMax = 8.0f;
	float ShipRollRate = 2.0f;				// 기울고 · 원복하는 빠르기 (1/초). 작을수록 묵직
	float ShipPitchMax = 1.0f;
	float ShipPitchRate = 2.0f;				// 들리고 · 원복하는 빠르기 (1/초)

public:
	Ship() = default;
	virtual void Initialize() override;
	virtual void BeginPlay() override;
	virtual void Tick() override;

	float ArmLengthMin = 1.0f;		// 짧아지는 한계 : UI 숫자 보면서 정함
	float ArmLengthMax = 0.0f;		// 길어지는 한계 : Initialize 에서 처음 길이(42)로 채움
	float GetArmLength() const;
	FPVector3 GetPivotLocation() const;	// 회전 중심 (CameraPivot 상대 위치)
	void AddArmLength(float Delta);		// 길이를 더하고 Min ~ Max 로 자름

	ECameraMode CameraMode = ECameraMode::FirstPerson;
	float CameraTurnSign[2] = { 1.0f, -1.0f };

	// 모델별 카메라 프리셋
	std::vector<FCameraPreset> CameraPresets =
	{
		{  3.0f, { 0.0f,  9.0f, -19.0f }, { -5.0f, 0.0f, 0.0f } },
		{ 14.0f, { 0.0f, 12.0f, -19.0f }, {  5.0f, 0.0f, 0.0f } },
		{ 42.0f, { 0.0f,  8.0f,   0.0f }, { 12.0f, 0.0f, 0.0f } },
		{ 142.0f, { 0.0f,  8.0f,   0.0f }, { 12.0f, 0.0f, 0.0f } },
	};
	int CurrentPreset = 0;
	void ApplyCameraPreset(int Index);
	void ApplyCamera(const FCameraPreset& P);
	FPVector3 GetLookTarget() const;
	FPVector3 GetCameraLocation() const;	// 카메라 월드 위치 (화면 중심 시선의 시작점)
	EPlayerAttackDirection GetAttackDirection() const;
	bool UsesAttackWheel() const;
	FCameraPreset GetCamera() const;	// 지금 카메라 (길이 · 회전 중심 · 스프링암 회전)
	FPVector3 GetArmWorldRotation() const;	// 스프링암 실제(월드) 회전 (GetComponentRotation)
	void BlendCamera(const FCameraPreset& From, int To, float t);	// 컷씬 : From → To 번 위치 사이 t (0 ~ 1)
	void SetCameraPresets(const std::vector<FCameraPreset>& Presets);	// 배 모델이 자기 값을 넘김 (비어 있으면 기본값 유지)

	// 배 모델 : BeginPlay 에서 모든 종류의 ShipModel 자식(ShipModel_<Id>)을 미리 만들어 RootComponent 에 붙임 → 종류를 바꿀 때는 새로 만들지 않고 Active 만 켜고 끔
	//  - 첫 종류 = ShipModel::RegisterType 으로 등록한 첫 번째 (GameProjectLoader.cpp). 고르지 않은 모델은 항상 숨김 (맞지도 쏘지도 않음)
	//  - 적 배(EnemyShip_<Id>)는 이걸 쓰지 않음 : 자기 종류의 ShipModel 하나만 만들고 바꾸지 않음
	//  - 모델 Actor 의 수명은 World 가 관리하므로 여기서 지우지 않음 (목록은 참조만)
	ShipModel* GetModel() const	// 지금 종류의 모델 (별도 포인터를 두지 않고 목록 + 번호로 구함). 없으면 nullptr
	{
		return (CurrentModelIndex >= 0 && CurrentModelIndex < static_cast<int>(Models.size())) ? Models[CurrentModelIndex] : nullptr;
	}
	bool SetShipType(const std::string& Id);	// Id 의 종류로 바꿈. 없는 Id = false (그대로). 같은 종류면 아무것도 갱신하지 않음
	void NextShipType(int Direction);			// +1 다음 · -1 이전, 끝을 넘으면 반대 끝으로

	ShipWeapons Weapons;					// 어느 포를 어떻게 쏠지
	PlayerAim Aim;

	// 카메라 흔들림 · 피격 표시
	SequenceFire Volley;
	bool bVolleySound = false;				// 순차 발사 소리 재생 중 (다 쏘면 줄여서 끔)
	CameraShake Shake;						// 쏠 때 · 맞을 때 카메라 흔들림
	void OnHitBy(const FPVector3& FromDir);	// 적 포탄에 맞음 (CannonBall) : 흔들림
};
