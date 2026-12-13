#include "GameController.h"
#include "ForestPearlEngine/Object/Components/InputComponent.h"
#include "ForestPearlEngine/Utility/FPGameplayStatics.h"
#include "ForestPearlEngine/FPWorld.h"
#include "ACube.h"
#include "ACubeFieldMesh.h"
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

	// F1 : 169개의 개별 Cube <-> 1개로 합쳐진 Mesh Toggle (단순 Trigger라 Swizzle/Negative는 의미 없음)
	FModifyInfo ModifyInfoTrigger = { ESwizzle::XYZ , ENegative::Positive };
	GetInputComponent().AddMappingKey("IA_ToggleCubeFieldMesh", VK_F1, ModifyInfoTrigger);
	GetInputComponent().BindMethod("IA_ToggleCubeFieldMesh", this, EKeyState::Down, &GameController::ToggleCubeFieldMesh);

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

void GameController::ToggleCubeFieldMesh(FInputValue Value)
{
	bCubeFieldMerged = !bCubeFieldMerged;

	std::vector<FPActor*> Cubes;
	FPGameplayStatics::GetAllActorsOfClass(GetWorld(), "ACube", Cubes);
	for (FPActor* Actor : Cubes) static_cast<ACube*>(Actor)->SetMeshActive(!bCubeFieldMerged);

	std::vector<FPActor*> CubeFieldMeshes;
	FPGameplayStatics::GetAllActorsOfClass(GetWorld(), "ACubeFieldMesh", CubeFieldMeshes);
	for (FPActor* Actor : CubeFieldMeshes) static_cast<ACubeFieldMesh*>(Actor)->SetMeshActive(bCubeFieldMerged);
}
