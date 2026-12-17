#pragma once

#include "ForestPearlEngine/Object/Actor.h"
#include <vector>

class FPDecalComponent;
class FPMaterialInterface;

class HitIndicator : public FPActor
{
	enum class State { Inactive, Preview, Flying };
	struct Slot
	{
		FPDecalComponent* Decal;
		unsigned Id = 0;
		State Phase = State::Inactive;
	};
	std::vector<Slot> Pool;
	unsigned Serial = 0;
	FPMaterialInterface* Material = nullptr;
	FPSceneComponent* Root = nullptr;
	void Expand();
public:
	~HitIndicator() override;
	void Initialize() override;
	void BeginPlay() override {}
	unsigned Preview(const FPVector3& Spot);
	void UpdateMark(unsigned Id, float Progress, bool Flying);
	void Release(unsigned Id);
	void Reset();
};
