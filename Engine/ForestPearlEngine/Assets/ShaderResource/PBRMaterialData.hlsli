//////////////////////////////////
//
// PBR Material 상수버퍼 전용 (LightData.hlsli와 동일한 패턴 : 구조체 + cbuffer만 담음)
// PBR.hlsli / PlanarReflection.hlsli가 공통으로 include해서 같은 Material 데이터를 공유한다
//
//

#ifndef PBR_MATERIAL_DATA_HLSLI
#define PBR_MATERIAL_DATA_HLSLI

struct MATERIAL
{
    float4 BaseColor;

    float Metallic;
    float Roughness;
    float AmbientOcclusion;
    float NormalStrength;

    float3 Emissive;
    float EmissiveIntensity;

    float Specular;
    float3 Padding;
};

cbuffer MaterialConstBuffer : register(b3)
{
    MATERIAL Material;
};

#endif
