#pragma once
#include "FPActorComponent.h"
#include "FTransform.h"
#include <array>

class FPOceanComponent;

struct FPBuoyancyPoint
{
    FPVector3 BaseLocalPosition;
    float OffsetX = 0;
    float OffsetZ = 0;
};

using FPBuoyancyPoints = std::array<FPBuoyancyPoint, 3>;

struct FPBuoyancyHull
{
    FPBuoyancyPoints Points{};
    float ReferenceDraft = 0.5f; // metres at rest, using the unadjusted triangle
    FPVector3 CenterOfMass;      // ship-local coordinates
    FPVector2 InertiaScale{1, 1}; // pitch and roll multipliers
    float PointScale = 1.0f;
    float MaxPitchDegrees = 20.0f;
    float MaxRollDegrees = 35.0f;

    std::array<FPVector3, 3> GetLocalPointPositions() const;
};

class FPBuoyancyComponent : public FPActorComponent
{
public:
    explicit FPBuoyancyComponent(FPActor* Owner) : FPActorComponent(Owner) {}
    void SetOcean(FPOceanComponent* Source) { Ocean = Source; }
    void ResetMotion();
    bool Solve(const FPBuoyancyHull* Hull, const FPVector3& Pivot, const FPQuaternion& SteeringRoll,
               float Seconds, float DeltaTime, FPQuaternion& WaveTilt, float& HeightChange);

private:
    FPOceanComponent* Ocean = nullptr;
    const FPBuoyancyHull* ActiveHull = nullptr;
    float Remainder = 0;
    float VerticalSpeed = 0;
    FPVector2 Angles{}, AngularSpeed{}; // pitch and roll in radians, relative to heading
    FPQuaternion PreviousSteering{};
};
