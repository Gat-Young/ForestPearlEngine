#include "GameController.h"
#include "ForestPearlEngine/Object/Components/InputComponent.h"
#include "ForestPearlEngine/InputValue.h"
#include "ForestPearlEngine/Utility/FPGameplayStatics.h"
#include "ADecal.h"

void GameController::Initialize()
{
	FModifyInfo ModifyInfoA = { ESwizzle::XYZ , ENegative::Negative };
	FModifyInfo ModifyInfoD = { ESwizzle::XYZ , ENegative::Positive };
	FModifyInfo ModifyInfoW = { ESwizzle::YZX , ENegative::Positive };
	FModifyInfo ModifyInfoS = { ESwizzle::YZX , ENegative::Negative };

	// FreeCam 이동 (WASD)
	GetInputComponent().AddMappingKey("IA_SetMovePlayer", 'W', ModifyInfoW);
	GetInputComponent().AddMappingKey("IA_SetMovePlayer", 'A', ModifyInfoA);
	GetInputComponent().AddMappingKey("IA_SetMovePlayer", 'S', ModifyInfoS);
	GetInputComponent().AddMappingKey("IA_SetMovePlayer", 'D', ModifyInfoD);

	// FreeCam 회전 (IJKL)
	GetInputComponent().AddMappingKey("IA_SetMoveCamera", 'I', ModifyInfoW);
	GetInputComponent().AddMappingKey("IA_SetMoveCamera", 'J', ModifyInfoA);
	GetInputComponent().AddMappingKey("IA_SetMoveCamera", 'K', ModifyInfoS);
	GetInputComponent().AddMappingKey("IA_SetMoveCamera", 'L', ModifyInfoD);

	// Decal 이동 (방향키) : ↑/↓가 바닥 평면의 Z축, ←/→가 X축
	GetInputComponent().AddMappingKey("IA_MoveDecal", VK_UP, ModifyInfoW);
	GetInputComponent().AddMappingKey("IA_MoveDecal", VK_LEFT, ModifyInfoA);
	GetInputComponent().AddMappingKey("IA_MoveDecal", VK_DOWN, ModifyInfoS);
	GetInputComponent().AddMappingKey("IA_MoveDecal", VK_RIGHT, ModifyInfoD);
	GetInputComponent().BindMethod("IA_MoveDecal", this, EKeyState::Pressed, &GameController::MoveDecal);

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

void GameController::MoveDecal(FInputValue Value)
{
	ADecal* Decal = static_cast<ADecal*>(FPGameplayStatics::GetActorOfClass(GetWorld(), "ADecal"));
	if (Decal == nullptr) return;

	Decal->Move(Value);
}
