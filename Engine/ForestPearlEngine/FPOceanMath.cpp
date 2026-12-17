#include "FPOceanMath.h"
#include "FPOceanMaterial.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace
{
	float OceanLatticeValue(int x, int z)
	{
		uint32_t h = (uint32_t)x * 0x8da6b343u ^ (uint32_t)z * 0xd8163841u;
		h ^= h >> 16;
		h *= 0x7feb352du;
		h ^= h >> 15;
		return (float)(h & 0xffffu) * (2.0f / 65535.0f) - 1.0f;
	}
}

float FPOceanMath::SampleOceanHeight(const WaveParameter& Wave, float x, float z, float seconds)
{
	float dx = Wave.dx;
	float dz = Wave.dz;
	float wavelength = Wave.Wavelength;

	float lengthSquared = dx * dx + dz * dz;
	if (lengthSquared == 0.0f || Wave.Amplitude == 0.0f)
		return 0.0f;

	float invLength = 1.0f / std::sqrt(lengthSquared);
	dx *= invLength;
	dz *= invLength;
	wavelength = wavelength < 0.001f ? 0.001f : wavelength;
	float along = 2.0f / wavelength;
	float across = along * 0.5f;
	float speed = std::sqrt(9.81f * wavelength / 6.28318530718f);
	float u = (dx * x + dz * z - speed * seconds) * along + Wave.Phase;
	float v = (-dz * x + dx * z) * across + Wave.Phase * 0.5f;
	int i = (int)std::floor(u);
	int j = (int)std::floor(v);
	float fu = u - (float)i;
	float fv = v - (float)j;
	float su = fu * fu * (3.0f - 2.0f * fu);
	float sv = fv * fv * (3.0f - 2.0f * fv);
	float a = OceanLatticeValue(i, j);
	float b = OceanLatticeValue(i + 1, j);
	float c = OceanLatticeValue(i, j + 1);
	float d = OceanLatticeValue(i + 1, j + 1);
	float lower = a + su * (b - a);
	float upper = c + su * (d - c);
	float n = lower + sv * (upper - lower);

	float shape = Wave.Steepness < 0.0f ? 0.0f : (Wave.Steepness > 1.0f ? 1.0f : Wave.Steepness);
	return Wave.Amplitude * (n + 0.5f * shape * (1.0f - n * n));
}

float FPOceanMath::SampleWaveHeight(const FPOceanMaterial& Material, float X, float Z, float Seconds)
{
	float Height = 0.0f;
	const uint32_t Count = (std::min)(Material.GetWaveCount(), MaxOceanWaves);
	for (uint32_t i = 0; i < Count; ++i)
	{
		Height += SampleOceanHeight(Material.GetWave(i), X, Z, Seconds);
	}
	return Height;
}

float FPOceanMath::SampleSurfaceHeight(const FPOceanMaterial& Material, const FPVector3& World, float Seconds)
{
	const FPOceanSurfaceReference& Surface = Material.GetSurfaceReference();
	return Surface.SurfaceLevel + SampleWaveHeight(Material, World.x - Surface.WaveOriginX, World.z - Surface.WaveOriginZ, Seconds);
}
