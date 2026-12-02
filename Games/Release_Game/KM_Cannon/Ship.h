#pragma once
#include "ForestPearlEngine/Object/FPPawn.h"
#include "ForestPearlEngine/Systems/KeyStateEnum.h"
#include "ForestPearlEngine/Define/FPMath.h"
#include "ForestPearlEngine/FTransform.h"
#include "KMCannon/ShipWeapons.h"
#include <vector>

class FPInputMappingContext;
class FPInputAction;
struct FInputValue;
class FPStaticMeshComponent;
class FPSpringArmComponent;
class FPCameraComponent;

// 카메라 모드 : 3인칭 = 배 주위를 돌며 배를 봄 / 1인칭 = 배 근처에서 주변을 둘러봄
enum class ECameraMode { ThirdPerson, FirstPerson };

struct FCameraModeSetting
{
	float ArmLength;	// 이 모드의 스프링암 길이
	FPVector3 Pivot;	// 이 모드의 회전 중심 (SpringArm 상대 위치)
	float TurnSign;		// W A S D 회전 방향 : 3인칭 +1 / 1인칭 -1 (yaw · pitch 둘 다)
};

class Ship : public FPPawn
{
private:
	FTransform InitialShipTransform;	// 처음 배 위치·회전·크기
	FTransform InitialArmTransform;		// 처음 스프링암 상대 위치·회전·크기
	float InitialArmLength = 0.0f;	// 처음 카메라 거리

	// CameraMove에서 변경한 컨트롤러 회전량
	float CameraYawOffset = 0.0f;	// 시작 후 변경한 좌우 시선 회전량
	float CameraPitchOffset = 0.0f;	// 시작 후 변경한 상하 시선 회전량
private:

	//JosenShip Model
	std::vector<FPStaticMeshComponent*> JosenShipMeshes;

	FPSceneComponent* ShieldPivot;
	FPSpringArmComponent* SpringArm;
	FPCameraComponent* PlayerCamera;

	float angle = 0;

	float AngleSpeed = 0.25f;

public:
	void ResetView(FInputValue Value);
public:
	Ship() = default;
	virtual void Initialize() override;
	virtual void BeginPlay() override;
	virtual void Tick() override;

	void Move(FInputValue value);
	void CameraMove(FInputValue value);
	void CameraZoom(FInputValue Value);

	// 스프링암 길이 제한 (왼Shift + ↑↓, 마우스 휠 공통)
	float ArmLengthMin = 1.0f;		// 짧아지는 한계 : UI 숫자 보면서 정함
	float ArmLengthMax = 0.0f;		// 길어지는 한계 : Initialize 에서 처음 길이(42)로 채움
	float ArmZoomSpeed = 20.0f;		// 초당 길이 변화량

	// 회전 중심 이동 (왼Shift + QWEASD)
	float PivotMoveSpeed = 5.0f;	// 초당 이동량

	float GetArmLength() const;
	FPVector3 GetPivotLocation() const;	// 회전 중심 (SpringArm 상대 위치)
	void AddArmLength(float Delta);		// 길이를 더하고 Min ~ Max 로 자름
	void AdjustPivot(float DeltaTime);	// 왼Shift + QWEASD 로 회전 중심 이동

	// 카메라 모드 (Tab 전환)
	ECameraMode CameraMode = ECameraMode::ThirdPerson;
	FCameraModeSetting CameraModeSettings[2] =
	{
		{ 42.0f, { 0.0f, 4.0f, 0.0f },  1.0f },	// ThirdPerson : 처음 값
		{  3.0f, { 0.0f, 6.0f, 0.0f }, -1.0f },	// FirstPerson : 임시 값, 왼Shift 키로 맞춘 뒤 옮겨 적기
	};
	void ToggleCameraMode(FInputValue Value);

	// 대포 (Enter + 1 ~ 6)
	ShipWeapons Weapons;					// 어느 포를 어떻게 쏠지
	void CannonInput(FInputValue Value);	// 키 → Input_KMCannon::OnKeyDown(Weapons)
};