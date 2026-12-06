//////////////////////////////////
//
// Planar Reflection 계산 전용 (FPPlanarReflectionComponent가 캡처한 RenderTarget을 사용)
// - PBR과 동일한 F0 계산식을 그대로 가진다 (PBRMaterialData.hlsli의 Material을 그대로 사용)
// - Planar Reflection은 별도 함수로 계산하고, PBR.hlsli(CalculatePBR)에서
//   Specular IBL과 서로 보완하는 반사광으로 합쳐서 사용한다
// - ReflectionWeight는 Material이 아니라 반사 컴포넌트(FPPlanarReflectionComponent)가 공급하며,
//   Pixel Shader 고정 슬롯 b12에 바인딩된다
//
//

#ifndef PLANAR_REFLECTION_HLSLI
#define PLANAR_REFLECTION_HLSLI

//F0 계산에 필요한 Material(Metallic/Roughness/Specular/BaseColor)을 PBR과 동일하게 공유
#include "PBRMaterialData.hlsli"

//FPPlanarReflectionComponent가 캡처한 반사 RenderTarget (고정 슬롯 t122 / s12)
Texture2D PlanarReflectionTex : register(t122);
SamplerState PlanarReflectionSampler : register(s12);

//반사 컴포넌트가 공급하는 반사 가중치 (Material이 아니라 PlanarReflectionComponent가 값을 채움, 고정 슬롯 b12)
cbuffer PlanarReflectionConstBuffer : register(b12)
{
    float ReflectionWeight;
    float3 PlanarReflectionPadding;
};

//PBR.hlsli의 F0 계산식(CalculatePBR 132줄)과 동일한 공식
float4 CalculatePlanarReflectionF0(float4 BaseColor, float Metallic)
{
    return lerp(0.08f * Material.Specular, BaseColor, Metallic);
}

//VS에서 ReflectionViewProj로 계산해 넘겨준, 아직 나누지 않은 Clip좌표(ReflectionClip)로
//반사 RenderTarget을 샘플링 (DefaultPlanarReflectionPixelShader.psh와 동일한 방식)
float3 SamplePlanarReflection(float4 ReflectionClip)
{
    float2 NDC = ReflectionClip.xy / max(ReflectionClip.w, 0.0001f);
    float2 ReflectionUV = float2(NDC.x * 0.5f + 0.5f, 0.5f - NDC.y * 0.5f);

    return PlanarReflectionTex.Sample(PlanarReflectionSampler, ReflectionUV).rgb;
}

//Specular IBL과 Planar Reflection을 서로 보완하는 반사광으로 합성한다.
//Planar Reflection 쪽에도 PBR과 동일한 F0 기반 Fresnel을 적용해서 Specular IBL과 톤을 맞추고,
//ReflectionWeight(반사 컴포넌트 공급)만큼만 Planar Reflection으로 섞는다 (Specular IBL을 완전히 대체하지 않음)
float3 CombinePlanarReflection(float3 SpecularIBL, float4 ReflectionClip, float3 WorldNormal, float3 WorldViewDir, float4 BaseColor, float Metallic)
{
    float4 F0 = CalculatePlanarReflectionF0(BaseColor, Metallic);

    float NdotV = saturate(dot(normalize(WorldNormal), normalize(WorldViewDir)));
    float F90 = saturate(50.0f * F0.g);
    float3 Fresnel = F0.rgb + (float3(F90, F90, F90) - F0.rgb) * pow(1.0f - NdotV, 5.0f);

    float3 PlanarColor = SamplePlanarReflection(ReflectionClip) * Fresnel;

    return lerp(SpecularIBL, PlanarColor, saturate(ReflectionWeight));
}

#endif
