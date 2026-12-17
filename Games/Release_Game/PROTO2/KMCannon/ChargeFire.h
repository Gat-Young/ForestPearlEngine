#pragma once
#include "TargetFire.h"

class HitIndicator;

namespace ChargeFire
{
	struct Volley
	{
		std::vector<TargetFire::PlannedShot> Shots;
		HitIndicator* Marks = nullptr;
		unsigned AreaId = 0;
		size_t Next = 0;		//순차 발사 중 다음에 쏠 Shots 칸
		float Wait = 0.0f;		//다음 발까지 남은 시간 (초)
		bool bFiring = false;	//순차 발사 중 (BeginFire 뒤 · 다 쏘기 전)
	};

	int LockTowardTarget(ShipModel& Self, const FPVector3& Target, Volley& V);
	void Charge(const Volley& V, float Progress);
	int Validate(ShipModel& Self, Volley& V);
	void Cancel(Volley& V);
	//순차 발사 : BeginFire 가 순서를 무작위로 섞고 첫 발을 쏨, 이후 UpdateFire 를 프레임마다 불러 나머지를 SequenceInterval 간격으로 쏨
	//  다 쏘면 (또는 Cancel 하면) 예고 원을 놓음. 쏜 발 수를 돌려줌
	int BeginFire(ShipModel& Self, Volley& V);
	int UpdateFire(ShipModel& Self, Volley& V, float DeltaTime);
	inline bool IsFiring(const Volley& V) { return V.bFiring; }
}
