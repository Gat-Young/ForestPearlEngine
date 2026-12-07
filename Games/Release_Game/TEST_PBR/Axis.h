#pragma once
#include "ForestPearlEngine/Object/Actor.h"

class FPGizmoAxisComponent;

// 월드 원점에 X(빨강)/Y(초록)/Z(파랑) 축을 그려주는 디버그용 Actor
class Axis : public FPActor
{
private:
	FPGizmoAxisComponent* AxisComponent;

public:
	virtual void Initialize() override;
	virtual void BeginPlay() override;
	virtual void Tick() override;
};
