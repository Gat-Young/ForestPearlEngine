#pragma once
#include "ForestPearlEngine/Object/Actor.h"

class FPOceanComponent;
class FPStaticMeshComponent;
class FPPlanarReflectionComponent;

class AOcean : public FPActor
{
private:
	FPOceanComponent* OceanComponent;

	// 수면 위에 떠 있는, Ocean보다 작은 Plane (Material은 Ocean과 동일한 BumpWaterMaterial)
	FPStaticMeshComponent* FloatingPlane;

	// Ocean이 반사면으로서 주변 장면을 캡처하는 반사 컴포넌트 (ALake와 동일한 패턴)
	FPPlanarReflectionComponent* ReflectionComponent;

	bool bBumpEnabled = true;
	bool bBumpTextureEnabled = true;

public:
	AOcean() = default;
	virtual void Initialize() override;
	virtual void BeginPlay() override;
	virtual void Tick() override;

	// F2 토글용 : true면 Bump 텍스처 + Gerstner Wave가 적용된 상태, false면 Bump 없이 평평한 상태
	void SetBumpEnabled(bool bEnabled);
	bool GetBumpEnabled() const { return bBumpEnabled; }

	// F3 토글용 : Wave/WaterBumpParam은 그대로 둔 채 Bump 텍스처(Normal 변화)만 On/Off
	void SetBumpTextureEnabled(bool bEnabled);
	bool GetBumpTextureEnabled() const { return bBumpTextureEnabled; }

	// F4 토글용 : Ocean이 Shadow Map에 그려지는지(그림자를 드리우는지) On/Off
	void SetCastShadow(bool bEnabled);
	bool GetCastShadow() const;
};
