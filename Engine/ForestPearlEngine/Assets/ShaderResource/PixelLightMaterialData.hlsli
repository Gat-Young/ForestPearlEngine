//////////////////////////////////
//
// Per Pixel Light Material 상수버퍼 전용 (LightData.hlsli와 동일한 패턴 : 구조체 + cbuffer만 담음)
// PixelLight.hlsli가 include해서 사용한다
//
//

#ifndef PIXEL_LIGHT_MATERIAL_DATA_HLSLI
#define PIXEL_LIGHT_MATERIAL_DATA_HLSLI

//Register Slot 공용 정의
#include "ShaderSlot.hlsli"

struct PIXEL_LIGHT_MATERIAL
{
    float4 BaseColor;
    float4 Diffuse;
    float4 Ambient;
    float4 Specular;
    float4 Roughness;
    float4 Emissive;
};

// Instance 별 Material : 엔진이 직접 관리하는 StructuredBuffer (C++ FPPixelLightMaterialData, Instance 하나 96 Byte)
// Material ConstantBuffer 는 없으며 Shader Reflection 대상도 아님
StructuredBuffer<PIXEL_LIGHT_MATERIAL> PixelLightMaterialBuffer : register(SB_PIXEL_LIGHT_MATERIAL);

// 이 Pixel(Instance) 의 Material 을 담는 전역 변수 : PixelLight.hlsli 의 "전역 Material 을 쓰는 기존 시그니처"와 Game Shader 의 기존 코드(Material.XXX)용
// PS_Main 맨 앞에서 Material = PixelLightMaterialBuffer[InstanceID]; 로 채운다
// Ocean 처럼 아직 Material ConstantBuffer 를 쓰는 (Mesh 가 아닌) Pass 의 Shader 는 #include 앞에 #define FP_MATERIAL_CBUFFER 를 쓰면 기존 MaterialConstBuffer(b3) 를 사용
#ifdef FP_MATERIAL_CBUFFER
cbuffer MaterialConstBuffer : register(b3)
{
    PIXEL_LIGHT_MATERIAL Material;
};
#else
static PIXEL_LIGHT_MATERIAL Material;
#endif

#endif
