#ifndef OCEAN_PHASE_NOISE_HLSLI
#define OCEAN_PHASE_NOISE_HLSLI

// Scalar arithmetic shared by HLSL and the C++ buoyancy sampler.
float OceanPhaseCorner(int x, int z, uint waveIndex)
{
    uint hash = (uint)x * 0x8da6b343u ^ (uint)z * 0xd8163841u ^ waveIndex * 0xcb1ab31fu;
    hash ^= hash >> 16;
    hash *= 0x7feb352du;
    hash ^= hash >> 15;
    return (float)(hash & 65535u) / 65535.0f - 0.5f;
}

struct OceanPhaseNoise
{
    float Offset;
    float GradientX;
    float GradientZ;
};

OceanPhaseNoise SampleOceanLattice(float u, float v, uint waveIndex)
{
    int i = (int)floor(u);
    int j = (int)floor(v);
    float fx = u - i, fz = v - j;
    float sx = fx * fx * (3.0f - 2.0f * fx);
    float sz = fz * fz * (3.0f - 2.0f * fz);
    float a = OceanPhaseCorner(i, j, waveIndex);
    float b = OceanPhaseCorner(i + 1, j, waveIndex);
    float c = OceanPhaseCorner(i, j + 1, waveIndex);
    float d = OceanPhaseCorner(i + 1, j + 1, waveIndex);
    float low = a + sx * (b - a);
    float high = c + sx * (d - c);

    OceanPhaseNoise result;
    result.Offset = low + sz * (high - low);
    result.GradientX = 6.0f * fx * (1.0f - fx) * ((b - a) + sz * ((d - c) - (b - a)));
    result.GradientZ = 6.0f * fz * (1.0f - fz) * (high - low);
    return result;
}

OceanPhaseNoise SampleOceanPhaseNoise(float x, float z, float wavelength, uint waveIndex)
{
    float scale = 1.0f / (3.0f * wavelength);
    OceanPhaseNoise result = SampleOceanLattice(x * scale + 0.31f * (waveIndex + 1u),
        z * scale + 0.73f * (waveIndex + 1u), waveIndex);
    result.GradientX *= scale;
    result.GradientZ *= scale;
    return result;
}

struct OceanAmplitudeEnvelope
{
    float Scale;
    float GradientX;
    float GradientZ;
};

OceanAmplitudeEnvelope SampleOceanAmplitude(float x, float z, float dx, float dz,
    float wavelength, float groupTravel, uint waveIndex)
{
    // Groups move with the swell. Shorter cells across travel break up long crests.
    float alongScale = 1.0f / (2.0f * wavelength);
    float acrossScale = 1.0f / wavelength;
    float u = (dx * x + dz * z - groupTravel) * alongScale + 0.37f * (waveIndex + 1u);
    float v = (-dz * x + dx * z) * acrossScale + 0.61f * (waveIndex + 1u);
    OceanPhaseNoise n = SampleOceanLattice(u, v, waveIndex + 137u);

    // Smoothly remap typical noise values to distinct quiet and strong patches.
    float t = 0.5f + 2.0f * n.Offset;
    t = t < 0.0f ? 0.0f : (t > 1.0f ? 1.0f : t);
    OceanAmplitudeEnvelope result;
    result.Scale = 0.08f + 1.32f * t * t * (3.0f - 2.0f * t);
    float gain = 1.32f * 12.0f * t * (1.0f - t);
    result.GradientX = gain * (n.GradientX * alongScale * dx - n.GradientZ * acrossScale * dz);
    result.GradientZ = gain * (n.GradientX * alongScale * dz + n.GradientZ * acrossScale * dx);
    return result;
}
#endif
