#include "Axis.h"
#include "ForestPearlEngine/FPGizmoAxisComponent.h"

void Axis::Initialize()
{
	AxisComponent = new FPGizmoAxisComponent(this, "Axis");
	SetRootComponent((FPSceneComponent*)AxisComponent);
}

void Axis::BeginPlay()
{
}

void Axis::Tick()
{
	__super::Tick();
}
