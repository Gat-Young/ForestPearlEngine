#pragma once
#include "ForestPearlEngine/Object/Actor.h"
#include <cstdint>

//Ocean 이 Depth Test 를 통과한 Pixel 에 Stencil 로 기록하는 Bit (FPOceanComponent::SetStencilMask)
//Stencil Test 를 쓰는 Decal(FPDecalComponent::SetStencilMask)이 이 Bit 로 수면에만 투영됨. Engine 은 Stencil Bit 를 예약하지 않으므로 PROTO2 가 직접 정함
constexpr uint8_t OCEAN_STENCIL_MASK = 0x80;

class FPOceanComponent;
class FPOceanMaterial;
class FPPlanarReflectionComponent;
class FPWorld;

enum class EOceanWaveMode { Rough, Medium, Calm };

//레벨의 수면 Actor : Mesh · 렌더링은 FPOceanComponent, 반사는 FPPlanarReflectionComponent 가 담당
//Wave 데이터는 이 Actor 가 가지지 않고 FPOceanComponent 가 소유한 런타임 FPOceanMaterial 이 가짐 (부력 · 항적 효과는 GetOceanComponent()->GetOceanMaterial() 로 같은 Instance 를 받음)
//Wave Mode 는 Assets/Material/Ocean 의 OceanMaterial JSON 을 골라 그 값을 런타임 FPOceanMaterial 에 적용하는 것으로 바뀜
class AOcean : public FPActor
{
private:
	FPOceanComponent* OceanComponent;

	// Ocean이 반사면으로서 주변 장면을 캡처하는 반사 컴포넌트
	FPPlanarReflectionComponent* ReflectionComponent;

	EOceanWaveMode WaveMode = EOceanWaveMode::Rough;
	bool bBumpEnabled = true;

	// 현재 Wave Mode / Flat 여부에 맞는 OceanMaterial JSON 값을 런타임 Material 에 적용
	void ApplyWaveData();

	// 수면 기준(SurfaceLevel · WaveOrigin)을 이 Ocean 의 월드 위치로 맞춤 (초기화 시 한 번. 매 Frame 갱신하지 않으며 플레이어를 따라 움직이지 않음)
	void SyncSurfaceReference();

public:
	AOcean() = default;
	FPOceanComponent* GetOceanComponent() const { return OceanComponent; }

	// 레벨의 AOcean 이 가진 런타임 수면 Material (부력 · 항적 효과가 같은 Instance 를 받음). AOcean 이 없으면 nullptr
	static FPOceanMaterial* FindOceanMaterial(FPWorld* World);

	virtual void Initialize() override;
	virtual void BeginPlay() override;
	virtual void Tick() override;

	// F10 토글용 : true면 Wave Mode 의 Wave 가 적용된 상태, false면 Wave 변위가 없는 평평한 상태
	void SetBumpEnabled(bool bEnabled);
	void SetWaveMode(EOceanWaveMode Mode);
	bool GetBumpEnabled() const { return bBumpEnabled; }

	// Ocean이 Shadow Map에 그려지는지(그림자를 드리우는지) On/Off
	void SetCastShadow(bool bEnabled);
	bool GetCastShadow() const;
};
