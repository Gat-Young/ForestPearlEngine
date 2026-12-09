#include "GameController.h"
#include "ForestPearlEngine/Object/Components/InputComponent.h"
#include "ForestPearlEngine/Utility/FPGameplayStatics.h"
#include "ForestPearlEngine/FPWorld.h"
#include "ACannon.h"
#include <vector>

void GameController::Initialize()
{
	FModifyInfo ModifyInfoLeft = { ESwizzle::XYZ , ENegative::Negative };
	FModifyInfo ModifyInfoRight = { ESwizzle::XYZ , ENegative::Positive };

	// Cannon 좌우 이동 (방향키)
	GetInputComponent().AddMappingKey("IA_MoveCannon", VK_LEFT, ModifyInfoLeft);
	GetInputComponent().AddMappingKey("IA_MoveCannon", VK_RIGHT, ModifyInfoRight);
	GetInputComponent().BindMethod("IA_MoveCannon", this, EKeyState::Pressed, &GameController::MoveCannon);

	// Cannon 발사 (Space, 단순 Trigger이므로 Swizzle/Negative는 의미 없음)
	FModifyInfo ModifyInfoTrigger = { ESwizzle::XYZ , ENegative::Positive };
	GetInputComponent().AddMappingKey("IA_FireCannon", VK_SPACE, ModifyInfoTrigger);
	GetInputComponent().BindMethod("IA_FireCannon", this, EKeyState::Down, &GameController::FireCannon);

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

void GameController::MoveCannon(FInputValue Value)
{
	std::vector<FPActor*> Cannons;
	FPGameplayStatics::GetAllActorsOfClass(GetWorld(), "ACannon", Cannons);
	for (FPActor* Actor : Cannons) static_cast<ACannon*>(Actor)->Move(Value.X);
}

void GameController::FireCannon(FInputValue Value)
{
	std::vector<FPActor*> Cannons;
	FPGameplayStatics::GetAllActorsOfClass(GetWorld(), "ACannon", Cannons);
	for (FPActor* Actor : Cannons) static_cast<ACannon*>(Actor)->Fire();
}
