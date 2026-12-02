//////////////////////////////////
//
// Light 데이터 정의 (LIGHT 구조체 · LightConstBuffer)
//
//

#ifndef LIGHT_DATA_HLSLI
#define LIGHT_DATA_HLSLI

//광원 종류
#define 	LightType_Direction 0
#define 	LightType_Point     1
#define 	LightType_Spot      2
#define 	LightType_Rect      3

//광원 최대 개수
#define     Light_MAX           64

struct LIGHT
{
    uint LightType;
    float3 Padding;
    float4 LightPosition;
    float4 Direction;
    float Range;
    float2 Padding_2;
    float Strength;
    float4 Diffuse;
    float4 Ambient;
    float4 Specular;
    float4 Attenuation;
    float4 LightColor;
};

// 상수 버퍼크기 9232B
cbuffer LightConstBuffer : register(b2)
{
    uint LightCnt; //바인딩된 Light 개수
    float3 Padding;
    
    LIGHT Light[Light_MAX]; //Light를 최대 개수만큼 배열 생성 144B * 64 = 9216B
};

#endif