#ifndef OCEAN_WAVE_HLSLI
#define OCEAN_WAVE_HLSLI

#include "OceanPhaseNoise.hlsli"

//Ocean Gerstner Wave 연산용 공용 include
//(참고 : GerstnerWave.hlsli의 SampleGerstner 공식을 엔진 네이밍/구조에 맞춰 재구현)
//VertexShader에서 Wave로 정점을 변위시키고, 변위의 편미분으로 Normal/Tangent를 분석적으로 구하는 데 사용한다

//한 Wave 성분이 baseXZ 위치에 만드는 변위와, 변위를 baseXZ로 편미분한 접선 보정값
struct FPGerstnerWaveResult
{
    float3 Displacement;
    float3 DerivativeX;
    float3 DerivativeZ;
};

//baseXZ : Wave를 샘플링할 로컬(혹은 월드) XZ 좌표, Seconds : 누적 경과 시간
//Direction : 파도 진행 방향(단위 XZ 벡터), PhaseOffset : Wave별 위상 오프셋
FPGerstnerWaveResult SampleGerstnerWave(float2 BaseXZ, float Seconds, float2 Direction, float Amplitude, float Wavelength, float Steepness, float PhaseOffset, uint WaveIndex)
{
    //파수 k(rad/m)와 각주파수 omega(rad/s) : 중력가속도 9.81 기준 심해파 분산식
    float WaveNumber = 6.28318530718f / max(Wavelength, 0.001f);
    float AngularFrequency = sqrt(9.81f * WaveNumber);

    //phase : 현재 위치/시간이 파도의 어느 위상에 있는지
    OceanPhaseNoise noise = SampleOceanPhaseNoise(BaseXZ.x, BaseXZ.y, max(Wavelength, 0.001f), WaveIndex);
    float Phase = WaveNumber * dot(Direction, BaseXZ) - AngularFrequency * Seconds + PhaseOffset + noise.Offset;

    float SinPhase, CosPhase;
    sincos(Phase, SinPhase, CosPhase);

    float Horizontal = Steepness * Amplitude;

    FPGerstnerWaveResult Result;
    Result.Displacement = float3(Horizontal * Direction.x * CosPhase, Amplitude * SinPhase, Horizontal * Direction.y * CosPhase);

    //위상을 baseXZ 방향으로 한 단위 움직였을 때의 변위 변화량 (접선/Normal 계산용 편미분)
    float3 DerivativePhase = float3(-Horizontal * Direction.x * SinPhase, Amplitude * CosPhase, -Horizontal * Direction.y * SinPhase);
    Result.DerivativeX = DerivativePhase * (WaveNumber * Direction.x + noise.GradientX);
    Result.DerivativeZ = DerivativePhase * (WaveNumber * Direction.y + noise.GradientZ);

    OceanAmplitudeEnvelope envelope = SampleOceanAmplitude(BaseXZ.x, BaseXZ.y, Direction.x, Direction.y,
        max(Wavelength, 0.001f), Seconds * (0.5f * AngularFrequency / WaveNumber), WaveIndex);
    Result.DerivativeX = envelope.Scale * Result.DerivativeX + envelope.GradientX * Result.Displacement;
    Result.DerivativeZ = envelope.Scale * Result.DerivativeZ + envelope.GradientZ * Result.Displacement;
    Result.Displacement *= envelope.Scale;
    return Result;
}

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
};

#endif
