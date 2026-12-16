#ifndef BLOOM_COMMON_HLSLI
#define BLOOM_COMMON_HLSLI

// C++의 RenderingData::BloomConstBuffer와 레이아웃이 같아야 한다 (16바이트 행 4개).
cbuffer BloomConstBuffer : register(b1)
{
    float2 StepUV;
    float Threshold;
    float Intensity;

    // Gaussian Blur 가중치 5개 (중심 1개 + 한쪽 방향 4개)
    float4 BlurWeightsA;    // 가중치 0~3
    float BlurWeight4;      // 가중치 4
    float3 LumaCoefficients;// 밝기 계산에 쓰는 R, G, B 계수

    float ExtractScale;     // Extract 4개 샘플 합에 곱하는 값
    float3 Padding;
};

Texture2D Source : register(t0);
SamplerState LinearClamp : register(s0);

#endif
