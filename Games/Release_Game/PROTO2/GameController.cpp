#include "GameController.h"
#include "ForestPearlEngine/FPGameInstance.h"
#include "ForestPearlEngine/FPAssetManager.h"
#include "ForestPearlEngine/FPCameraRenderProxyList.h"
#include "ForestPearlEngine/FPMaterialInterface.h"
#include "ForestPearlEngine/Object/Components/InputComponent.h"
#include "ForestPearlEngine/Object/FPPawn.h"
#include "ForestPearlEngine/Utility/FPGameplayStatics.h"

//Fill/ Cull을 위해 엔진을 가져온
#include "ForestPearlEngine/ForestPearlEngine.h"

//UI 처리
#include "UI.h"
#include "Axis.h"
#include "Grid.h"

//Directional Light 변경
#include "ADirectionalLight.h"

//BumpWater(AWater) <-> Ocean(AOcean) 토글, Ocean 평평화 토글
#include "AWater.h"
#include "AOcean.h"

//KM

#include <iostream>

namespace
{
	// PROTO2 uses one active view. Never pick a camera by registration order.
	FPMaterialInterface* EnsureActivePostProcess()
	{
		auto& Game = FPGameInstance::Get();
		auto* Cameras = static_cast<FPCameraRenderProxyList*>(Game.GetCameraList());
		if (!Cameras) return nullptr;

		FPMaterialInterface** Slot = nullptr;
		for (const auto& Camera : Cameras->GetRenderList())
		{
			if (!Camera || !Camera->Active || !*Camera->Active || !Camera->PostProcessMaterial) continue;
			if (Slot) return nullptr;
			Slot = Camera->PostProcessMaterial;
		}
		if (!Slot) return nullptr;

		// The slot belongs to the camera. Keep existing materials and never cache the proxy.
		if (!*Slot)
		{
			auto* Assets = static_cast<FPAssetManager*>(Game.GetAssetManager());
			if (!Assets || !Assets->HasMaterialData("PostProcessMaterial")) return nullptr;
			*Slot = Assets->MakeMaterial("PostProcessMaterial", true);
		}
		return *Slot;
	}
}

void GameController::Initialize()
{
	FModifyInfo ModifyInfoA = { ESwizzle::XYZ , ENegative::Negative };
	FModifyInfo ModifyInfoD = { ESwizzle::XYZ , ENegative::Positive };
	FModifyInfo ModifyInfoW = { ESwizzle::YZX , ENegative::Positive };
	FModifyInfo ModifyInfoS = { ESwizzle::YZX , ENegative::Negative };
	FModifyInfo ModifyInfoTriger = { ESwizzle::XYZ , ENegative::Positive };

	// 기획 키 배치 (GameFlow.html 3장)
	//  W A S D  : 배 이동             → Ship::Move (A D 회전 · W 앞 · S 카메라 정면으로)
	//  카메라 (화살표 · 마우스 · 휠 · Tab · F9) · 대포 (Enter + 1 ~ 6) : Input_Camera · Input_KMCannon 의 Setup (Ship::Initialize 에서 부름)
	//  Space · R · P · L · LShift 는 비워둠 (발포 · 돌진 · 새로 시작 · 이어하기 · 지뢰 용)
	GetInputComponent().AddMappingKey("IA_SetMoveTriangel", 'W', ModifyInfoW);
	GetInputComponent().AddMappingKey("IA_SetMoveTriangel", 'A', ModifyInfoA);
	GetInputComponent().AddMappingKey("IA_SetMoveTriangel", 'S', ModifyInfoS);
	GetInputComponent().AddMappingKey("IA_SetMoveTriangel", 'D', ModifyInfoD);

	// 게임패드 : 왼쪽 스틱 = 배 (오른쪽 스틱 = 카메라는 Input_Camera)
	GetInputComponent().AddMappingKey("IA_SetMoveTriangel", static_cast<USHORT>(XBOX_GAMEPAD::GAMEPAD_LSTICK), ModifyInfoD);

#ifdef _DEBUG
	// 디버그 토글 : Debug 빌드에서만 등록 → 전시(Release) 빌드에서 관람객이 눌러도 아무 일 없음
	GetInputComponent().AddMappingKey("IA_SetUITriangel", VK_F1, ModifyInfoTriger);
	GetInputComponent().AddMappingKey("IA_SetGrid", VK_F2, ModifyInfoTriger);
	GetInputComponent().AddMappingKey("IA_SetAxis", VK_F3, ModifyInfoTriger);
	GetInputComponent().AddMappingKey("IA_SetCullTriangel", VK_F4, ModifyInfoTriger);
	GetInputComponent().AddMappingKey("IA_SetDepthStencilBuffer", VK_F5, ModifyInfoTriger);
	GetInputComponent().AddMappingKey("IA_SetNormalLine", VK_F6, ModifyInfoTriger);
	GetInputComponent().AddMappingKey("IA_SetDirectionLightColor", VK_F7, ModifyInfoTriger);
	GetInputComponent().AddMappingKey("IA_SetFillTriangel", VK_F12, ModifyInfoTriger);	// 와이어프레임 : F10/F11은 Ocean/BumpWater 토글·평평화용으로 써서 F12 로 옮김
#endif

	GetInputComponent().AddMappingKey("IA_ToggleBloom", 'B', ModifyInfoTriger);
	GetInputComponent().BindMethod("IA_ToggleBloom", this, EKeyState::Down, &GameController::ToggleBloom);

	GetInputComponent().AddMappingKey("IA_CycleWaveMode", 'U', ModifyInfoTriger);
	GetInputComponent().BindMethod("IA_CycleWaveMode", this, EKeyState::Down, &GameController::CycleWaveMode);

	// F11 : 현재 BumpWater(AWater) <-> Ocean(AOcean) 토글 (전시 중에도 쓰는 기능이라 Debug 전용이 아님)
	GetInputComponent().AddMappingKey("IA_ToggleWaterOcean", VK_F11, ModifyInfoTriger);
	GetInputComponent().BindMethod("IA_ToggleWaterOcean", this, EKeyState::Down, &GameController::ToggleWaterOcean);

	// F10 : Ocean을 평평하게(Bump/Wave Off) 토글
	GetInputComponent().AddMappingKey("IA_ToggleOceanFlat", VK_F10, ModifyInfoTriger);
	GetInputComponent().BindMethod("IA_ToggleOceanFlat", this, EKeyState::Down, &GameController::ToggleOceanFlat);

	//D-PAD LEFT/RIGHT Posses 전환
	GetInputComponent().AddMappingKey("IA_NextActor", static_cast<USHORT>(XBOX_GAMEPAD::GAMEPAD_DPAD_RIGHT), ModifyInfoTriger); //RIGHT
	GetInputComponent().AddMappingKey("IA_PrevActor", static_cast<USHORT>(XBOX_GAMEPAD::GAMEPAD_DPAD_LEFT), ModifyInfoTriger); //LEFT

	//Posses 바인딩
	GetInputComponent().BindMethod("IA_NextActor", this, EKeyState::Down, &GameController::NextPawn);
	GetInputComponent().BindMethod("IA_PrevActor", this, EKeyState::Down, &GameController::PrevPawn);

	//Fill / Cull 바인딩
	GetInputComponent().BindMethod("IA_SetFillTriangel", this, EKeyState::Down, &GameController::SetFillTriangel);
	GetInputComponent().BindMethod("IA_SetCullTriangel", this, EKeyState::Down, &GameController::SetCullTriangle);

	//UI
	GetInputComponent().BindMethod("IA_SetUITriangel", this, EKeyState::Down, &GameController::SetActiveViewHelp);
	GetInputComponent().BindMethod("IA_SetDepthStencilBuffer", this, EKeyState::Down, &GameController::SetActiveDepthStencilBuffer);
	GetInputComponent().BindMethod("IA_SetGrid", this, EKeyState::Down, &GameController::SetGridOn);
	GetInputComponent().BindMethod("IA_SetAxis", this, EKeyState::Down, &GameController::SetAxisOn);
	GetInputComponent().BindMethod("IA_SetNormalLine", this, EKeyState::Down, &GameController::SetNormalLine);

	//Direction Light 바인딩
	GetInputComponent().BindMethod("IA_SetDirectionLightColor", this, EKeyState::Down, &GameController::SetDirectionalLight);


	__super::Initialize();
}

void GameController::BeginPlay()
{
	__super::BeginPlay();
	EnsureActivePostProcess();
	ControllPawn.push_back(static_cast<FPPawn*>(FPGameplayStatics::GetActorOfClass(GetWorld(), "Ship")));
	ControllPawnSize = ControllPawn.size();

	// 시작 상태 : 현재 쓰이던 BumpWater(AWater)를 보여주고, 새로 추가된 Ocean(AOcean)은 숨김 (F11로 토글)
	std::vector<FPActor*> WaterActors;
	FPGameplayStatics::GetAllActorsOfClass(GetWorld(), "AWater", WaterActors);
	for (FPActor* Actor : WaterActors)
	{
		static_cast<AWater*>(Actor)->SetWaterVisible(!bShowOcean);
	}
	WaterActors.clear();

	std::vector<FPActor*> OceanActors;
	FPGameplayStatics::GetAllActorsOfClass(GetWorld(), "AOcean", OceanActors);
	for (FPActor* Actor : OceanActors)
	{
		static_cast<AOcean*>(Actor)->SetOceanVisible(bShowOcean);
	}
	OceanActors.clear();
}

void GameController::Tick()
{
	__super::Tick();
}

void GameController::NextPawn(FInputValue value)
{
	ControllPawnIndex++;
	ControllPawnIndex %= ControllPawnSize;
	Possess(ControllPawn[ControllPawnIndex]);
}

void GameController::PrevPawn(FInputValue value)
{
	ControllPawnIndex--;
	if (ControllPawnIndex < 0)
	{
		ControllPawnIndex = ControllPawnSize - 1;
	}
	Possess(ControllPawn[ControllPawnIndex]);
}

void GameController::ToggleBloom(FInputValue)
{
	if (!(GetAsyncKeyState(VK_RSHIFT) & 0x8000)) return;
	auto* Material = EnsureActivePostProcess();
	float Enabled;
	if (!Material || !Material->GetParameter(FPShaderType::PS, "BloomConstBuffer", "BloomEnabled", Enabled)) return;

	const float Next = Enabled >= 0.5f ? 0.0f : 1.0f;
	if (Material->SetParameter(FPShaderType::PS, "BloomConstBuffer", "BloomEnabled", Next))
		std::cout << "[Bloom] " << (Next ? "ON" : "OFF") << std::endl;
}

void GameController::SetFillTriangel(FInputValue Value)
{
	bisFill = !bisFill;
	std::cout << "Controller" << bisFill << "\n";
	ForestPearlEngine::GetGameEngine().SetbFill(bisFill);
	std::vector<FPActor*> ActorList;
	FPGameplayStatics::GetAllActorsOfClass(GetWorld(), "UI", ActorList);
	for (FPActor* Actor : ActorList)
	{
		UI* GameUI = static_cast<UI*>(Actor);
		GameUI->SetFill(Value);
	}
	ActorList.clear();
}

void GameController::SetCullTriangle(FInputValue Value)
{
	bisCull = !bisCull;
	ForestPearlEngine::GetGameEngine().SetbCull(bisCull);
	std::vector<FPActor*> ActorList;
	FPGameplayStatics::GetAllActorsOfClass(GetWorld(), "UI", ActorList);
	for (FPActor* Actor : ActorList)
	{
		UI* GameUI = static_cast<UI*>(Actor);
		GameUI->SetCull(Value);
	}
	ActorList.clear();
}

void GameController::SetActiveViewHelp(FInputValue Value)
{
	std::vector<FPActor*> ActorList;
	FPGameplayStatics::GetAllActorsOfClass(GetWorld(), "UI", ActorList);
	for (FPActor* Actor : ActorList)
	{
		UI* GameUI = static_cast<UI*>(Actor);
		GameUI->SetActiveViewHelp(Value);
	}
	ActorList.clear();
}

void GameController::SetActiveDepthStencilBuffer(FInputValue Value)
{
	std::vector<FPActor*> ActorList;
	FPGameplayStatics::GetAllActorsOfClass(GetWorld(), "UI", ActorList);
	for (FPActor* Actor : ActorList)
	{
		UI* GameUI = static_cast<UI*>(Actor);
		GameUI->SetActiveDepthStencilBuffer(Value);
	}
	ActorList.clear();
}

void GameController::SetGridOn(FInputValue Value)
{
	std::vector<FPActor*> ActorList;
	FPGameplayStatics::GetAllActorsOfClass(GetWorld(), "Grid", ActorList);
	for (FPActor* Actor : ActorList)
	{
		Grid* GameGrid = static_cast<Grid*>(Actor);
		GameGrid->SetActiveViewHelp(Value);
	}
	ActorList.clear();

	FPGameplayStatics::GetAllActorsOfClass(GetWorld(), "UI", ActorList);
	for (FPActor* Actor : ActorList)
	{
		UI* GameUI = static_cast<UI*>(Actor);
		GameUI->SetGridOn(Value);
	}
	ActorList.clear();
}

void GameController::SetAxisOn(FInputValue Value)
{
	std::vector<FPActor*> ActorList;
	FPGameplayStatics::GetAllActorsOfClass(GetWorld(), "Axis", ActorList);
	for (FPActor* Actor : ActorList)
	{
		Axis* GameAxis = static_cast<Axis*>(Actor);
		GameAxis->SetActiveViewHelp(Value);
	}
	ActorList.clear();

	FPGameplayStatics::GetAllActorsOfClass(GetWorld(), "UI", ActorList);
	for (FPActor* Actor : ActorList)
	{
		UI* GameUI = static_cast<UI*>(Actor);
		GameUI->SetAxisOn(Value);
	}
	ActorList.clear();
}

void GameController::SetNormalLine(FInputValue Value)
{
	bNormal = !bNormal;
	ForestPearlEngine::GetGameEngine().SetbNormal(bNormal);
	std::vector<FPActor*> ActorList;
	FPGameplayStatics::GetAllActorsOfClass(GetWorld(), "UI", ActorList);
	for (FPActor* Actor : ActorList)
	{
		UI* GameUI = static_cast<UI*>(Actor);
		GameUI->SetNormalLine(Value);
	}
	ActorList.clear();
}

void GameController::ToggleWaterOcean(FInputValue Value)
{
	bShowOcean = !bShowOcean;

	std::vector<FPActor*> WaterActors;
	FPGameplayStatics::GetAllActorsOfClass(GetWorld(), "AWater", WaterActors);
	for (FPActor* Actor : WaterActors)
	{
		static_cast<AWater*>(Actor)->SetWaterVisible(!bShowOcean);
	}
	WaterActors.clear();

	std::vector<FPActor*> OceanActors;
	FPGameplayStatics::GetAllActorsOfClass(GetWorld(), "AOcean", OceanActors);
	for (FPActor* Actor : OceanActors)
	{
		static_cast<AOcean*>(Actor)->SetOceanVisible(bShowOcean);
	}
	OceanActors.clear();
}

void GameController::CycleWaveMode(FInputValue Value)
{
	if ((GetAsyncKeyState(VK_RSHIFT) & 0x8000) == 0) return;

	if (!bShowOcean)
		ToggleWaterOcean(Value);
	else
	{
		switch (WaveMode)
		{
		case EOceanWaveMode::Rough: WaveMode = EOceanWaveMode::Medium; break;
		case EOceanWaveMode::Medium: WaveMode = EOceanWaveMode::Calm; break;
		case EOceanWaveMode::Calm: WaveMode = EOceanWaveMode::Rough; break;
		}
	}
	bOceanFlat = false;
	std::vector<FPActor*> Oceans;
	FPGameplayStatics::GetAllActorsOfClass(GetWorld(), "AOcean", Oceans);
	for (FPActor* Actor : Oceans)
		static_cast<AOcean*>(Actor)->SetWaveMode(WaveMode);
	const char* Name = WaveMode == EOceanWaveMode::Rough ? "Rough" :
		WaveMode == EOceanWaveMode::Medium ? "Medium" : "Calm";
	std::cout << "[Ocean] Wave mode: " << Name << std::endl;
}

void GameController::ToggleOceanFlat(FInputValue Value)
{
	bOceanFlat = !bOceanFlat;

	std::vector<FPActor*> OceanActors;
	FPGameplayStatics::GetAllActorsOfClass(GetWorld(), "AOcean", OceanActors);
	for (FPActor* Actor : OceanActors)
	{
		static_cast<AOcean*>(Actor)->SetBumpEnabled(!bOceanFlat);
	}
	OceanActors.clear();
}

void GameController::SetDirectionalLight(FInputValue Value)
{
	std::vector<FPActor*> ActorList;
	FPGameplayStatics::GetAllActorsOfClass(GetWorld(), "ADirectionalLight", ActorList);
	for (FPActor* Actor : ActorList)
	{
		ADirectionalLight* DirectionLight = static_cast<ADirectionalLight*>(Actor);
		DirectionLight->SetDirectionalLightColor();
	}
	ActorList.clear();

	FPGameplayStatics::GetAllActorsOfClass(GetWorld(), "UI", ActorList);
	for (FPActor* Actor : ActorList)
	{
		UI* GameUI = static_cast<UI*>(Actor);
		GameUI->SetDirectionalLightColor(Value);
	}
	ActorList.clear();
}
