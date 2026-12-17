#pragma once
#include "ForestPearlEngine/Object/FPPawn.h"
#include "ForestPearlEngine/Systems/KeyStateEnum.h"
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

class FPInputMappingContext;
class FPInputAction;
struct FInputValue;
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

	// CameraMove에서 변경한 컨트롤러 회전량
	float CameraYawOffset = 0.0f;	// 시작 후 변경한 좌우 시선 회전량
	float CameraPitchOffset = 0.0f;	// 시작 후 변경한 상하 시선 회전량

	// 카메라가 늦게 따라가는 배 요 : 컨트롤러 요 = CameraFollowYaw + CameraYawOffset
	float CameraFollowYaw = 0.0f;	// 카메라가 지금 따라와 있는 배 요 (도)
	void FollowShipYaw(float DeltaTime, bool bSnap = false);	// CameraFollowYaw → 배 요 쪽으로 (bSnap = 바로)
	void StopFollowShipYaw();		// ← → 회전 : 남은 따라가기를 화살표 회전량으로 넘기고 멈춤 (화면은 그대로)
	bool bRecentering = false;		// Z 로 시작 : 카메라 요가 배 정면에 닿을 때까지 빠르게 (← → 로 취소)
	void RecenterCamera(float DeltaTime);

	// ← → 누르는 동안 모델 롤 (놓으면 서서히 0)
	float TurnInput = 0.0f;			// 이번 프레임 ← → 값 (Move 가 채우고 Tick 이 쓰고 0)
	float ShipRoll = 0.0f;			// 지금 롤 (도)
	bool bForwardInput = false;		// 이번 프레임 W 눌림 (Move 가 채우고 Tick 이 쓰고 false)
	float ShipPitch = 0.0f;			// 지금 피치 (도). W 누르는 동안 앞머리 들림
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
	void ResetView(FInputValue Value);		// F9 → ResetToStart
	void ResetToStart();					// 배 · 카메라 처음 상태
	void ResetShipToStart();				// 배만 처음 위치 · 회전 (로비로 돌아갈 때, 카메라는 그대로)
	void ClearCameraTurn();					// 화살표 로 돌린 회전 취소
	void GetCameraTurn(float& Yaw, float& Pitch) const { Yaw = CameraYawOffset; Pitch = CameraPitchOffset; }
	void SetCameraTurn(float Yaw, float Pitch);	// 화살표 회전량을 이 값으로
	void TurnCamera(float X, float Y);		// 화살표 · 마우스 공통 : X = → 쪽 +, Y = ↑ 쪽 + (도)
	void AddCameraTurn(float YawDelta);		// 카메라를 CameraPivot 중심으로 요 회전 (화살표 와 같은 방식 → ClearCameraTurn 이 취소)

	// 게임 상태 (쓰는 곳 = KMGameMode)
	KMPlayerState PlayerState;				// 쏜 수 · 맞힌 수 · 점수
	ShipHealth Health;						// 체력 (맞으면 KMGameMode::ApplyHitDamage 가 깎음 · 처음부터 하면 가득)
	float SailSpeed = 0.0f;					// 항해 속도 (m/s) : 상태마다 KMGameMode 가 정함
	bool bSailStopped = false;				// X = 정지 (항해 멈춤) · W = 다시 항해
	bool bShipSwitchHeld = false;			// 왼Shift + ← → 이전 프레임에 눌려 있었나 (누른 순간 한 번만 배 바꾸기)
	void UpdateShipSwitch();				// 왼Shift + ← → : 배 종류 이전 · 다음 (로비에서만)
	bool bCameraSaveHeld = false;			// 오른Shift + C 이전 프레임에 눌려 있었나 (누른 순간 한 번만 저장)
	void UpdateCameraSave();				// 오른Shift + C : 지금 카메라를 마지막 V+숫자 자리에 덮어쓰고 콘솔에 ShipModel_<Id>.cpp 용 코드 출력

	// ← → 배 회전
	float ShipTurnSpeed = 15.0f;			// 배 요 회전 속도 (도/초)
	float CameraFollowRate = 2.0f;			// 카메라가 배 정면으로 따라오는 빠르기 (클수록 빨리. 1/초)
	float CameraRecenterRate = 10.0f;		// Z : 배 정면으로 돌아오는 빠르기 (1/초). 10 = 약 0.3초
	float ShipRollMax = 8.0f;				// ← → 누르는 동안 기우는 각도 (도). 반대로 기울면 부호 바꾸기
	float ShipRollRate = 2.0f;				// 기울고 · 원복하는 빠르기 (1/초). 작을수록 묵직
	float ShipPitchMax = 1.0f;				// W 누르는 동안 앞머리 드는 각도 (도).
	float ShipPitchRate = 2.0f;				// 들리고 · 원복하는 빠르기 (1/초)

public:
	Ship() = default;
	virtual void Initialize() override;
	virtual void BeginPlay() override;
	virtual void Tick() override;

	void Move(FInputValue value);
	void CameraMove(FInputValue value);
	void CameraMouseLook(FInputValue Value);	// 마우스 이동 → 화살표 와 같은 회전
	void ToggleMouseLookButton(FInputValue Value);	// ; : 마우스 회전 = 그냥 이동 ↔ 오른쪽 버튼 누른 채만
	void CameraZoom(FInputValue Value);

	float MouseLookSpeed = 0.4f;	// 마우스 1픽셀당 회전 (도)
	bool bMouseLookNeedsRButton = true;	// false = 마우스 움직이면 항상 회전 (기본) / true = 오른쪽 버튼 누른 동안만

	// 스프링암 길이 제한 (왼Shift + ↑↓, 마우스 휠 공통)
	float ArmLengthMin = 1.0f;		// 짧아지는 한계 : UI 숫자 보면서 정함
	float ArmLengthMax = 0.0f;		// 길어지는 한계 : Initialize 에서 처음 길이(42)로 채움
	float ArmZoomSpeed = 20.0f;		// 초당 길이 변화량

	// 회전 중심 이동 (왼Ctrl + QWEASD)
	float PivotMoveSpeed = 15.0f;	// 초당 이동량

	float GetArmLength() const;
	FPVector3 GetPivotLocation() const;	// 회전 중심 (CameraPivot 상대 위치)
	void AddArmLength(float Delta);		// 길이를 더하고 Min ~ Max 로 자름
	void AdjustPivot(float DeltaTime);	// 왼Ctrl + QWEASD 로 회전 중심 이동

	// 카메라 모드 (오른Shift + T 전환 : 화살표 회전 방향만 바뀌고 위치는 그대로)
	ECameraMode CameraMode = ECameraMode::FirstPerson;
	float CameraTurnSign[2] = { 1.0f, -1.0f };	// 화살표 회전 방향 : 3인칭 +1 / 1인칭 -1 (yaw · pitch 둘 다)
	void ToggleCameraMode(FInputValue Value);

	// 카메라 위치 (V 누른 채 1 ~ 6) : [숫자 - 1]. 인칭과 상관없이 같은 표 (인칭은 화살표 회전 방향만 다름)
	//   줄을 늘리면 V+4, V+5 … 이 생김 (숫자 키는 6 까지만 등록돼 있음)
	//   배마다 다른 값 = ShipModel_<Id>.cpp 의 Camera (ShipModel 이 배 종류를 고를 때 SetCameraPresets 로 넘김). 아래는 배 종류에 Camera 가 없을 때 기본값
	//   값 찾기 : 왼Ctrl + QWEASD (회전 중심) · 왼Shift + ↑↓ (길이) 로 맞춘 뒤 UI 숫자를 옮겨 적기
	std::vector<FCameraPreset> CameraPresets =
	{
		{  3.0f, { 0.0f,  9.0f, -19.0f }, { -5.0f, 0.0f, 0.0f } },	// V+1
		{ 14.0f, { 0.0f, 12.0f, -19.0f }, {  5.0f, 0.0f, 0.0f } },	// V+2
		{ 42.0f, { 0.0f,  8.0f,   0.0f }, { 12.0f, 0.0f, 0.0f } },	// V+3
		{ 142.0f, { 0.0f,  8.0f,   0.0f }, { 12.0f, 0.0f, 0.0f } },	// V+4
	};
	int CurrentPreset = 0;				// 마지막으로 고른 위치 번호 (0 = V+1). 오른Shift + C 가 이 자리에 저장
	bool SelectCameraPreset();			// V + 숫자가 눌려 있으면 그 위치로 → true
	void ApplyCameraPreset(int Index);	// Index 번째 위치로 (0 = V+1)
	void ApplyCamera(const FCameraPreset& P);
	FPVector3 GetLookTarget() const;	// 카메라가 보는 쪽 먼 점 (Space 사격 목표)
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

	// 대포 (Enter + 1 ~ 6)
	ShipWeapons Weapons;					// 어느 포를 어떻게 쏠지
	PlayerAim Aim;							// 발사 모드 (Tab 순환, Q 누르는 동안 화면 중심)
	void CannonInput(FInputValue Value);	// 숫자 키 → KMGameMode::OnKey (P+숫자 · Enter) → V+숫자 = 카메라 위치 → 쏠 수 있는 상태면 Input_KMCannon::OnKeyDown(Weapons)

	// 카메라 흔들림 · 피격 표시
	SequenceFire Volley;					// 혼합 모드 Space : 순차 발사 (뱃머리부터 하나씩)
	bool bVolleySound = false;				// 순차 발사 소리 재생 중 (다 쏘면 줄여서 끔)
	CameraShake Shake;						// 쏠 때 · 맞을 때 카메라 흔들림
	void OnHitBy(const FPVector3& FromDir);	// 적 포탄에 맞음 (CannonBall) : 흔들림
};
