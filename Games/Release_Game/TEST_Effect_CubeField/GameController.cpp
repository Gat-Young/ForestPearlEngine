#include "GameController.h"
#include "ForestPearlEngine/Object/Components/InputComponent.h"
#include "ForestPearlEngine/Utility/FPGameplayStatics.h"
#include "ForestPearlEngine/FPWorld.h"
#include "ForestPearlEngine/FPGameTimer.h"
#include "ACube.h"
#include "ACubeFieldMesh.h"
#include "AReflectionFloor.h"
#include "CannonFireFX.h"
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

	// 단순 Trigger 키 (F1 · Space · F2) : Swizzle/Negative는 의미 없음
	FModifyInfo ModifyInfoTrigger = { ESwizzle::XYZ , ENegative::Positive };

	// F1 : 169개의 개별 Cube <-> 1개로 합쳐진 Mesh Toggle
	GetInputComponent().AddMappingKey("IA_ToggleCubeFieldMesh", VK_F1, ModifyInfoTrigger);
	GetInputComponent().BindMethod("IA_ToggleCubeFieldMesh", this, EKeyState::Down, &GameController::ToggleCubeFieldMesh);

	// Space : 169개 Cube 전부에서 위쪽으로 PROTO2 발사 이펙트 한 번
	GetInputComponent().AddMappingKey("IA_FireEffect", VK_SPACE, ModifyInfoTrigger);
	GetInputComponent().BindMethod("IA_FireEffect", this, EKeyState::Down, &GameController::FireEffect);

	// F2 : 초당 1번 자동 발사 토글
	GetInputComponent().AddMappingKey("IA_ToggleAutoFire", VK_F2, ModifyInfoTrigger);
	GetInputComponent().BindMethod("IA_ToggleAutoFire", this, EKeyState::Down, &GameController::ToggleAutoFire);

	// F3 : 바닥 PlanarReflection On/Off 토글
	GetInputComponent().AddMappingKey("IA_ToggleReflection", VK_F3, ModifyInfoTrigger);
	GetInputComponent().BindMethod("IA_ToggleReflection", this, EKeyState::Down, &GameController::ToggleReflection);

	__super::Initialize();
}

void GameController::BeginPlay()
{
	__super::BeginPlay();

	// 레벨에 한 개 놓인 발사 이펙트 액터를 미리 찾아 캐시
	FireFX = static_cast<CannonFireFX*>(FPGameplayStatics::GetActorOfClass(GetWorld(), "CannonFireFX"));

	// 시작 시 bReflectionOn 상태(기본 Off)를 반사 평면에 적용
	std::vector<FPActor*> ReflectionFloors;
	FPGameplayStatics::GetAllActorsOfClass(GetWorld(), "AReflectionFloor", ReflectionFloors);
	for (FPActor* Actor : ReflectionFloors) static_cast<AReflectionFloor*>(Actor)->SetReflectionActive(bReflectionOn);
}

void GameController::Tick()
{
	if (bAutoFire)
	{
		AutoFireTimer += GetWorld()->GetGameTimer()->DeltaTime();
		while (AutoFireTimer >= AutoFireInterval)
		{
			AutoFireTimer -= AutoFireInterval;
			FireEffectOnAllCubes();
		}
	}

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

void GameController::FireEffect(FInputValue Value)
{
	FireEffectOnAllCubes();
}

void GameController::ToggleAutoFire(FInputValue Value)
{
	bAutoFire = !bAutoFire;
	AutoFireTimer = 0.0f;
}

void GameController::ToggleReflection(FInputValue Value)
{
	bReflectionOn = !bReflectionOn;

	std::vector<FPActor*> ReflectionFloors;
	FPGameplayStatics::GetAllActorsOfClass(GetWorld(), "AReflectionFloor", ReflectionFloors);
	for (FPActor* Actor : ReflectionFloors) static_cast<AReflectionFloor*>(Actor)->SetReflectionActive(bReflectionOn);
}

void GameController::FireEffectOnAllCubes()
{
	if (FireFX == nullptr) return;

	const FPVector3 Up(0.0f, 1.0f, 0.0f);	// 위쪽으로 발사
	const float CubeHalfHeight = 0.5f;		// 공용 Cube_StaticMesh : 중심 기준 -0.5 ~ 0.5 (피벗이 중심이라 윗면까지 +0.5 더함)

	std::vector<FPActor*> Cubes;
	FPGameplayStatics::GetAllActorsOfClass(GetWorld(), "ACube", Cubes);
	for (FPActor* Actor : Cubes)
	{
		FPVector3 TopFace = Actor->GetActorLocation() + Up * CubeHalfHeight;
		FireFX->Fire(TopFace, Up);
	}
}
