#include "FPBuoyancyComponent.h"
#include "FPOceanComponent.h"

namespace
{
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
            const float K = 2 * PI / (std::max)(Wave.Wavelength, 0.001f);
            const float Phase = K * (Dx * X + Dz * Z) - std::sqrt(9.81f * K) * Seconds + Wave.Phase;
            const float Horizontal = Wave.Steepness * Wave.Amplitude * std::cos(Phase);
            
            Sum = Sum + FPVector3{Dx * Horizontal, Wave.Amplitude * std::sin(Phase), Dz * Horizontal};
        }
        return Sum;
    }
}

bool FPBuoyancyComponent::Solve(const FPBuoyancyPoints& Points, const FPVector3& Pivot, const FPQuaternion& SteeringRoll, float Seconds, FPQuaternion& WaveTilt, float& HeightChange) const
{
    if (!Ocean || !Ocean->GetIsActive()) 
        return false;

    const FTransform Water = Ocean->GetComponentTransform();
    const FTransform Ship = Owner->GetActorTransform();
    const FPVector3 U = Rotate(Water.QuaternionRotation, {Water.Scale.x, 0, 0});
    const FPVector3 V = Rotate(Water.QuaternionRotation, {0, 0, Water.Scale.z});
    const float Det = U.x * V.z - U.z * V.x;

    if (std::abs(Det) < 1e-8f) 
        return false;

    std::array<FPVector3, 3> Surface, Arms;
    const FPVector3 PivotWorld = Ship.Location + Rotate(Ship.QuaternionRotation, Pivot * Ship.Scale);
    
    for (size_t i = 0; i < Points.size(); ++i)
    {
        const auto& P = Points[i];
        Arms[i] = Rotate(SteeringRoll, (P.BaseLocalPosition + FPVector3{P.OffsetX, 0, P.OffsetZ} - Pivot) * Ship.Scale);
        const FPVector3 Target = PivotWorld + Rotate(Ship.QuaternionRotation * WaveTilt, Arms[i]);
        const auto BaseXZ = [&](const FPVector3& Delta) 
        {
            return FPVector2{(Delta.x * V.z - Delta.z * V.x) / Det, (U.x * Delta.z - U.z * Delta.x) / Det};
        };
       
        const FPVector3 Delta = Target - Water.Location;
        FPVector2 Base = BaseXZ(Delta);
        FPVector3 Shift;
        for (int Iteration = 0; Iteration <= 3; ++Iteration)
        {
            Shift = Rotate(Water.QuaternionRotation, Displacement(*Ocean, Base.x, Base.y, Seconds) * Water.Scale);
            if (Iteration < 3) Base = BaseXZ(Delta - Shift);
        }
        Surface[i] = Water.Location + U * Base.x + V * Base.y + Shift;
    }

    FPVector3 N = Cross(Surface[0] - Surface[1], Surface[2] - Surface[1]);
    
    // 노멀 반대인경우 뒤집기
    if (N.y < 0)
        N = -N;

    if (N.LengthSq() > 1e-10f)
    {
        N = Rotate(Conjugate(Ship.QuaternionRotation), N.Normalize());
        // Preserve heading: local forward stays in the ship's YZ plane.
        WaveTilt = FromEuler({RadToDeg(std::atan2(N.z, N.y)), 0, RadToDeg(std::asin(Clamp(-N.x, -1, 1)))});
    }

    HeightChange = 0;

    for (size_t i = 0; i < Points.size(); ++i)
        HeightChange += Surface[i].y - PivotWorld.y - Rotate(Ship.QuaternionRotation * WaveTilt, Arms[i]).y;
    
    HeightChange /= 3;

    return true;
}
