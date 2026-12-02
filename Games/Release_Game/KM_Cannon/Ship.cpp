#include "Ship.h"
#include "ForestPearlEngine/Utility/FPGameplayStatics.h"
#include "ForestPearlEngine/FPStaticMeshComponent.h"
#include "ForestPearlEngine/FPAController.h"
#include "ForestPearlEngine/FPWorld.h"
#include "ForestPearlEngine/Object/Components/InputComponent.h"
#include "ForestPearlEngine/InputValue.h"
#include "ForestPearlEngine/FPGameTimer.h"
#include "ForestPearlEngine/FPCameraComponent.h"
#include "ForestPearlEngine/FPSpringArmComponent.h"
#include "ForestPearlEngine/FPMaterialInterface.h"
#include "KMCannon/Input_Camera.h"
#include "KMCannon/Input_KMCannon.h"
#include <iostream>
#include <algorithm>

namespace
{
	// 키가 지금 눌려 있는지 (Windows 기본 함수, 좌우 Shift 구분 가능)
	bool IsKeyHeld(int VKey)
	{
		return (GetAsyncKeyState(VKey) & 0x8000) != 0;
	}

	// 왼쪽 Shift 만 확인 : 엔진 입력은 좌우 Shift 를 VK_SHIFT 하나로 저장해서 구분이 안 됨
	bool IsLShiftDown()
	{
		return IsKeyHeld(VK_LSHIFT);
	}
}

void Ship::ResetView(FInputValue Value)
{
	// 배의 처음 위치·회전·크기 복원
	SetActorLocation(InitialShipTransform.Location);
	SetActorRotation(InitialShipTransform.Rotation);
	SetActorScale3D(InitialShipTransform.Scale);

	// 카메라의 처음 상대 배치와 거리 복원
	SpringArm->SetRelativeLocation(InitialArmTransform.Location);
	SpringArm->SetRelativeRotation(InitialArmTransform.Rotation);
	SpringArm->SetRelativeScale3D(InitialArmTransform.Scale);
	SpringArm->TargetArmLength = InitialArmLength;
	CameraMode = ECameraMode::ThirdPerson;	// 처음 배치 = 3인칭

	// CameraMove에서 변경했던 컨트롤러 회전을 취소
	if (GetController() != nullptr)
	{
		AddControllerYawInput(-CameraYawOffset);
		AddControllerPitchInput(-CameraPitchOffset);

		CameraYawOffset = 0.0f;
		CameraPitchOffset = 0.0f;
	}
}
void Ship::Initialize()
{
	ShieldPivot = new FPSceneComponent(this);
	ShieldPivot->SetupAttachment(RootComponent);
	ShieldPivot->SetRelativeLocation({ 0.0f, 2.0f, 0.0f });
	ShieldPivot->SetRelativeRotation({ -90.0f, 0.0f, 0.0f });

	//카메라 설정
	SpringArm = new FPSpringArmComponent(this);
	SpringArm->SetupAttachment(RootComponent);
	SpringArm->TargetArmLength = 42.0f;
	ArmLengthMax = SpringArm->TargetArmLength + 100.f;	// 길어지는 한계 = 지금 길이
	SpringArm->SetRelativeRotation({ 12.0f, 0.0f, 0.0f });
	//SpringArm->AddRelativeRotation({ 0.0f, -19.0f, 0.0f });
	SpringArm->SetRelativeLocation({ 0.0f, 4.0f, 0.0f });
	SpringArm->bUsePawnControlRotation = true;

	PlayerCamera = new FPCameraComponent(this);
	PlayerCamera->SetupAttachment(SpringArm);

	FPAController* Controller = GetWorld()->GetController(0);

	if (Controller == nullptr)
		return;

	Controller->GetInputComponent().BindMethod("IA_SetMoveTriangel", this, EKeyState::Pressed, &Ship::Move);

	Input_Camera::Setup(Controller->GetInputComponent(), this);	//카메라 키 등록 + 연결 (W A S D · 휠 · Tab · F9)
	Input_KMCannon::Setup(Controller->GetInputComponent(), this, &Ship::CannonInput);	//대포 키 등록 + 연결 (Enter + 1 ~ 6)
	Weapons.Init(GetWorld());
	Controller->Possess(this);
}

void Ship::BeginPlay()
{
	//__super::BeginPlay();

	InitialShipTransform = GetActorTransform();
	InitialArmTransform = SpringArm->GetRelativeTransform();
	InitialArmLength = SpringArm->TargetArmLength;

	CameraYawOffset = 0.0f;
	CameraPitchOffset = 0.0f;
}

void Ship::Tick()
{
	float mov = 180.0f * GetWorld()->GetGameTimer()->DeltaTime();
	//RootComponent->AddLocalRotation(FPVector3{ 0.0f, -mov, 0.0f });

	float RotateSpeed = 360.0f;
	ShieldPivot->AddLocalRotation(FPVector3{ 0.0f, 0.0f, RotateSpeed * GetWorld()->GetGameTimer()->DeltaTime() });

	AdjustPivot(GetWorld()->GetGameTimer()->DeltaTime());

	__super::Tick();
}

void Ship::Move(FInputValue Value)
{
	// 왼Shift 누른 채 ↑↓ : 배를 움직이지 않고 스프링암 길이만 조절
	if (IsLShiftDown())
	{
		// ↑ = Value.Y +1 → 짧아짐 / ↓ = -1 → 길어짐
		AddArmLength(-Value.Y * ArmZoomSpeed * GetWorld()->GetGameTimer()->DeltaTime());
		return;
	}

	//std::cout << "Actor Move [ " << GetActorLocation().x << " : " << GetActorLocation().y << " : " << GetActorLocation().z << " ]\n";
	float mov = 10.0f;
	float move_x = Value.X * mov * (GetWorld()->GetGameTimer()->DeltaTime());
	float move_y = Value.Y * mov * (GetWorld()->GetGameTimer()->DeltaTime());
	RootComponent->AddWorldOffset(FPVector3{ move_x, 0.0f, move_y });
}

void Ship::CameraMove(FInputValue value)
{
	// 왼Shift 누르는 동안엔 W A S D 가 회전 중심 조정용 (Ship::AdjustPivot) → 카메라 회전 안 함
	if (IsLShiftDown())
	{
		return;
	}

	FPAController* Controller = GetController();

	std::cout << "PlayerController Rotation [ " << Controller->GetActorRotation().x << " : " << Controller->GetActorRotation().y << " : " << Controller->GetActorRotation().z << " ]\n";
	std::cout << "SprtingArm Rotation [ " << SpringArm->GetComponentRotation().x << " : " << SpringArm->GetComponentRotation().y << " : " << SpringArm->GetComponentRotation().z << " ]\n";
	std::cout << "Actor Rotation [ " << GetActorRotation().x << " : " << GetActorRotation().y << " : " << GetActorRotation().z << " ]\n";
	std::cout << "SpringArm Length [ " << SpringArm->TargetArmLength << " ]" << "\n";
	std::cout << "SpringArm Location [ " << SpringArm->GetComponentLocation().x << " : " << SpringArm->GetComponentLocation().y << " : " << SpringArm->GetComponentLocation().z << " ]" << "\n";
	std::cout << "Input [ " << value.X << " : " << value.Y << " ]\n";

	float mov = 30.0f;
	float move_x = value.X * mov * (GetWorld()->GetGameTimer()->DeltaTime());
	float move_y = value.Y * mov * (GetWorld()->GetGameTimer()->DeltaTime());

	// 1인칭은 "고개 돌리기" 라서 3인칭(궤도)과 방향이 반대
	float TurnSign = CameraModeSettings[static_cast<int>(CameraMode)].TurnSign;
	float YawDelta = -move_x * TurnSign;
	float PitchDelta = move_y * TurnSign;

	AddControllerYawInput(YawDelta);
	AddControllerPitchInput(PitchDelta);

	CameraYawOffset += YawDelta;
	CameraPitchOffset += PitchDelta;
}

void Ship::CameraZoom(FInputValue Value)
{
	std::cout << "CameraZoom : " << Value.X << " : " << Value.Y << "\n";
	float mov = 30.0f;
	float mov_size = Value.Y * mov * (GetWorld()->GetGameTimer()->DeltaTime());
	AddArmLength(mov_size);
}

float Ship::GetArmLength() const
{
	return SpringArm->TargetArmLength;
}

FPVector3 Ship::GetPivotLocation() const
{
	return SpringArm->GetRelativeLocation();
}

void Ship::AddArmLength(float Delta)
{
	SpringArm->TargetArmLength = std::clamp(SpringArm->TargetArmLength + Delta, ArmLengthMin, ArmLengthMax);
}

void Ship::AdjustPivot(float DeltaTime)
{
	if (IsLShiftDown() == false)
	{
		return;
	}

	// 키 한 쌍 → -1 / 0 / +1
	auto Axis = [](int PlusKey, int MinusKey)
		{
			return (IsKeyHeld(PlusKey) ? 1.0f : 0.0f) - (IsKeyHeld(MinusKey) ? 1.0f : 0.0f);
		};

	float Step = PivotMoveSpeed * DeltaTime;
	FPVector3 Pivot = SpringArm->GetRelativeLocation();
	Pivot.x += Axis('Q', 'A') * Step;	// Q 증가 / A 감소 (좌우)
	Pivot.y += Axis('W', 'S') * Step;	// S 올림 / W 내림 (높이)
	Pivot.z += Axis('E', 'D') * Step;	// E 증가 / D 감소 (앞뒤)
	SpringArm->SetRelativeLocation(Pivot);
}
void Ship::ToggleCameraMode(FInputValue Value)
{
	// 떠나는 모드에 지금 값 저장 → 왼Shift 키로 맞춘 값이 모드별로 남음
	FCameraModeSetting& Current = CameraModeSettings[static_cast<int>(CameraMode)];
	Current.ArmLength = SpringArm->TargetArmLength;
	Current.Pivot = SpringArm->GetRelativeLocation();

	CameraMode = (CameraMode == ECameraMode::ThirdPerson) ? ECameraMode::FirstPerson : ECameraMode::ThirdPerson;

	// 들어가는 모드의 값 적용 (즉시 바뀜, 부드러운 전환은 4단계)
	const FCameraModeSetting& Next = CameraModeSettings[static_cast<int>(CameraMode)];
	SpringArm->TargetArmLength = std::clamp(Next.ArmLength, ArmLengthMin, ArmLengthMax);
	SpringArm->SetRelativeLocation(Next.Pivot);
}

void Ship::CannonInput(FInputValue Value)
{
	// 키 조합 해석은 Input_KMCannon, 무엇을 쏠지는 Weapons
	Input_KMCannon::OnKeyDown(Weapons);
}
