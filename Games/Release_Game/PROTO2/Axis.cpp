#include "Axis.h"
#include "ForestPearlEngine/FPAController.h"
#include "ForestPearlEngine/InputValue.h"
#include "ForestPearlEngine/Object/Components/InputComponent.h"
#include "ForestPearlEngine/FPGameTimer.h"
#include "ForestPearlEngine/FPWorld.h"
#include "ForestPearlEngine/FPGizmoAxisComponent.h"

void Axis::Initialize()
{
	AxisComponets = new FPGizmoAxisComponent(this, "Axis");

	SetRootComponent((FPSceneComponent*)AxisComponets);

	AxisComponets->SetActive(false);	//시작할 때 끔 (F3 으로 켬)
}

void Axis::BeginPlay()
{
}

void Axis::Tick()
{
	__super::Tick();
}

void Axis::SetActiveViewHelp(struct FInputValue Value)
{
	std::cout << "F3 : ";
	bShow = !(bShow);
	std::cout << bShow << "\n";
	AxisComponets->SetActive(bShow);
}