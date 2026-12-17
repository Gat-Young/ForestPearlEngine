#pragma once
#include "ForestPearlEngine/Define/FPMath.h"
#include <vector>

class ShipModel;
namespace TargetFire
{
	struct Edge
	{
		FPVector3 Start, Velocity;
		float Duration = 0;
	};

	struct Preview
	{
		FPVector3 Origin;
		Edge Left, Right;
		bool HasShots = false;
		bool Hit = false;
		bool OutOfRange = false;
	};

	bool GetPreview(ShipModel& Self, const FPVector3& Target, const std::vector<ShipModel*>& Enemies, Preview& Out);
	int Fire(ShipModel& Self, const FPVector3& Target);
	float AimLimit(ShipModel& Self);
}
