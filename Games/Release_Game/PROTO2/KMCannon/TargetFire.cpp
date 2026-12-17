#include "TargetFire.h"
#include "ShipModel.h"
#include <algorithm>
#include <cmath>
#include <random>

float TargetFire::AimLimit(ShipModel& Self)
{
	float Limit = 0;
	auto T = Self.GetActorTransform();
	for (const auto& M : Self.GetMuzzles())
	{
		FPVector3 Pos, Dir;
		Self.MuzzleWorld(T, M, Pos, Dir);
		auto H = Pos - T.Location;
		H.y = 0;
		const auto& C = Self.CannonConfig(Self.GetMuzzleAttackDirection(M));
		float G = CannonBall::GetGravity(), V = C.ProjectileSpeed;
		float Reach = V / G * sqrtf((std::max)(0.0f, V * V + 2 * G * (Pos.y - CannonBall::GetWaterY())));
		Limit = (std::max)(Limit, H.Length() + (std::min)(Reach, C.MaxRange));
	}
	return Limit + 1.0f;
}

namespace
{
	constexpr float EndWidthRatio = 1.4f;

	struct Broadside
	{
		EPlayerAttackDirection Side = EPlayerAttackDirection::None;
		FPVector3 Origin, Left, Right, EndLeft, EndRight;
		FPVector3 Axis;
		float LengthSq = 0;

		bool Setup(ShipModel& Self, const FPVector3& Target)
		{
			Side = Self.GetAttackDirection(Target - Self.GetActorLocation());
			if (!Self.GetAimRibbonSockets(Side, Origin, Left, Right)) return false;
			Axis = Right - Left;
			float HalfWidth = Axis.Length() * EndWidthRatio * 0.5f;
			Axis.y = 0;
			LengthSq = Dot(Axis, Axis);
			if (LengthSq <= 0.000001f) return false;
			auto Half = Axis.Normalize() * HalfWidth;
			EndLeft = Target - Half;
			EndRight = Target + Half;
			return true;
		}

		FPVector3 LandingPoint(const FPVector3& Pos) const
		{
			auto Offset = Pos - Left;
			Offset.y = 0;
			float U = std::clamp(Dot(Offset, Axis) / LengthSq, 0.0f, 1.0f);
			return EndLeft + (EndRight - EndLeft) * U;
		}
	};

	bool MakeEdge(const FPVector3& Start, const FPVector3& End, const FShipCannonConfig& C, TargetFire::Edge& Edge)
	{
		Edge.Start = Start;
		auto H = End - Start;
		H.y = 0;
		float Distance = H.Length();
		float V = C.ProjectileSpeed;
		if (V > 0 && Distance > 0.001f && CannonBall::CanReach(Start, End, V))
		{
			Edge.Velocity = CannonBall::ArcDir(Start, End, V) * V;
			auto Horizontal = Edge.Velocity;
			Horizontal.y = 0;
			Edge.Duration = Distance / (std::max)(Horizontal.Length(), 0.001f);
			return Distance <= C.MaxRange && Start.y >= CannonBall::GetWaterY();
		}
		// 도달할 수 없는 경계도 목표 폭까지 경고색으로 표시한다. 실제 발사에는 사용하지 않는다.
		float T = (std::max)(0.01f, Distance / (std::max)(V, 1.0f));
		Edge.Duration = T;
		Edge.Velocity = (End - Start) * (1.0f / T) + FPVector3(0, 0.5f * CannonBall::GetGravity() * T, 0);
		return false;
	}

	bool PredictHit(const std::vector<ShipModel*>& Enemies, ETeam Team, const FPVector3& Pos, const FPVector3& Velocity)
	{
		FPVector3 Spot;
		float Time;
		if (Enemies.empty() || !CannonBall::Landing(Pos, Velocity, Spot, Time)) return false;
		FPVector3 From = Pos;
		for (float t = 0; t < Time;)
		{
			t = (std::min)(t + 1.0f / 60, Time);
			auto To = CannonBall::Position(Pos, Velocity, t);
			float Fraction;
			EShipHitFace Face;
			if (CannonBall::Sweep(Enemies, Team, From, To, Fraction, Face)) return true;
			From = To;
		}
		return false;
	}

	template<class Func>
	void ForEachMuzzle(ShipModel& Self, const Broadside& Area, Func Visit)
	{
		const auto& All = Self.GetMuzzles();
		const auto T = Self.GetActorTransform();
		for (int i = 0; i < (int)All.size(); ++i)
		{
			if (Self.GetMuzzleAttackDirection(All[i]) != Area.Side || !Self.Ready(i)) continue;
			FPVector3 Pos, Dir;
			Self.MuzzleWorld(T, All[i], Pos, Dir);
			Visit(i, Pos, Area.LandingPoint(Pos));
		}
	}
}

bool TargetFire::GetPreview(ShipModel& Self, const FPVector3& Target, const std::vector<ShipModel*>& Enemies, Preview& Out)
{
	Out = {};
	Broadside Area;
	if (!Area.Setup(Self, Target)) return false;
	Out.Origin = Area.Origin;
	const auto& C = Self.CannonConfig(Area.Side);
	bool LeftValid = MakeEdge(Area.Left, Area.EndLeft, C, Out.Left);
	bool RightValid = MakeEdge(Area.Right, Area.EndRight, C, Out.Right);
	bool Ready = false;
	ForEachMuzzle(Self, Area, [&](int Index, const FPVector3& Start, const FPVector3& Point)
	{
		Ready = true;
		auto H = Point - Start;
		H.y = 0;
		if (H.Length() > C.MaxRange || !CannonBall::CanReach(Start, Point, C.ProjectileSpeed))
		{
			Out.OutOfRange = true;
			return;
		}
		FPVector3 Pos, Dir;
		if (Out.Hit || !Self.Solve(Index, Point, Pos, Dir)) return;
		Out.HasShots = true;
		Out.Hit = PredictHit(Enemies, Self.GetTeam(), Pos, Dir * C.ProjectileSpeed);
	});
	Out.OutOfRange = Ready && (!LeftValid || !RightValid || (!Out.HasShots && Out.OutOfRange));
	return true;
}

void TargetFire::CollectShots(ShipModel& Self, const FPVector3& Target, std::vector<PlannedShot>& Out, bool bRequireSpread)
{
	Out.clear();
	auto AddShot = [&](int Index, const FPVector3& Point)
	{
		FPVector3 Pos, Dir;
		if (Self.Solve(Index, Point, Pos, Dir)) Out.push_back({ Index, Point });
	};

	Broadside Area;
	if (Area.Setup(Self, Target))
	{
		ForEachMuzzle(Self, Area, [&](int Index, const FPVector3&, const FPVector3& Point)
		{
			AddShot(Index, Point);
		});
		return;
	}

	if (bRequireSpread) return;
	const auto Side = Self.GetAttackDirection(Target - Self.GetActorLocation());
	const auto& Muzzles = Self.GetMuzzles();
	for (int i = 0; i < static_cast<int>(Muzzles.size()); ++i)
	{
		if (Self.GetMuzzleAttackDirection(Muzzles[i]) == Side) AddShot(i, Target);
	}
}

void TargetFire::ShuffleShots(std::vector<PlannedShot>& Shots)
{
	static std::mt19937 Engine{ std::random_device{}() };
	std::shuffle(Shots.begin(), Shots.end(), Engine);
}

int TargetFire::Fire(ShipModel& Self, const FPVector3& Target)
{
	Broadside Area;
	if (!Area.Setup(Self, Target)) return Self.FireAt(Target);
	int Count = 0;
	ForEachMuzzle(Self, Area, [&](int Index, const FPVector3&, const FPVector3& Point)
	{
		if (Self.TryFireMuzzle(Index, &Point)) ++Count;
	});
	return Count;
}
