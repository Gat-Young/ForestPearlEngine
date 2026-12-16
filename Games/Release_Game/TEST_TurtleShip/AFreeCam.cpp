#include "AFreeCam.h"
#include "ForestPearlEngine/FPAController.h"
#include "ForestPearlEngine/FPWorld.h"
#include "ForestPearlEngine/Object/Components/InputComponent.h"
#include "ForestPearlEngine/InputValue.h"
#include "ForestPearlEngine/FPGameTimer.h"
#include "ForestPearlEngine/FPCameraComponent.h"
#include "ForestPearlEngine/FPSpringArmComponent.h"

void AFreeCam::Initialize()
{
	// SpringArm이 Root 자신이면 ParentComponent가 없어 CalculateTransformBranch의
	// bUsePawnControlRotation 분기를 타지 않으므로(Controller 회전이 적용되지 않음),
	// 기본 Root(빈 SceneComponent)에 자식으로 붙여야 함 (TargetArmLength 0 : 순수 Controller 회전만 따라가는 자유 비행 카메라)
	SpringArm = new FPSpringArmComponent(this);
	SpringArm->SetupAttachment(RootComponent);
	SpringArm->bUsePawnControlRotation = true;
	SpringArm->TargetArmLength = 0.0f;

	FreeCamCamera = new FPCameraComponent(this);
	FreeCamCamera->SetupAttachment(SpringArm);

	FPAController* Controller = GetWorld()->GetController(0);

	if (Controller == nullptr)
		return;

	Controller->GetInputComponent().BindMethod("IA_SetMovePlayer", this, EKeyState::Pressed, &AFreeCam::Move);
	Controller->GetInputComponent().BindMethod("IA_SetMoveCamera", this, EKeyState::Pressed, &AFreeCam::CameraMove);
	Controller->Possess(this);
}

void AFreeCam::BeginPlay()
{
}

void AFreeCam::Tick()
{
	__super::Tick();
}

void AFreeCam::Move(FInputValue Value)
{
	float mov = 50.0f;
	float dt = GetWorld()->GetGameTimer()->DeltaTime();

	// Forward는 Pitch까지 포함한 전체 시선 방향 (내려다보며 전진하면 하강), Right는 Yaw만 반영한 수평 방향
	FPVector3 ControlRotation = GetController()->GetActorRotation();
	FPVector3 Forward = Rotate(FromEuler(ControlRotation), FPVector3{ 0.0f, 0.0f, 1.0f });
	FPVector3 Right = Rotate(FromEuler({ 0.0f, ControlRotation.y, 0.0f }), FPVector3{ 1.0f, 0.0f, 0.0f });

	FPVector3 Offset = (Forward * Value.Y + Right * Value.X) * (mov * dt);
	RootComponent->AddWorldOffset(Offset);
}

void AFreeCam::CameraMove(FInputValue Value)
{
	float mov = 60.0f;
	float move_x = Value.X * mov * (GetWorld()->GetGameTimer()->DeltaTime());
	float move_y = Value.Y * mov * (GetWorld()->GetGameTimer()->DeltaTime());

	AddControllerYawInput(-move_x);
	AddControllerPitchInput(move_y);
}
