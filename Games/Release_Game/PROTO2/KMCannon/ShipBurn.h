#pragma once
#include <vector>
#include "ForestPearlEngine/Define/FPMath.h"
#include "ForestPearlEngine/FTransform.h"

class CannonFireFX;

//맞은 자리에 붙는 불 : 배 기준 자리로 기억해서 배가 움직이고 돌아도 같은 자리에서 탐
//  ShipModel 이 멤버로 들고 OnHit 에서 Add, Tick 에서 Tick, 숨길 때 Clear
class ShipBurn
{
public:
	void Add(const FPVector3& Local);	//Local = 모델 기준 자리 (ShipModel::ToLocal)
	void Tick(float DeltaTime, const FTransform& Ship, CannonFireFX* FireFX);	//남은 시간 줄이고 붙은 자리마다 불 · 연기 뿜기
	void Clear() { Spots.clear(); }

private:
	struct Spot { FPVector3 Local; float T; };	//T = 남은 시간 (초)
	std::vector<Spot> Spots;
};
