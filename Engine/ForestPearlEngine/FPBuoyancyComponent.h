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

class FPBuoyancyComponent : public FPActorComponent
{
public:
    explicit FPBuoyancyComponent(FPActor* Owner) : FPActorComponent(Owner) {}
    void SetOcean(FPOceanComponent* Source) { Ocean = Source; }
    bool Solve(const FPBuoyancyPoints& Points, const FPVector3& Pivot,
               const FPQuaternion& SteeringRoll, float Seconds,
               FPQuaternion& WaveTilt, float& HeightChange) const;
private:
    FPOceanComponent* Ocean = nullptr;
};
