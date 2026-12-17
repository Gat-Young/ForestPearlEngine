//////////////////////////////////
//
// Planar Reflection 계산 전용 (FPPlanarReflectionComponent가 캡처한 RenderTarget을 사용)
// - F0은 PBRMaterialData.hlsli(CalculatePBRWorldData)가 계산한 값을 그대로 받아서 쓴다 (PBR과 동일한 공식을 공유)
// - 이 파일은 Fresnel이 적용된 Planar Reflection 색상만 돌려준다
//   PBR.hlsli(CalculatePBR)은 IBL/Planar Reflection을 계산하지 않으므로, 이 색상과
//   IBL.hlsli(CalculateIBL)의 결과를 ReflectionWeight로 섞는 합성은 CalculatePlanarReflectionColor를
//   직접 호출하는 Pixel Shader가 담당한다
// - GlobalClipPlane/ClipPlaneEnabled/ReflectionViewProj는 VS의 ClipPlanarReflectionConstantBuffer(b13)와
//   동일한 레이아웃이며, ReflectionWeight도 Material이 아니라 반사 컴포넌트(FPPlanarReflectionComponent)가
//   값을 채워서 같은 버퍼를 Pixel Shader에도 공급한다
// - Pixel Shader 쪽은 b13이 아니라 b12에 바인딩된다 (CascadeShadow.hlsli의 CascadeShadowConstBuffer가
//   이미 Pixel Shader b13을 쓰고 있어서, VS와 같은 슬롯 번호를 쓰면 같은 Pixel Shader 안에서 두
//   cbuffer가 register(b13)을 두고 충돌한다)
//
//

#ifndef PLANAR_REFLECTION_HLSLI
#define PLANAR_REFLECTION_HLSLI

//F0 계산에 필요한 Material(Metallic/Roughness/Specular/BaseColor)을 PBR과 동일하게 공유
//PBRSurfaceData / CalculateMaterialSurfaceData / CalculatePBRWorldData(F0 포함)도 PBRMaterialData.hlsli에 있음
#include "PBRMaterialData.hlsli"

//FPPlanarReflectionComponent가 캡처한 반사 RenderTarget (고정 슬롯 t122 / s12)
Texture2D PlanarReflectionTex : register(t122);
SamplerState PlanarReflectionSampler : register(s12);

//Planar Reflection Clip Plane / ReflectionViewProj / ReflectionWeight 상수 버퍼
//VS의 동명 버퍼(b13)와 같은 레이아웃에 ReflectionWeight를 추가로 담아 함께 보내지만,
//Pixel Shader에서는 CascadeShadowConstBuffer가 이미 b13을 쓰므로 고정 슬롯 b12에 바인딩한다
//(ReflectionWeight는 Material이 아니라 PlanarReflectionComponent가 값을 채움)
//cbuffer 멤버는 HLSL에서 전역 심볼이 되므로, LightData.hlsli의 LightConstBuffer가 이미 쓰는
//"Padding"과 이름이 겹치지 않도록 이 버퍼의 패딩 필드는 ClipPlanarReflectionPadding으로 둔다
cbuffer ClipPlanarReflectionConstantBuffer : register(b12)
{
    float4 GlobalClipPlane;
    uint ClipPlaneEnabled;
    float3 ClipPlanarReflectionPadding;
    matrix ReflectionViewProj;
    float ReflectionWeight;
    //Fresnel 보정값 : PlanarReflectionComponent가 값을 채움 (0 = 보정 없음, CalculatePlanarReflectionColor에서 사용)
    float FresnelBias;
    float2 ReflectionWeightPadding;
};

//VS에서 ReflectionViewProj로 계산해 넘겨준, 아직 나누지 않은 Clip좌표(ReflectionClip)로
//반사 RenderTarget을 샘플링 (DefaultPlanarReflectionPixelShader.psh와 동일한 방식)
float3 SamplePlanarReflection(float4 ReflectionClip)
{
    float2 NDC = ReflectionClip.xy / max(ReflectionClip.w, 0.0001f);
    float2 ReflectionUV = float2(NDC.x * 0.5f + 0.5f, 0.5f - NDC.y * 0.5f);

    return PlanarReflectionTex.Sample(PlanarReflectionSampler, ReflectionUV).rgb;
}

//Planar Reflection 색상에 PBR과 동일한 F0 기반 Fresnel을 적용해서 Specular IBL과 톤을 맞춘다.
//IBL과의 합성(ReflectionWeight로 섞는 것)은 이 함수가 하지 않고, 이 함수와 CalculateIBL을
//각각 독립적으로 호출하는 Pixel Shader가 담당한다
//F0은 CalculatePBRWorldData(PBRMaterialData.hlsli)가 계산한 값을 그대로 받는다 (중복 계산 방지)
//FresnelBias(b12, PlanarReflectionComponent가 값을 채움)는 pow(1-NdotV, 5) 항에 더해져서, 0보다 크면
//정면(NdotV=1)에서도 반사가 더 뚜렷하게 보이도록 Fresnel 전체를 끌어올린다 (0이면 기존과 동일)
float3 CalculatePlanarReflectionColor(float4 ReflectionClip, float3 WorldNormal, float3 WorldViewDir, float4 F0, float FresnelBias)
{
    float NdotV = saturate(dot(normalize(WorldNormal), normalize(WorldViewDir)));
    float F90 = saturate(50.0f * F0.g);
    float3 Fresnel = saturate(F0.rgb + (float3(F90, F90, F90) - F0.rgb) * pow(saturate(1.0f - NdotV), 5.0f) + FresnelBias);

    return SamplePlanarReflection(ReflectionClip) * Fresnel;
}

//Planar Reflection도 IBL과 마찬가지로 CalculatePBR과 동일한 원본 Surface 데이터를 그대로 넘겨받아서,
//CalculateMaterialSurfaceData/CalculatePBRWorldData(PBRMaterialData.hlsli)를 동일하게 거치고 난 뒤
//위 CalculatePlanarReflectionColor를 호출한다
float3 CalculatePBRPlanarReflection(MATERIAL M, PBRSurfaceData InPBRSurfaceData, float4 posv, float4 nrm, float4 T, matrix mWV, matrix mView, matrix mInverseView, float4 ReflectionClip)
{
    PBRSurfaceData MaterialSurfaceData = CalculateMaterialSurfaceData(M, InPBRSurfaceData, T, nrm.xyz, mWV);
    PBRWorldData WorldData = CalculatePBRWorldData(M, MaterialSurfaceData, posv, mInverseView);

    return CalculatePlanarReflectionColor(ReflectionClip, WorldData.WorldNormal, WorldData.WorldViewDir, WorldData.F0, FresnelBias);
}

//기존 호출 형태 유지 (전역 MaterialConstBuffer 사용)
float3 CalculatePBRPlanarReflection(PBRSurfaceData InPBRSurfaceData, float4 posv, float4 nrm, float4 T, matrix mWV, matrix mView, matrix mInverseView, float4 ReflectionClip)
{
    return CalculatePBRPlanarReflection(Material, InPBRSurfaceData, posv, nrm, T, mWV, mView, mInverseView, ReflectionClip);
}

#endif
