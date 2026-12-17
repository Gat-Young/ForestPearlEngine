#pragma once
#include "FPActorComponent.h"
#include "FTransform.h"
#include <array>

class FPOceanMaterial;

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
    //수면 데이터는 FPOceanMaterial 하나로만 받음 (FPOceanComponent 와 서로 참조하지 않음). nullptr 이면 부력 계산을 하지 않음
    void SetOceanMaterial(const FPOceanMaterial* Source) { OceanMaterial = Source; }

    //부력 설정 : 선체가 정해지거나 바뀔 때만 부름. 값은 이 Component 안에 복사해 두므로 호출한 쪽의 데이터와 수명이 이어지지 않음
    //선체를 바꿀 때는 설정을 마친 뒤 ResetMotion 도 함께 부를 것
    void SetBuoyancyPoints(const FPBuoyancyPoints& InPoints) { Points = InPoints; bHasBuoyancyPoints = true; }
    void SetBuoyancyPivot(const FPVector3& InPivot) { Pivot = InPivot; }
    void SetReferenceDraft(float InDraft) { ReferenceDraft = InDraft; }   //정지 상태 흘수 (m, 조정 전 삼각형 기준)
    void SetCenterOfMass(const FPVector3& InCenter) { CenterOfMass = InCenter; }   //선체 기준 무게 중심
    void SetInertiaScale(const FPVector2& InScale) { InertiaScale = InScale; }     //x = 피치, y = 롤 관성 배율
    void SetPointScale(float InScale) { PointScale = InScale; }
    void SetMaxPitchDegrees(float InDegrees) { MaxPitchDegrees = InDegrees; }
    void SetMaxRollDegrees(float InDegrees) { MaxRollDegrees = InDegrees; }

    //부력점 설정을 해제하고 물리 상태도 초기화함 (모델이 지워질 때). 해제하면 CalculateBuoyancy 는 false
    void ClearBuoyancyPoints();

    //물리 상태(수직 속도 · 각도 · 각속도)만 초기화함. 설정된 부력점 · 기준점 · 수면은 그대로 둠
    void ResetMotion();

    //부력 물리만 계산함. 부력은 Heave(상하) · Pitch · Roll 만 다루며 Surge · Sway · Yaw 는 호출한 쪽이 처리함
    //  OutRotation : 부력이 만든 상대 자세 (도, x = Pitch, y = Yaw 항상 0, z = Roll). 이번 프레임의 변화량이 아니라 현재 자세이므로 누적하지 말 것
    //  OutHeightChange : 이번 호출에서 필요한 월드 Y 이동량
    //조향 · 피격 같은 시각 연출 회전은 포함하지 않음. 부력점 · 수면이 없으면 출력을 0 으로 두고 false
    bool CalculateBuoyancy(float Seconds, float DeltaTime, FPVector3& OutRotation, float& OutHeightChange);

private:
    std::array<FPVector3, 3> GetLocalPointPositions() const;

    const FPOceanMaterial* OceanMaterial = nullptr;

    // 부력 설정 (이 Component 가 값으로 보유)
    FPBuoyancyPoints Points{};
    FPVector3 Pivot{};
    FPVector3 CenterOfMass{};
    float ReferenceDraft = 0.5f;
    FPVector2 InertiaScale{1, 1};
    float PointScale = 1.0f;
    float MaxPitchDegrees = 20.0f;
    float MaxRollDegrees = 35.0f;
    bool bHasBuoyancyPoints = false;

    // 물리 상태
    float Remainder = 0;
    float VerticalSpeed = 0;
    FPVector2 Angles{}, AngularSpeed{}; // pitch and roll in radians, relative to heading
};
