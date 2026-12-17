#ifndef IBL_HLSLI
#define IBL_HLSLI

//CalculatePBRIBL이 필요로 하는 Material/PBRSurfaceData, CalculateMaterialSurfaceData, CalculatePBRWorldData
#include "PBRMaterialData.hlsli"

#define IBL_PI 3.14159265359f

//IBL 텍스처 세트
Texture2D EnvironmentMap : register(t127);     //원본 SphereMap (Equirectangular)
Texture2D IrradianceMap  : register(t126);     //디퓨즈 IBL용, EnvironmentMap을 코사인 가중 컨볼루션한 결과
Texture2D PrefilteredMap : register(t125);     //스펙큘러 IBL용, Roughness별로 GGX 컨볼루션해서 밉 레벨에 저장한 결과
Texture2D BRDF_LUT       : register(t124);     //Split-Sum Scale/Bias LUT (NdotV, Roughness)

SamplerState IBLSampler     : register(s15);   //EnvironmentMap / IrradianceMap / PrefilteredMap 공용 (Wrap)
SamplerState BRDFLUTSampler : register(s14);   //BRDF_LUT 전용 (Clamp)

//PrefilteredMap의 밉 레벨 수 (1024x512 -> 32x16, 6단계. Roughness = MipIndex / (IBL_PREFILTER_MIP_COUNT - 1))
#define IBL_PREFILTER_MIP_COUNT 6

//////////////////////////////////////////////////////////////////////////////
//
// 방향 <-> Equirectangular(위경도) UV 변환
//
//////////////////////////////////////////////////////////////////////////////

//단위 방향 벡터를 Equirectangular UV로 변환
float2 DirectionToEquirectUV(float3 Dir)
{
    Dir = normalize(Dir);

    float2 UV;
    UV.x = atan2(Dir.z, Dir.x) / (2.0f * IBL_PI) + 0.5f;
    UV.y = acos(clamp(Dir.y, -1.0f, 1.0f)) / IBL_PI;

    return UV;
}

//Equirectangular UV를 단위 방향 벡터로 변환 (DirectionToEquirectUV의 역함수)
float3 EquirectUVToDirection(float2 UV)
{
    float Phi = (UV.x - 0.5f) * 2.0f * IBL_PI;
    float Theta = UV.y * IBL_PI;

    float SinTheta = sin(Theta);

    float3 Dir;
    Dir.x = SinTheta * cos(Phi);
    Dir.y = cos(Theta);
    Dir.z = SinTheta * sin(Phi);

    return normalize(Dir);
}

//////////////////////////////////////////////////////////////////////////////
//
// GGX 중요도 샘플링 / Geometry / Fresnel 헬퍼 (PrefilteredMap, BRDF LUT 생성에 공용으로 사용)
//
//////////////////////////////////////////////////////////////////////////////

//비트 역순 기반 Van der Corput 수열 (Hammersley 저분산 시퀀스의 두번째 축)
float RadicalInverse_VdC(uint Bits)
{
    Bits = (Bits << 16u) | (Bits >> 16u);
    Bits = ((Bits & 0x55555555u) << 1u) | ((Bits & 0xAAAAAAAAu) >> 1u);
    Bits = ((Bits & 0x33333333u) << 2u) | ((Bits & 0xCCCCCCCCu) >> 2u);
    Bits = ((Bits & 0x0F0F0F0Fu) << 4u) | ((Bits & 0xF0F0F0F0u) >> 4u);
    Bits = ((Bits & 0x00FF00FFu) << 8u) | ((Bits & 0xFF00FF00u) >> 8u);

    return float(Bits) * 2.3283064365386963e-10f;
}

//i번째 샘플의 (Xi.x, Xi.y) 저분산 난수 쌍
float2 Hammersley(uint i, uint SampleCount)
{
    return float2(float(i) / float(SampleCount), RadicalInverse_VdC(i));
}

//GGX NDF 중요도 샘플링 : (Xi, Roughness, 접선 공간 기준 N) -> Half 벡터
float3 ImportanceSampleGGX(float2 Xi, float Roughness, float3 N)
{
    float A = Roughness * Roughness;

    float Phi = 2.0f * IBL_PI * Xi.x;
    float CosTheta = sqrt(saturate((1.0f - Xi.y) / (1.0f + (A * A - 1.0f) * Xi.y)));
    float SinTheta = sqrt(max(1.0f - CosTheta * CosTheta, 0.0f));

    float3 H;
    H.x = SinTheta * cos(Phi);
    H.y = SinTheta * sin(Phi);
    H.z = CosTheta;

    //접선 공간 -> N 기준 공간으로 변환
    float3 UpVector = abs(N.z) < 0.999f ? float3(0.0f, 0.0f, 1.0f) : float3(1.0f, 0.0f, 0.0f);
    float3 TangentX = normalize(cross(UpVector, N));
    float3 TangentY = cross(N, TangentX);

    return normalize(TangentX * H.x + TangentY * H.y + N * H.z);
}

//Smith Geometry 함수 (단일 방향, IBL용 k = Roughness^2 / 2)
float GeometrySchlickGGX(float NdotX, float Roughness)
{
    float K = (Roughness * Roughness) / 2.0f;
    return NdotX / (NdotX * (1.0f - K) + K);
}

// Smith 기하 함수 (Masking / Shadowing)
float GeometrySmith(float NdotV, float NdotL, float Roughness)
{
    return GeometrySchlickGGX(NdotV, Roughness) * GeometrySchlickGGX(NdotL, Roughness);
}

//Roughness를 고려한 Fresnel-Schlick (IBL 디퓨즈/스펙큘러 경계에서 사용)
float3 FresnelSchlickRoughness(float CosTheta, float3 F0, float Roughness)
{
    float Smoothness = 1.0f - Roughness;
    float3 MaxTerm = max(float3(Smoothness, Smoothness, Smoothness), F0);

    return F0 + (MaxTerm - F0) * pow(clamp(1.0f - CosTheta, 0.0f, 1.0f), 5.0f);
}

//Specular IBL만 분리 계산 (CalculateIBL의 스펙큘러 항과 동일한 공식).
//PBRSurfaceData가 없는 곳(예 : Planar Reflection에서 반사 RenderTarget 캡처 범위를 벗어난 픽셀의 대체용)에서도
//N, V, Roughness, F0만 있으면 바로 쓸 수 있도록 CalculateIBL에서 분리해 둔다
//N, V는 World Space로 주어줘야함
float3 CalculateSpecularIBL(float3 N, float3 V, float Roughness, float3 F0)
{
    Roughness = clamp(Roughness, 0.045f, 1.0f);

    N = normalize(N);
    V = normalize(V);

    float NdotV = clamp(dot(N, V), 0.0f, 1.0f);

    float3 R = reflect(-V, N);
    float MipLevel = Roughness * (IBL_PREFILTER_MIP_COUNT - 1);
    float3 Prefiltered = PrefilteredMap.SampleLevel(IBLSampler, DirectionToEquirectUV(R), MipLevel).rgb;

    float2 EnvBRDF = BRDF_LUT.Sample(BRDFLUTSampler, float2(NdotV, Roughness)).rg;

    //Specular IBL : 기존 UE 방식 F90 근사 Split-Sum (CalculateIBL과 동일한 공식)
    float F90 = saturate(50.0f * F0.g);
    float3 SpecularFactor = F0 * EnvBRDF.x + F90 * EnvBRDF.y;

    return Prefiltered * SpecularFactor;
}

//////////////////////////////////////////////////////////////////////////////
//
// 런타임 IBL 합성
// 
//
//////////////////////////////////////////////////////////////////////////////

//N : 표면 Normal, V : 표면->카메라 방향, Albedo/Roughness/Metallic/AO : Surface 값, F0 : Direct Lighting과 공유하는 수직 입사 반사율. 반환값의 a는 항상 1
// 주어지는 N, V는 World Space로 주어줘야함
float4 CalculateIBL(float3 N, float3 V, float3 Albedo, float Roughness, float Metallic, float AO, float3 F0)
{
    Roughness = clamp(Roughness, 0.045f, 1.0f);

    N = normalize(N);
    V = normalize(V);

    float NdotV = clamp(dot(N, V), 0.0f, 1.0f);

    //디퓨즈 IBL : IrradianceMap을 Normal 방향으로 바로 샘플
    float3 Irradiance = IrradianceMap.Sample(IBLSampler, DirectionToEquirectUV(N)).rgb;
    float3 Diffuse = Irradiance * Albedo;

    //스펙큘러 IBL : CalculateSpecularIBL로 분리된 동일 공식을 그대로 사용
    float3 F = FresnelSchlickRoughness(NdotV, F0, Roughness);

    //Diffuse IBL 에너지 분배 : FresnelSchlickRoughness(F)로 kS/kD를 구함
    float3 kS = saturate(F);

    float3 kD = (1.0f - kS) * (1.0f - Metallic);

    float3 DiffuseLighting = Irradiance * Albedo * kD;

    float3 SpecularLighting = CalculateSpecularIBL(N, V, Roughness, F0);

    float3 Ambient = (DiffuseLighting + SpecularLighting) * AO;
    
    
    //return float4(Ambient, 1.0f)*0.00000001 + float4(NdotV.xxx, 1.0f);
    
    return float4(Ambient, 1.0f);
}

//IBL도 CalculatePBR과 동일하게 원본 Surface 데이터(InPBRSurfaceData, posv, nrm, T, mWV, mView, mInverseView)를
//그대로 넘겨받아서, CalculateMaterialSurfaceData/CalculatePBRWorldData(PBRMaterialData.hlsli)를
//동일하게 거치고 난 뒤 위 CalculateIBL을 호출한다
//(PBRSurfaceData를 필요로 해서 PBR.hlsli가 아니라 여기로 옮겼다 : PBR.hlsli -> IBL.hlsli는
//이미 있는 include 방향이라 순환이 생기지 않는다)
float3 CalculatePBRIBL(MATERIAL M, PBRSurfaceData InPBRSurfaceData, float4 posv, float4 nrm, float4 T, matrix mWV, matrix mView, matrix mInverseView)
{
    PBRSurfaceData MaterialSurfaceData = CalculateMaterialSurfaceData(M, InPBRSurfaceData, T, nrm.xyz, mWV);
    PBRWorldData WorldData = CalculatePBRWorldData(M, MaterialSurfaceData, posv, mInverseView);

    return CalculateIBL(WorldData.WorldNormal, WorldData.WorldViewDir, MaterialSurfaceData.BaseColor.rgb, MaterialSurfaceData.Roughness, MaterialSurfaceData.Metallic, MaterialSurfaceData.AmbientOcclusion, WorldData.F0.rgb).rgb;
}

//기존 호출 형태 유지 (전역 MaterialConstBuffer 사용)
float3 CalculatePBRIBL(PBRSurfaceData InPBRSurfaceData, float4 posv, float4 nrm, float4 T, matrix mWV, matrix mView, matrix mInverseView)
{
    return CalculatePBRIBL(Material, InPBRSurfaceData, posv, nrm, T, mWV, mView, mInverseView);
}

#endif
