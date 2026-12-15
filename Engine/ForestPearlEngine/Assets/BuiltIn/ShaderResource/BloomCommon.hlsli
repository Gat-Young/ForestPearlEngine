#ifndef BLOOM_COMMON_HLSLI
#define BLOOM_COMMON_HLSLI

cbuffer BloomConstBuffer : register(b1)
{
    float2 StepUV;
    float Threshold;
    float Intensity;
};

Texture2D Source : register(t0);
SamplerState LinearClamp : register(s0);

#endif
