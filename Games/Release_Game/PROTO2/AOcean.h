#pragma once
#include "ForestPearlEngine/Object/Actor.h"
#include <array>
#include <random>

class FPOceanComponent;
class FPPlanarReflectionComponent;

enum class EOceanWaveMode { Rough, Medium, Calm };

class AOcean : public FPActor
{
private:
	FPOceanComponent* OceanComponent;

	// Ocean이 반사면으로서 주변 장면을 캡처하는 반사 컴포넌트 (AWater와 동일한 패턴)
	FPPlanarReflectionComponent* ReflectionComponent;

	EOceanWaveMode WaveMode = EOceanWaveMode::Rough;
	bool bBumpEnabled = true;
	struct AmplitudeTransition
	{
		float Base;
		float Target;
		float SecondsUntilChange;
	};
	std::array<AmplitudeTransition, 4> AmplitudeTransitions{};
	std::minstd_rand WaveRandom{42};
	bool bBumpTextureEnabled = true;

	// F11 토글용 : true면 보이는 상태(Tick/Render), false면 숨김 상태
	bool bOceanVisible = true;
	float amplitudeRatio = 1;

public:
	AOcean() = default;
	FPOceanComponent* GetOceanComponent() const { return OceanComponent; }
	virtual void Initialize() override;
	virtual void BeginPlay() override;
	virtual void Tick() override;

	// F10 토글용 : true면 Bump 텍스처 + Gerstner Wave가 적용된 상태, false면 Bump 없이 평평한 상태
	void SetBumpEnabled(bool bEnabled);
	void SetWaveMode(EOceanWaveMode Mode);
	bool GetBumpEnabled() const { return bBumpEnabled; }

	// Wave/WaterBumpParam은 그대로 둔 채 Bump 텍스처(Normal 변화)만 On/Off
	void SetBumpTextureEnabled(bool bEnabled);
	bool GetBumpTextureEnabled() const { return bBumpTextureEnabled; }

	// Ocean이 Shadow Map에 그려지는지(그림자를 드리우는지) On/Off
	void SetCastShadow(bool bEnabled);
	bool GetCastShadow() const;

	// F11 토글용 : 현재 BumpWater(AWater)와 Ocean(AOcean) 중 하나만 보이도록 함
	void SetOceanVisible(bool bVisible);
	bool GetOceanVisible() const { return bOceanVisible; }
};
