#ifndef OCEAN_WAVE_HLSLI
#define OCEAN_WAVE_HLSLI

//Wave 1개를 구성하는 파라미터 (FPRenderingCommon.h의 WaveParameter와 1:1 대응)
//구조체 배열의 각 원소가 HLSL cbuffer 규칙상 16Byte 경계에 맞춰지므로, C++ 쪽도 Padding 2개를 추가해 맞춰둔다
struct WaveParameter
{
    float dx;
    float dz;
    float Amplitude;
    float Wavelength;
    float Steepness;
    float Phase;
    float2 Padding;
};

//WaterBump 텍스처 샘플링용 UV 파라미터 (FPRenderingCommon.h의 WaterBumpParameter와 1:1 대응)
//DefaultOcean 셰이더는 BumpTexture를 아직 쓰지 않아 미사용이며, OceanConstructBuffer의 레이아웃을 맞추기 위해서만 선언한다
struct WaterBumpParameter
{
    float RepeatCount;
    float ScrollSpeedU;
    float ScrollSpeedV;
    float Padding;              //MetersPerUV 제거 후에도 배열(WaterBumpParamP) 16Byte 정리을 위한 Padding (FPRenderingCommon.h에서듄 1:1 유지)
};

#define OCEAN_MAX_WAVES 8
#define OCEAN_MAX_BUMP_TEX_SIZE 4

//Ocean 셰이더 공용 상수 버퍼 (FPRenderingCommon.h의 OceanConstructBuffer와 1:1 대응, 레이아웃 주석 참고)
cbuffer OceanConstructBuffer : register(b4)
{
    WaveParameter Waves[OCEAN_MAX_WAVES];
    uint WaveCount;
    float3 Padding1;                                   //WaterBumpParamP 배열이 16Byte 경계에서 시작하도록 맞추는 Padding
    WaterBumpParameter WaterBumpParamP[OCEAN_MAX_BUMP_TEX_SIZE];
    uint Cells;
    float OceanPlaneSize;
    float DeltaTime;
    float ElapsedTime;                                 //Gerstner Wave의 Seconds로 쓰이는 누적 경과 시간
    float4 SurfaceReference;                           //수면 좌표계 기준 (C++ OceanConstructBuffer::SurfaceReference) x : WaveOriginX, y : SurfaceLevel, z : WaveOriginZ, w : Padding
};

//Ocean 높이/기울기 Noise 샘플링 (DefaultOceanVertexShader에서 사용)
float OceanLatticeValue(int x, int z)
{
    uint h = (uint)x * 0x8da6b343u ^ (uint)z * 0xd8163841u;
    h ^= h >> 16;
    h *= 0x7feb352du;
    h ^= h >> 15;
    return (float)(h & 0xffffu) * (2.0f / 65535.0f) - 1.0f;
}

struct OceanNoiseSample
{
    float Height;
    float SlopeX;
    float SlopeZ;
    float Noise;
};

OceanNoiseSample SampleOceanNoise(float x, float z, float seconds, float dx, float dz,
    float amplitude, float wavelength, float steepness, float phase)
{
    OceanNoiseSample result;
    result.Height = result.SlopeX = result.SlopeZ = result.Noise = 0.0f;
    float lengthSquared = dx * dx + dz * dz;
    if (lengthSquared == 0.0f || amplitude == 0.0f)
        return result;

    float invLength = 1.0f / sqrt(lengthSquared);
    dx *= invLength;
    dz *= invLength;
    wavelength = wavelength < 0.001f ? 0.001f : wavelength;
    float along = 2.0f / wavelength;
    float across = along * 0.5f;
    float speed = sqrt(9.81f * wavelength / 6.28318530718f);
    float u = (dx * x + dz * z - speed * seconds) * along + phase;
    float v = (-dz * x + dx * z) * across + phase * 0.5f;
    int i = (int)floor(u);
    int j = (int)floor(v);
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
    result.Noise = n;

    // Shape crests while keeping the height within the amplitude envelope.
    float shape = steepness < 0.0f ? 0.0f : (steepness > 1.0f ? 1.0f : steepness);
    result.Height = amplitude * (n + 0.5f * shape * (1.0f - n * n));
    float gain = amplitude * (1.0f - shape * n);
    float du = 6.0f * fu * (1.0f - fu) * ((b - a) + sv * ((d - c) - (b - a)));
    float dv = 6.0f * fv * (1.0f - fv) * (upper - lower);
    result.SlopeX = gain * (du * along * dx - dv * across * dz);
    result.SlopeZ = gain * (du * along * dz + dv * across * dx);
    return result;
}

#endif
