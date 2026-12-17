//////////////////////////////////
//
// PBR Material 상수버퍼 전용 (LightData.hlsli와 동일한 패턴 : 구조체 + cbuffer만 담음)
// PBR.hlsli / PlanarReflection.hlsli가 공통으로 include해서 같은 Material 데이터를 공유한다
// PBRSurfaceData도 PBR.hlsli / IBL.hlsli / PlanarReflection.hlsli가 공통으로 참조하므로
// 여기에 둔다 (PBR.hlsli가 IBL.hlsli/PlanarReflection.hlsli를 include하는 상태에서, 그 반대
// 방향으로 PBRSurfaceData를 참조하게 하면 순환 include가 생기므로 이를 피하기 위함)
//
//

#ifndef PBR_MATERIAL_DATA_HLSLI
#define PBR_MATERIAL_DATA_HLSLI

//CalculateMaterialSurfaceData가 필요로 하는 BumpNormal 계산
#include "BumpMapping.hlsli"

//Register Slot 공용 정의
#include "ShaderSlot.hlsli"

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

// Instance 별 Material : 엔진이 직접 관리하는 StructuredBuffer (C++ FPPBRMaterialData, Instance 하나 64 Byte)
// Material ConstantBuffer 는 없으며 Shader Reflection 대상도 아님
StructuredBuffer<MATERIAL> PBRMaterialBuffer : register(SB_PBR_MATERIAL);

// 이 Pixel(Instance) 의 Material 을 담는 전역 변수 : 아래 함수들의 "전역 Material 을 쓰는 기존 시그니처"와 Game Shader 의 기존 코드(Material.XXX)를 그대로 쓰기 위한 것
// PS_Main 맨 앞에서 Material = PBRMaterialBuffer[InstanceID]; 로 채운다 (ConstantBuffer 가 아니라 Shader 내부 전역 변수)
// Ocean 처럼 아직 Material ConstantBuffer 를 쓰는 (Mesh 가 아닌) Pass 의 Shader 는 #include 앞에 #define FP_MATERIAL_CBUFFER 를 쓰면 기존 MaterialConstBuffer(b3) 를 사용
#ifdef FP_MATERIAL_CBUFFER
cbuffer MaterialConstBuffer : register(b3)
{
    MATERIAL Material;
};
#else
static MATERIAL Material;
#endif

//셰이더 내부에서 사용할 구조체
//Texture 값이 없으면 Texture의 Sampling도 생각할 수 없음, 없는 경우 기본값 1
//Normal의 경우만 이상값 float4(0.5f, 0.5f, 1.0f, 1.0f)을 넘길 것
struct PBRSurfaceData
{
    float4 BaseColor;                           //BaseColor <- Albedo, Diffuse
    float4 Normal;
    float Metallic;
    float Roughness;
    float AmbientOcclusion;
    float3 Emissive;
};

//InPBRSurfaceData(텍스처에서 샘플링한 원본 값)에 Material을 반영해서 MaterialSurfaceData를 계산한다
//PBR.hlsli(CalculatePBR)/IBL.hlsli(CalculatePBRIBL)/PlanarReflection.hlsli(CalculatePBRPlanarReflection)가
//전부 동일하게 이 함수 하나만 호출해서 MaterialSurfaceData를 얻는다
//M : 이 Pixel(Instance) 의 Material (GetMaterial(InstanceID) 의 결과). 전역 Material 과 Instance 별 Material 을 섞어 쓰지 않도록 모든 함수가 M 을 받음
PBRSurfaceData CalculateMaterialSurfaceData(MATERIAL M, PBRSurfaceData InPBRSurfaceData, float4 T, float3 nrm, matrix mWV)
{
    PBRSurfaceData MaterialSurfaceData;
    MaterialSurfaceData.BaseColor = InPBRSurfaceData.BaseColor * M.BaseColor;

    float3 Normal;
    CalculateBumpNormal(InPBRSurfaceData.Normal, T, nrm, mWV, M.NormalStrength, Normal);
    MaterialSurfaceData.Normal = float4(Normal, 0.0f);

    MaterialSurfaceData.Metallic = saturate(InPBRSurfaceData.Metallic * M.Metallic);
    MaterialSurfaceData.Roughness = saturate(InPBRSurfaceData.Roughness * M.Roughness);
    MaterialSurfaceData.AmbientOcclusion = saturate(InPBRSurfaceData.AmbientOcclusion * M.AmbientOcclusion);
    MaterialSurfaceData.Emissive = InPBRSurfaceData.Emissive * M.Emissive * M.EmissiveIntensity;

    return MaterialSurfaceData;
}

//기존 호출 형태 유지 (전역 MaterialConstBuffer 사용) : GPU Instancing 을 쓰지 않는 기존 Shader 가 그대로 컴파일 · 동작함
PBRSurfaceData CalculateMaterialSurfaceData(PBRSurfaceData InPBRSurfaceData, float4 T, float3 nrm, matrix mWV)
{
    return CalculateMaterialSurfaceData(Material, InPBRSurfaceData, T, nrm, mWV);
}

//F0(수직 입사 반사율)과, IBL/Planar Reflection에서 쓰는 World Space 벡터(WorldNormal/ViewDir/WorldViewDir)를
//한번에 계산해서 묶어 반환한다 (CalculatePBR은 F0만 쓰고 나머지는 쓰지 않는다)
struct PBRWorldData
{
    float4 F0;
    float3 WorldNormal;
    float3 ViewDir;
    float3 WorldViewDir;
};

PBRWorldData CalculatePBRWorldData(MATERIAL M, PBRSurfaceData MaterialSurfaceData, float4 posv, matrix mInverseView)
{
    PBRWorldData WorldData;

    //F0(수직 입사 반사율) : Direct Lighting/IBL/Planar Reflection이 전부 동일한 공식을 공유
    WorldData.F0 = lerp(0.08 * M.Specular, MaterialSurfaceData.BaseColor, MaterialSurfaceData.Metallic);

    WorldData.WorldNormal = normalize(mul(mInverseView, float4(MaterialSurfaceData.Normal.xyz, 0.0f)).xyz);
    WorldData.ViewDir = normalize(-posv.xyz);
    WorldData.WorldViewDir = normalize(mul(mInverseView, float4(WorldData.ViewDir, 0.0f)).xyz);

    return WorldData;
}

//기존 호출 형태 유지 (전역 MaterialConstBuffer 사용)
PBRWorldData CalculatePBRWorldData(PBRSurfaceData MaterialSurfaceData, float4 posv, matrix mInverseView)
{
    return CalculatePBRWorldData(Material, MaterialSurfaceData, posv, mInverseView);
}

#endif
