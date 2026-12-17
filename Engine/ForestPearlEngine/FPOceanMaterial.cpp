#include "FPOceanMaterial.h"
#include <cmath>

void FPOceanMaterial::ApplyOceanMaterialData(const FPOceanMaterialData& Data)
{
	Waves = Data.Waves;
	WaveCount = Data.WaveCount;
	WaterBumpParameters = Data.WaterBumpParameters;
	WaterBumpCount = Data.WaterBumpCount;
	WaveVariation = Data.WaveVariation;

	Random.seed(WaveVariation.RandomSeed);
	Transitions.clear();

	if (!WaveVariation.Enabled) { return; }

	Transitions.reserve(WaveVariation.WaveIndices.size());
	for (size_t i = 0; i < WaveVariation.WaveIndices.size(); ++i)
	{
		const uint32_t WaveIndex = WaveVariation.WaveIndices[i];
		const float Base = Waves[WaveIndex].Amplitude;
		Transitions.push_back({ WaveIndex, Base, Base, WaveVariation.InitialIntervalStep * static_cast<float>(i) });
	}
}

void FPOceanMaterial::WriteConstructBuffer(OceanConstructBuffer& Out) const
{
	Out.Waves = Waves;
	Out.WaveCount = WaveCount;
	Out.WaterBumpParamP = WaterBumpParameters;

	//수면 좌표계 기준 : Vertex Shader 가 Tile World XZ - WaveOrigin 으로 Wave 를 샘플링하므로 CPU(FPOceanMath::SampleSurfaceHeight)와 같은 값을 넘김
	Out.SurfaceReference[0] = SurfaceReference.WaveOriginX;
	Out.SurfaceReference[1] = SurfaceReference.SurfaceLevel;
	Out.SurfaceReference[2] = SurfaceReference.WaveOriginZ;
	Out.SurfaceReference[3] = 0.0f;
}

void FPOceanMaterial::UpdateMaterial(float DeltaTime)
{
	FPMaterial::UpdateMaterial(DeltaTime);

	if (Transitions.empty()) { return; }

	const float Alpha = 1.0f - std::exp(-DeltaTime / WaveVariation.TransitionTime);
	std::uniform_real_distribution<float> AmplitudeScale(WaveVariation.MinAmplitudeScale, WaveVariation.MaxAmplitudeScale);
	std::uniform_real_distribution<float> ChangeInterval(WaveVariation.MinChangeInterval, WaveVariation.MaxChangeInterval);

	for (AmplitudeTransition& Transition : Transitions)
	{
		Transition.SecondsUntilChange -= DeltaTime;
		if (Transition.SecondsUntilChange <= 0.0f)
		{
			Transition.Target = Transition.Base * AmplitudeScale(Random);
			Transition.SecondsUntilChange = ChangeInterval(Random);
		}

		WaveParameter& Wave = Waves[Transition.WaveIndex];
		Wave.Amplitude += (Transition.Target - Wave.Amplitude) * Alpha;
	}
}
