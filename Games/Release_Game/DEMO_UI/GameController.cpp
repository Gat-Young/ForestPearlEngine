#include "GameController.h"
#include "ForestPearlEngine/Object/Components/InputComponent.h"
#include "ForestPearlEngine/Utility/FPGameplayStatics.h"
#include "ForestPearlEngine/FPWorld.h"
#include "AUIHud.h"
#include "AUIReferenceCube.h"
#include <vector>

void GameController::Initialize()
{
	FModifyInfo ModifyInfoA = { ESwizzle::XYZ , ENegative::Negative };
	FModifyInfo ModifyInfoD = { ESwizzle::XYZ , ENegative::Positive };
	FModifyInfo ModifyInfoW = { ESwizzle::YZX , ENegative::Positive };
	FModifyInfo ModifyInfoS = { ESwizzle::YZX , ENegative::Negative };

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

	// F1~F4 : 단순 Trigger라 Swizzle/Negative는 의미 없음
	FModifyInfo ModifyInfoTrigger = { ESwizzle::XYZ , ENegative::Positive };

	GetInputComponent().AddMappingKey("IA_ToggleHud", VK_F1, ModifyInfoTrigger);
	GetInputComponent().BindMethod("IA_ToggleHud", this, EKeyState::Down, &GameController::ToggleHud);

	GetInputComponent().AddMappingKey("IA_ToggleBottomBarFade", VK_F2, ModifyInfoTrigger);
	GetInputComponent().BindMethod("IA_ToggleBottomBarFade", this, EKeyState::Down, &GameController::ToggleBottomBarFade);

	GetInputComponent().AddMappingKey("IA_ToggleOverlayZOrder", VK_F3, ModifyInfoTrigger);
	GetInputComponent().BindMethod("IA_ToggleOverlayZOrder", this, EKeyState::Down, &GameController::ToggleOverlayZOrder);

	GetInputComponent().AddMappingKey("IA_ToggleWorldWidget", VK_F4, ModifyInfoTrigger);
	GetInputComponent().BindMethod("IA_ToggleWorldWidget", this, EKeyState::Down, &GameController::ToggleWorldWidget);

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

void GameController::ToggleHud(FInputValue Value)
{
	std::vector<FPActor*> Huds;
	FPGameplayStatics::GetAllActorsOfClass(GetWorld(), "AUIHud", Huds);
	for (FPActor* Actor : Huds) static_cast<AUIHud*>(Actor)->ToggleHud();
}

void GameController::ToggleBottomBarFade(FInputValue Value)
{
	std::vector<FPActor*> Huds;
	FPGameplayStatics::GetAllActorsOfClass(GetWorld(), "AUIHud", Huds);
	for (FPActor* Actor : Huds) static_cast<AUIHud*>(Actor)->ToggleBottomBarFade();
}

void GameController::ToggleOverlayZOrder(FInputValue Value)
{
	std::vector<FPActor*> Huds;
	FPGameplayStatics::GetAllActorsOfClass(GetWorld(), "AUIHud", Huds);
	for (FPActor* Actor : Huds) static_cast<AUIHud*>(Actor)->ToggleOverlayZOrder();
}

void GameController::ToggleWorldWidget(FInputValue Value)
{
	std::vector<FPActor*> Cubes;
	FPGameplayStatics::GetAllActorsOfClass(GetWorld(), "AUIReferenceCube", Cubes);
	for (FPActor* Actor : Cubes) static_cast<AUIReferenceCube*>(Actor)->ToggleWorldWidget();
}
