#include "FPBuoyancyComponent.h"
#include "FPOceanComponent.h"

namespace
{
    using uint = uint32_t;
    using std::floor;
    #include "Assets/ShaderResource/OceanPhaseNoise.hlsli"

    // Same displacement as SampleGerstnerWave in OceanWave.hlsli.
    FPVector3 Displacement(const FPOceanComponent& Ocean, float X, float Z, float Seconds)
    {
        FPVector3 Sum;
        for (uint32_t i = 0; i < (std::min)(Ocean.GetWaveCount(), MaxOceanWaves); ++i)
        {
            const auto& Wave = Ocean.GetWave(i);
            const float Length = std::hypot(Wave.dx, Wave.dz);

            if (Length == 0 || Wave.Amplitude == 0) 
                continue;
            
            const float Dx = Wave.dx / Length, Dz = Wave.dz / Length;
            const float wavelength = (std::max)(Wave.Wavelength, 0.001f);
            const float K = 6.28318530718f / wavelength;
            const float omega = std::sqrt(9.81f * K);
            const auto envelope = SampleOceanAmplitude(X, Z, Dx, Dz, wavelength, Seconds * (0.5f * omega / K), i);
            const float amplitude = Wave.Amplitude * envelope.Scale;
            const auto noise = SampleOceanPhaseNoise(X, Z, wavelength, i);
            const float Phase = K * (Dx * X + Dz * Z) - omega * Seconds + Wave.Phase + noise.Offset;
            const float Horizontal = Wave.Steepness * amplitude * std::cos(Phase);
            
            Sum = Sum + FPVector3{Dx * Horizontal, amplitude * std::sin(Phase), Dz * Horizontal};
        }
        return Sum;
    }

    constexpr float Gravity = 9.81f;
    constexpr float WaterDensity = 1025.0f;
    constexpr float Step = 1.0f / 120.0f;
    constexpr float DampingRatio = 0.8f;

    struct WaterSurface
    {
        const FPOceanComponent& Ocean;
        FTransform Water;
        FPVector3 U, V;
        float Det;

        float HeightAt(const FPVector3& Target, float Seconds) const
        {
            const FPVector3 Delta = Target - Water.Location;
            FPVector3 Shift;
            float X = 0, Z = 0;
            // Invert horizontal Gerstner displacement in ocean-local coordinates.
            for (int i = 0; i <= 3; ++i)
            {
                const FPVector3 D = Delta - Shift;
                X = (D.x * V.z - D.z * V.x) / Det;
                Z = (U.x * D.z - U.z * D.x) / Det;
                Shift = Rotate(Water.QuaternionRotation, Displacement(Ocean, X, Z, Seconds) * Water.Scale);
            }
            return Water.Location.y + U.y * X + V.y * Z + Shift.y;
        }
    };

    float TriangleAreaXZ(const std::array<FPVector3, 3>& P)
    {
        return 0.5f * std::abs(Cross(P[1] - P[0], P[2] - P[0]).y);
    }

    FPQuaternion HullTilt(FPVector2 Angles)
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

std::array<FPVector3, 3> FPBuoyancyHull::GetLocalPointPositions() const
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

void FPBuoyancyComponent::ResetMotion()
{
    ActiveHull = nullptr;
    Remainder = VerticalSpeed = 0;
    Angles = AngularSpeed = {};
    PreviousSteering = {};
}

bool FPBuoyancyComponent::Solve(const FPBuoyancyHull* Hull, const FPVector3& Pivot,
    const FPQuaternion& SteeringRoll, float Seconds, float DeltaTime,
    FPQuaternion& WaveTilt, float& HeightChange)
{
    HeightChange = 0;
    WaveTilt = {};
    if (Hull != ActiveHull) ResetMotion();
    if (!Hull || !Ocean || !Ocean->GetIsActive())
    {
        ResetMotion();
        return false;
    }

    const FTransform Ship = Owner->GetActorTransform();
    const FTransform Water = Ocean->GetComponentTransform();
    const FPVector3 U = Rotate(Water.QuaternionRotation, {Water.Scale.x, 0, 0});
    const FPVector3 V = Rotate(Water.QuaternionRotation, {0, 0, Water.Scale.z});
    const WaterSurface Surface{*Ocean, Water, U, V, U.x * V.z - U.z * V.x};

    std::array<FPVector3, 3> Base, Arms;
    const auto Positions = Hull->GetLocalPointPositions();
    for (size_t i = 0; i < Arms.size(); ++i)
    {
        const auto& P = Hull->Points[i];
        Base[i] = P.BaseLocalPosition * Ship.Scale;
        Arms[i] = (Positions[i] - Hull->CenterOfMass) * Ship.Scale;
    }
    const float BaseArea = TriangleAreaXZ(Base);
    if (std::abs(Surface.Det) < 1e-8f || BaseArea < 1e-6f || Hull->ReferenceDraft <= 0)
    {
        ResetMotion();
        return false;
    }
    ActiveHull = Hull;
    const float Mass = WaterDensity * BaseArea * Hull->ReferenceDraft;
    const float Length = std::abs(Base[0].z - Base[1].z);
    const float Beam = std::abs(Base[2].x - Base[1].x);
    const float DraftSq = Hull->ReferenceDraft * Hull->ReferenceDraft;
    const float PitchInertia = Mass * (Length * Length + DraftSq) / 12 * Hull->InertiaScale.x;
    const float RollInertia = Mass * (Beam * Beam + DraftSq) / 12 * Hull->InertiaScale.y;
    const FPVector3 PivotWorld = Ship.Location + Rotate(Ship.QuaternionRotation, Pivot * Ship.Scale);
    const FPVector3 CenterArm = (Hull->CenterOfMass - Pivot) * Ship.Scale;

    // Integrate the actual tilt, including the change in steering since the last frame.
    if (PreviousSteering.x != SteeringRoll.x || PreviousSteering.y != SteeringRoll.y ||
        PreviousSteering.z != SteeringRoll.z || PreviousSteering.w != SteeringRoll.w)
    {
        const auto SteeringDelta = Conjugate(PreviousSteering) * SteeringRoll;
        const auto Euler = (HullTilt(Angles) * SteeringDelta).ToEuler();
        Angles = {DegToRad(Euler.x), DegToRad(Euler.z)};
    }
    PreviousSteering = SteeringRoll;
    const float MaxPitch = DegToRad(Hull->MaxPitchDegrees);
    const float MaxRoll = DegToRad(Hull->MaxRollDegrees);
    ConstrainAxis(Angles.x, AngularSpeed.x, MaxPitch);
    ConstrainAxis(Angles.y, AngularSpeed.y, MaxRoll);

    auto TotalTilt = HullTilt(Angles);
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
            const float WaterY = Surface.HeightAt(Point, Time);
            const float Depth = WaterY - Point.y;
            if (Depth <= 0) continue;
            const float WaterSpeed = (WaterY - Surface.HeightAt(Point, Time - Step)) / Step;
            const float RelativeSpeed = VerticalSpeed + Cross(Omega, R[i]).y - WaterSpeed;
            const float WetFraction = (std::min)(Depth / Hull->ReferenceDraft, 1.0f);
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
        TotalTilt = HullTilt(Angles);
        const auto CenterOffset = Rotate(Ship.QuaternionRotation * TotalTilt, CenterArm);
        Center.x = PivotWorld.x + CenterOffset.x;
        Center.z = PivotWorld.z + CenterOffset.z;
    }
    HeightChange = Center.y - PivotWorld.y - Rotate(Ship.QuaternionRotation * TotalTilt, CenterArm).y;
    // The model applies steering separately when composing its mounting rotation.
    WaveTilt = TotalTilt * Conjugate(SteeringRoll);
    return true;
}
