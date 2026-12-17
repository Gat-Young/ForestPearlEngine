#include "FPBuoyancyComponent.h"
#include "FPOceanMaterial.h"
#include "FPOceanMath.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace
{
    constexpr float Gravity = 9.81f;
    constexpr float WaterDensity = 1025.0f;
    constexpr float Step = 1.0f / 120.0f;
    constexpr float DampingRatio = 0.8f;

    float TriangleAreaXZ(const std::array<FPVector3, 3>& P)
    {
        return 0.5f * std::abs(Cross(P[1] - P[0], P[2] - P[0]).y);
    }

    FPQuaternion AnglesToTilt(FPVector2 Angles)
    {
        return FromEuler({RadToDeg(Angles.x), 0, RadToDeg(Angles.y)});
    }

    void ConstrainAxis(float& Angle, float& Speed, float Limit)
    {
        Angle = Clamp(Angle, -Limit, Limit);
        if ((Angle >= Limit && Speed > 0) || (Angle <= -Limit && Speed < 0))
            Speed = 0;
    }
}

std::array<FPVector3, 3> FPBuoyancyComponent::GetLocalPointPositions() const
{
    std::array<FPVector3, 3> Positions;
    FPVector3 Center{};
    for (size_t i = 0; i < Positions.size(); ++i)
    {
        const auto& P = Points[i];
        Positions[i] = P.BaseLocalPosition + FPVector3{P.OffsetX, 0, P.OffsetZ};
        Center = Center + Positions[i];
    }
    Center = Center * (1.0f / Positions.size());
    for (auto& P : Positions)
    {
        P.x += (P.x - Center.x) * (PointScale - 1.0f);
        P.z += (P.z - Center.z) * (PointScale - 1.0f);
    }
    return Positions;
}

void FPBuoyancyComponent::ClearBuoyancyPoints()
{
    Points = {};
    bHasBuoyancyPoints = false;
    ResetMotion();
}

void FPBuoyancyComponent::ResetMotion()
{
    Remainder = VerticalSpeed = 0;
    Angles = AngularSpeed = {};
}

bool FPBuoyancyComponent::CalculateBuoyancy(float Seconds, float DeltaTime, FPVector3& OutRotation, float& OutHeightChange)
{
    OutHeightChange = 0;
    OutRotation = FPVector3(0.0f, 0.0f, 0.0f);
    if (!bHasBuoyancyPoints || !OceanMaterial)
    {
        ResetMotion();
        return false;
    }

    const FTransform Ship = Owner->GetActorTransform();

    std::array<FPVector3, 3> Base, Arms;
    const auto Positions = GetLocalPointPositions();
    for (size_t i = 0; i < Arms.size(); ++i)
    {
        const auto& P = Points[i];
        Base[i] = P.BaseLocalPosition * Ship.Scale;
        Arms[i] = (Positions[i] - CenterOfMass) * Ship.Scale;
    }
    const float BaseArea = TriangleAreaXZ(Base);
    if (BaseArea < 1e-6f || ReferenceDraft <= 0)
    {
        ResetMotion();
        return false;
    }
    const float Mass = WaterDensity * BaseArea * ReferenceDraft;
    const float Length = std::abs(Base[0].z - Base[1].z);
    const float Beam = std::abs(Base[2].x - Base[1].x);
    const float DraftSq = ReferenceDraft * ReferenceDraft;
    const float PitchInertia = Mass * (Length * Length + DraftSq) / 12 * InertiaScale.x;
    const float RollInertia = Mass * (Beam * Beam + DraftSq) / 12 * InertiaScale.y;
    const FPVector3 PivotWorld = Ship.Location + Rotate(Ship.QuaternionRotation, Pivot * Ship.Scale);
    const FPVector3 CenterArm = (CenterOfMass - Pivot) * Ship.Scale;

    const float MaxPitch = DegToRad(MaxPitchDegrees);
    const float MaxRoll = DegToRad(MaxRollDegrees);
    ConstrainAxis(Angles.x, AngularSpeed.x, MaxPitch);
    ConstrainAxis(Angles.y, AngularSpeed.y, MaxRoll);

    auto TotalTilt = AnglesToTilt(Angles);
    FPVector3 Center = PivotWorld + Rotate(Ship.QuaternionRotation * TotalTilt, CenterArm);
    // Limit catch-up after a breakpoint or a stalled frame.
    Remainder += Clamp(DeltaTime, 0, 0.25f);
    while (Remainder >= Step)
    {
        Remainder -= Step;
        const float Time = Seconds - Remainder;
        const auto Rotation = Ship.QuaternionRotation * TotalTilt;
        const auto PitchAxis = Rotate(Ship.QuaternionRotation, {1, 0, 0});
        const auto RollAxis = Rotate(Rotation, {0, 0, 1});
        const auto Omega = PitchAxis * AngularSpeed.x + RollAxis * AngularSpeed.y;
        std::array<FPVector3, 3> R;
        for (size_t i = 0; i < R.size(); ++i) R[i] = Rotate(Rotation, Arms[i]);
        const float Stiffness = WaterDensity * Gravity * TriangleAreaXZ(R) / 3;
        const float Damping = 2 * DampingRatio * std::sqrt(Stiffness * Mass / 3);

        float ForceY = -Mass * Gravity;
        FPVector3 Torque;
        for (size_t i = 0; i < R.size(); ++i)
        {
            const auto Point = Center + R[i];
            const float WaterY = FPOceanMath::SampleSurfaceHeight(*OceanMaterial, Point, Time);
            const float Depth = WaterY - Point.y;
            if (Depth <= 0) continue;
            const float WaterSpeed = (WaterY - FPOceanMath::SampleSurfaceHeight(*OceanMaterial, Point, Time - Step)) / Step;
            const float RelativeSpeed = VerticalSpeed + Cross(Omega, R[i]).y - WaterSpeed;
            const float WetFraction = (std::min)(Depth / ReferenceDraft, 1.0f);
            const float Lift = (std::max)(0.0f, Stiffness * Depth - Damping * WetFraction * RelativeSpeed);
            ForceY += Lift;
            Torque = Torque + Cross(R[i], {0, Lift, 0});
        }

        VerticalSpeed += Step * ForceY / Mass;
        Center.y += Step * VerticalSpeed;
        AngularSpeed.x += Step * Dot(Torque, PitchAxis) / PitchInertia;
        AngularSpeed.y += Step * Dot(Torque, RollAxis) / RollInertia;
        Angles.x += Step * AngularSpeed.x;
        Angles.y += Step * AngularSpeed.y;
        ConstrainAxis(Angles.x, AngularSpeed.x, MaxPitch);
        ConstrainAxis(Angles.y, AngularSpeed.y, MaxRoll);
        TotalTilt = AnglesToTilt(Angles);
        const auto CenterOffset = Rotate(Ship.QuaternionRotation * TotalTilt, CenterArm);
        Center.x = PivotWorld.x + CenterOffset.x;
        Center.z = PivotWorld.z + CenterOffset.z;
    }
    OutHeightChange = Center.y - PivotWorld.y - Rotate(Ship.QuaternionRotation * TotalTilt, CenterArm).y;
    // 부력 물리가 만든 자세만 돌려줌 (조향 · 피격 회전은 호출한 쪽이 따로 합성함). 부력 토크는 Y 축 힘뿐이라 Yaw 는 항상 0
    OutRotation = FPVector3(RadToDeg(Angles.x), 0.0f, RadToDeg(Angles.y));
    return true;
}
