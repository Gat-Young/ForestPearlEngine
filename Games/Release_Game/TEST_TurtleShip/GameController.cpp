#include "GameController.h"
#include "ForestPearlEngine/Object/Components/InputComponent.h"
#include "ForestPearlEngine/InputValue.h"
#include "ForestPearlEngine/Utility/FPGameplayStatics.h"
#include "ForestPearlEngine/FPWorld.h"
#include "AReflectionFloor.h"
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

	// 단순 Trigger 키 (F3) : Swizzle/Negative는 의미 없음
	FModifyInfo ModifyInfoTrigger = { ESwizzle::XYZ , ENegative::Positive };

	// F3 : 배 아래 PlanarReflection On/Off 토글
	GetInputComponent().AddMappingKey("IA_ToggleReflection", VK_F3, ModifyInfoTrigger);
	GetInputComponent().BindMethod("IA_ToggleReflection", this, EKeyState::Down, &GameController::ToggleReflection);

	__super::Initialize();
}

void GameController::BeginPlay()
{
	__super::BeginPlay();

	// 시작 시 bReflectionOn 상태(기본 Off)를 반사 평면에 적용
	std::vector<FPActor*> ReflectionFloors;
	FPGameplayStatics::GetAllActorsOfClass(GetWorld(), "AReflectionFloor", ReflectionFloors);
	for (FPActor* Actor : ReflectionFloors) static_cast<AReflectionFloor*>(Actor)->SetReflectionActive(bReflectionOn);
}

void GameController::Tick()
{
	__super::Tick();
}

void GameController::ToggleReflection(FInputValue Value)
{
	bReflectionOn = !bReflectionOn;

	std::vector<FPActor*> ReflectionFloors;
	FPGameplayStatics::GetAllActorsOfClass(GetWorld(), "AReflectionFloor", ReflectionFloors);
	for (FPActor* Actor : ReflectionFloors) static_cast<AReflectionFloor*>(Actor)->SetReflectionActive(bReflectionOn);
}
