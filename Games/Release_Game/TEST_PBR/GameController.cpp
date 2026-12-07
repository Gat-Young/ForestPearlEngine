#include "GameController.h"
#include "ForestPearlEngine/Object/Components/InputComponent.h"
#include "ForestPearlEngine/InputValue.h"
#include "ForestPearlEngine/Utility/FPGameplayStatics.h"
#include "ASphere.h"

void GameController::Initialize()
{
	FModifyInfo ModifyInfoA = { ESwizzle::XYZ , ENegative::Negative };
	FModifyInfo ModifyInfoD = { ESwizzle::XYZ , ENegative::Positive };
	FModifyInfo ModifyInfoW = { ESwizzle::YZX , ENegative::Positive };
	FModifyInfo ModifyInfoS = { ESwizzle::YZX , ENegative::Negative };
	FModifyInfo ModifyInfoTriger = { ESwizzle::XYZ , ENegative::Positive };

	// 이동 (WASD)
	GetInputComponent().AddMappingKey("IA_SetMovePlayer", 'W', ModifyInfoW);
	GetInputComponent().AddMappingKey("IA_SetMovePlayer", 'A', ModifyInfoA);
	GetInputComponent().AddMappingKey("IA_SetMovePlayer", 'S', ModifyInfoS);
	GetInputComponent().AddMappingKey("IA_SetMovePlayer", 'D', ModifyInfoD);

	// 카메라 회전 (IJKL)
	GetInputComponent().AddMappingKey("IA_SetMoveCamera", 'I', ModifyInfoW);
	GetInputComponent().AddMappingKey("IA_SetMoveCamera", 'J', ModifyInfoA);
	GetInputComponent().AddMappingKey("IA_SetMoveCamera", 'K', ModifyInfoS);
	GetInputComponent().AddMappingKey("IA_SetMoveCamera", 'L', ModifyInfoD);

	// Sphere 제자리 회전 (TFGH) : T/G가 피치(X), F/H가 요(Y) — IJKL과 같은 상하좌우 배치
	GetInputComponent().AddMappingKey("IA_RotateSphere", 'T', ModifyInfoW);
	GetInputComponent().AddMappingKey("IA_RotateSphere", 'F', ModifyInfoA);
	GetInputComponent().AddMappingKey("IA_RotateSphere", 'G', ModifyInfoS);
	GetInputComponent().AddMappingKey("IA_RotateSphere", 'H', ModifyInfoD);
	GetInputComponent().BindMethod("IA_RotateSphere", this, EKeyState::Pressed, &GameController::RotateSphere);

	// Sphere 모델 전환 (F1) : 일반 구 <-> 현재(Substance) 모델
	GetInputComponent().AddMappingKey("IA_ToggleSphereModel", VK_F1, ModifyInfoTriger);
	GetInputComponent().BindMethod("IA_ToggleSphereModel", this, EKeyState::Down, &GameController::ToggleSphereModel);

	__super::Initialize();
}

void GameController::BeginPlay()
{
	__super::BeginPlay();
}

void GameController::Tick()
{
	__super::Tick();
}

void GameController::RotateSphere(FInputValue Value)
{
	// ASphere는 Pawn이 아니라 BindMethod를 직접 받지 못하므로, Controller가 받아서 그대로 전달
	ASphere* Sphere = static_cast<ASphere*>(FPGameplayStatics::GetActorOfClass(GetWorld(), "ASphere"));
	if (Sphere == nullptr) return;

	Sphere->Rotate(Value);
}

void GameController::ToggleSphereModel(FInputValue Value)
{
	ASphere* Sphere = static_cast<ASphere*>(FPGameplayStatics::GetActorOfClass(GetWorld(), "ASphere"));
	if (Sphere == nullptr) return;

	Sphere->ToggleModel(Value);
}
