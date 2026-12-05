#include "GameController.h"
#include "ForestPearlEngine/Object/Components/InputComponent.h"
#include "ForestPearlEngine/Utility/FPGameplayStatics.h"
#include "ForestPearlEngine/FPWorld.h"
#include "ASkySphere.h"
#include "ASkyLight.h"
#include "AOcean.h"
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

	// F1 : SkySphere/환경광 Toggle, F2 : Ocean Bump Toggle (단순 Trigger라 Swizzle/Negative는 의미 없음)
	FModifyInfo ModifyInfoTrigger = { ESwizzle::XYZ , ENegative::Positive };
	GetInputComponent().AddMappingKey("IA_ToggleSkySphere", VK_F1, ModifyInfoTrigger);
	GetInputComponent().BindMethod("IA_ToggleSkySphere", this, EKeyState::Down, &GameController::ToggleSkySphere);

	GetInputComponent().AddMappingKey("IA_ToggleOceanBump", VK_F2, ModifyInfoTrigger);
	GetInputComponent().BindMethod("IA_ToggleOceanBump", this, EKeyState::Down, &GameController::ToggleOceanBump);

	// F3 : Wave/Param은 그대로 두고 Bump 텍스처만 On/Off
	GetInputComponent().AddMappingKey("IA_ToggleOceanBumpTexture", VK_F3, ModifyInfoTrigger);
	GetInputComponent().BindMethod("IA_ToggleOceanBumpTexture", this, EKeyState::Down, &GameController::ToggleOceanBumpTexture);

	// F4 : Ocean의 Shadow(그림자 드리우기) On/Off
	GetInputComponent().AddMappingKey("IA_ToggleOceanShadow", VK_F4, ModifyInfoTrigger);
	GetInputComponent().BindMethod("IA_ToggleOceanShadow", this, EKeyState::Down, &GameController::ToggleOceanShadow);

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

void GameController::ToggleSkySphere(FInputValue Value)
{
	bUseCustomEnvironment = !bUseCustomEnvironment;

	std::vector<FPActor*> SkySpheres;
	FPGameplayStatics::GetAllActorsOfClass(GetWorld(), "ASkySphere", SkySpheres);
	for (FPActor* Actor : SkySpheres) static_cast<ASkySphere*>(Actor)->SetUseCustomEnvironment(bUseCustomEnvironment);

	std::vector<FPActor*> SkyLights;
	FPGameplayStatics::GetAllActorsOfClass(GetWorld(), "ASkyLight", SkyLights);
	for (FPActor* Actor : SkyLights) static_cast<ASkyLight*>(Actor)->SetUseCustomEnvironment(bUseCustomEnvironment);
}

void GameController::ToggleOceanBump(FInputValue Value)
{
	bOceanBumpEnabled = !bOceanBumpEnabled;
	bOceanBumpTextureEnabled = bOceanBumpEnabled;	// SetBumpEnabled가 내부적으로 Bump 텍스처 상태도 함께 바꾸므로 동기화

	std::vector<FPActor*> Oceans;
	FPGameplayStatics::GetAllActorsOfClass(GetWorld(), "AOcean", Oceans);
	for (FPActor* Actor : Oceans) static_cast<AOcean*>(Actor)->SetBumpEnabled(bOceanBumpEnabled);
}

void GameController::ToggleOceanBumpTexture(FInputValue Value)
{
	bOceanBumpTextureEnabled = !bOceanBumpTextureEnabled;

	std::vector<FPActor*> Oceans;
	FPGameplayStatics::GetAllActorsOfClass(GetWorld(), "AOcean", Oceans);
	for (FPActor* Actor : Oceans) static_cast<AOcean*>(Actor)->SetBumpTextureEnabled(bOceanBumpTextureEnabled);
}

void GameController::ToggleOceanShadow(FInputValue Value)
{
	bOceanCastShadowEnabled = !bOceanCastShadowEnabled;

	std::vector<FPActor*> Oceans;
	FPGameplayStatics::GetAllActorsOfClass(GetWorld(), "AOcean", Oceans);
	for (FPActor* Actor : Oceans) static_cast<AOcean*>(Actor)->SetCastShadow(bOceanCastShadowEnabled);
}
