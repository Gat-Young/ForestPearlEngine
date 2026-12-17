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
	struct PlannedShot
	{
		int Index;
		FPVector3 LandingPoint;
	};

	constexpr float SequenceInterval = 0.05f;	//순차 발사에서 포 한 발과 다음 발 사이의 간격 (초). 플레이어 · 적 공통

	void CollectShots(ShipModel& Self, const FPVector3& Target, std::vector<PlannedShot>& Out, bool bRequireSpread = false);
	void ShuffleShots(std::vector<PlannedShot>& Shots);	//순차 발사 순서를 무작위로 섞음
	int Fire(ShipModel& Self, const FPVector3& Target);
	float AimLimit(ShipModel& Self);
}
