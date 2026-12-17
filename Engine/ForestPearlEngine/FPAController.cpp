#include "FPAController.h"
#include "Object/Components/InputComponent.h"
#include "FPSceneComponent.h"
#include "../ForestPearlEngine/Object/FPPawn.h"
#include <iostream>

FPAController::FPAController()
{
	InputComponent = new FPInputComponent(this);
	ControlRotation = FPVector3{ 0.0f ,0.0f, 0.0f };
}

FPAController::~FPAController()
{
	// 입력 컴포넌트가 InputSystem 의 등록 정보(활성 IMC · 활성 입력)를 함께 정리함
	delete InputComponent;
	InputComponent = nullptr;
}

void FPAController::Initialize()
{
}

void FPAController::BeginPlay()
{
}

void FPAController::Tick()
{
	// 입력은 FPGameInstance::Tick 에서 GameTimer 와 상관없이 프레임당 한 번 먼저 실행되므로 여기서는 처리하지 않음
	RootComponent->SetWorldRotation(ControlRotation);
}

void FPAController::Possess(FPPawn* PossessedPawn)
{
	if (this->PossessedPawn) { this->PossessedPawn->UnPossesed(); }

	this->PossessedPawn = PossessedPawn;
	this->PossessedPawn->PossessedBy(this);
	InputComponent->Possess(PossessedPawn);
}

void FPAController::UnPossess()
{
	if (this->PossessedPawn) { this->PossessedPawn->UnPossesed(); }
	this->PossessedPawn = nullptr;
	InputComponent->UnPossess();
}

FPPawn* FPAController::GetPawn()
{
	return this->PossessedPawn;
}

void FPAController::AddYawInput(float Value)
{
	ControlRotation.y += Value;
	ControlRotation.y = NormalizeAxis(ControlRotation.y);
}

void FPAController::AddPitchInput(float Value)
{
	ControlRotation.x += Value;
	ControlRotation.x = NormalizeAxis(ControlRotation.x);
}

void FPAController::AddRollInput(float Value)
{
	ControlRotation.z += Value;
	ControlRotation.z = NormalizeAxis(ControlRotation.z);
}
