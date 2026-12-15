#ifndef BLOOM_COMMON_HLSLI
#define BLOOM_COMMON_HLSLI

// The camera material owns b1. All three passes use the same layout.
cbuffer BloomConstBuffer : register(b1)
{
    float BloomEnabled;
    float BloomThreshold;
    float BloomIntensity;
    float BlurScale;
    float BlurIterations;
};

Texture2D Source : register(t0);
SamplerState LinearClamp : register(s0);

#endif
