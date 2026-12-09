//////////////////////////////////
//
// Per Pixel Light Material 상수버퍼 전용 (LightData.hlsli와 동일한 패턴 : 구조체 + cbuffer만 담음)
// PixelLight.hlsli가 include해서 사용한다
//
//

#ifndef PIXEL_LIGHT_MATERIAL_DATA_HLSLI
#define PIXEL_LIGHT_MATERIAL_DATA_HLSLI

struct MATERIAL
{
    float4 BaseColor;
    float4 Diffuse;
    float4 Ambient;
    float4 Specular;
    float4 Roughness;
    float4 Emissive;
};

cbuffer MaterialConstBuffer : register(b3)
{
    MATERIAL Material;
};

#endif
