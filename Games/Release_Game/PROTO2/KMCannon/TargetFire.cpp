#include "TargetFire.h"
#include "ShipModel.h"
#include "CannonBall.h"
#include "ForestPearlEngine/FTransform.h"
#include <algorithm>
#include <vector>
#include <cstdlib>
#include <cmath>

namespace
{
	const float TARGET_SPREAD = 0.04f;	//타겟 모드 산포 : 거리 × 이 값 = 원 반지름 (30 m → 1.2 m)

	//Pos 에서 쏴서 Aim 에 떨어지는 방향 (낮은 쪽 포물선). 닿을 수 없으면 45° (가장 멀리)
	FPVector3 BallisticDir(const FPVector3& Pos, const FPVector3& Aim, float V, float G)
	{
		FPVector3 H = Aim - Pos;	H.y = 0;
		float X = H.Length(), Y = Aim.y - Pos.y;
		if (X < 0.001f) return FPVector3(0, 1, 0);
		float Disc = V * V * V * V - G * (G * X * X + 2.0f * Y * V * V);
		float Ang = Disc < 0 ? 0.7854f : atanf((V * V - sqrtf(Disc)) / (G * X));
		return H * (cosf(Ang) / X) + FPVector3(0, sinf(Ang), 0);
	}

	float Rand01() { return rand() / (float)RAND_MAX; }

	//Target 쪽으로 쏠 포. -1 = 뒤 (베럴 몫)
	int Pick(ShipModel& Self, const FPVector3& Target, std::vector<const ShipModel::Muzzle*>& Out)
	{
		Out.clear();
		const std::vector<ShipModel::Muzzle>& All = Self.GetMuzzles();
		if (All.empty()) return 0;
		FPVector3 L = Self.ToLocal(Target);
		float Deg = fabsf(atan2f(L.x, L.z)) * 180.0f / 3.14159265f;
		if (Deg > 135.0f) return -1;	//뒤 = 베럴 4개 (아직 없음)

		bool bLeft = L.x < 0.0f;		//앞 타겟도 타겟이 있는 쪽 뱃전
		for (const ShipModel::Muzzle& M : All)
			if ((M.Pos.x < 0.0f) == bLeft) Out.push_back(&M);
		if (Deg < 45.0f)
		{
			//앞 : 뱃머리(+z) 쪽 절반만
			std::sort(Out.begin(), Out.end(), [](const ShipModel::Muzzle* a, const ShipModel::Muzzle* b) { return a->Pos.z > b->Pos.z; });
			Out.resize((Out.size() + 1) / 2);
		}
		return (int)Out.size();
	}
}

int TargetFire::Count(ShipModel& Self, const FPVector3& Target)
{
	std::vector<const ShipModel::Muzzle*> P;
	return Pick(Self, Target, P);
}

bool TargetFire::GetArc(ShipModel& Self, const FPVector3& From, const FPVector3& Target, FPVector3& OutVel)
{
	std::vector<const ShipModel::Muzzle*> P;
	if (Pick(Self, Target, P) <= 0) return false;
	float V = CannonBall::GetSpeed();
	OutVel = BallisticDir(From, Target, V, CannonBall::GetGravity()) * V;
	return true;
}

int TargetFire::Fire(ShipModel& Self, const FPVector3& Target, bool bLight)
{
	std::vector<const ShipModel::Muzzle*> P;
	int N = Pick(Self, Target, P);
	if (N <= 0) return N;

	FTransform Ship = Self.GetActorTransform();
	float V = CannonBall::GetSpeed(), G = CannonBall::GetGravity();
	for (const ShipModel::Muzzle* M : P)
	{
		FPVector3 Pos, Dir;
		Self.MuzzleWorld(Ship, *M, Pos, Dir);

		//산포 : 타겟 둘레 원 안 무작위 점
		FPVector3 H = Target - Pos;	H.y = 0;
		float R = H.Length() * TARGET_SPREAD * sqrtf(Rand01()), A = Rand01() * 6.2832f;
		FPVector3 Aim = Target + FPVector3(cosf(A) * R, 0, sinf(A) * R);

		Self.Shoot(Pos, BallisticDir(Pos, Aim, V, G), bLight);
	}
	return N;
}
