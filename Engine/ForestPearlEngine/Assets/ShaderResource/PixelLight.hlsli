//////////////////////////////////
//
// Per Pixel Light 운용 셰이더 코드
//
//

#ifndef PIXEL_LIGHT_HLSLI
#define PIXEL_LIGHT_HLSLI

//Light 계산 함수
#include "LambertLight.hlsli"
#include "SpecularBlinPhong.hlsli"
#include "LightData.hlsli"

#define     PI                  3.14159265359f

//SphereMap(Equirectangular) 환경광
//텍스처 객체 변수 : 엔진에서 공급됨, 레지스터 직접 지정. (기본값은 t0)
Texture2D EnvTex : register(t127);

//텍스처 셈플러 (직접지정)  기본값은 s0
SamplerState EnvSampler : register(s15);

cbuffer SkyLightConstantBuffer : register(b1)
{
    float4 LightColor;
    float LightIntensity;
};

//PIXEL_LIGHT_MATERIAL 구조체 / MaterialConstBuffer(b3)는 PixelLightMaterialData.hlsli로 분리됨 (LightData.hlsli와 동일한 패턴)
#include "PixelLightMaterialData.hlsli"

//조명 처리 함수.
void CalculateLight(PIXEL_LIGHT_MATERIAL M, float4 posv, float4 nrm, matrix mView, matrix mInverseView, out float4 OutDiffuse, out float4 OutSpecular, out float4 OutEmissive, out float4 OutAmbient);

//조명 계산 함수
void DirLight(PIXEL_LIGHT_MATERIAL M, float4 posv, float4 nrm, matrix mView, LIGHT LightData, inout float4 OutDiffuse, inout float4 OutSpecular);
void PointLight(PIXEL_LIGHT_MATERIAL M, float4 posv, float4 nrm, matrix mView, LIGHT LightData, inout float4 OutDiffuse, inout float4 OutSpecular);
void SpotLight(PIXEL_LIGHT_MATERIAL M, float4 posv, float4 nrm, matrix mView, LIGHT LightData, inout float4 OutDiffuse, inout float4 OutSpecular);
void RectLight(PIXEL_LIGHT_MATERIAL M, float4 posv, float4 nrm, matrix mView, LIGHT LightData, inout float4 OutDiffuse, inout float4 OutSpecular);
void EnvLight(PIXEL_LIGHT_MATERIAL M, float4 posv, matrix mInverseView, float4 nrm, inout float4 OutAmbient);

void CalculateLight(PIXEL_LIGHT_MATERIAL M, float4 posv, float4 nrm, matrix mView, matrix mInverseView , out float4 OutDiffuse, out float4 OutSpecular, out float4 OutEmissive, out float4 OutAmbient)
{
    OutDiffuse = float4(0.0f, 0.0f, 0.0f, 0.0f);
    OutSpecular = float4(0.0f, 0.0f, 0.0f, 0.0f);
    OutEmissive = (M.Emissive * M.BaseColor);
    OutAmbient = float4(0.0f, 0.0f, 0.0f, 0.0f);
    
    for (uint i = 0; i < min(LightCnt, (uint) Light_MAX); ++i)
    {
        switch (Light[i].LightType)
        {
            case LightType_Direction:
                DirLight(M, posv, nrm, mView, Light[i], OutDiffuse, OutSpecular);
                break;
            
            case LightType_Point:
                PointLight(M, posv, nrm, mView, Light[i], OutDiffuse, OutSpecular);
                break;
            
            case LightType_Spot:
                //Col += SpotLight(M, posv, nrm, mView, Light[i], OutDiffuse, OutSpecular);
                break;
            
            case LightType_Rect:
                //Col += RectLight(M, posv, nrm, mView, Light[i], OutDiffuse, OutSpecular);
                break;
        }
    }
    
    EnvLight(M, posv, mInverseView, nrm, OutAmbient);

}


void DirLight(PIXEL_LIGHT_MATERIAL M, float4 posv, float4 nrm, matrix mView, LIGHT LightData, inout float4 OutDiffuse, inout float4 OutSpecular)
{
    float4 Diff = float4(0.0f, 0.0f, 0.0f, 0.0f);
    float4 Spec = float4(0.0f, 0.0f, 0.0f, 0.0f);
    float4 Amb = float4(0.0f, 0.0f, 0.0f, 0.0f);
    
    float4 Normal = float4(nrm.xyz, 0.0f);
    float4 N = Normal;
    N.w = 0; //4성분 되면서 w가 0이 아니게 될 수 있음.
    N = normalize(N);
    N.w = 0;
    
    float4 L = float4(LightData.Direction.xyz, 0.0f);
    L = mul(mView, L);
    L.w = 0.0f;
    L = normalize(L);
    L.w = 0.0f;
    
    posv.w = 0;
    float4 V = normalize(-(posv));
    V.w = 0;
    
    Diff = LambertLight(N, L, LightData.Diffuse, M.Diffuse) * M.BaseColor;
    Spec = SpecularBlinPhongLight(N, L, V, LightData.Specular, M.Specular, M.Roughness);
    Amb = LightData.Ambient * M.Ambient * M.BaseColor;
    
    OutDiffuse = OutDiffuse + ((Diff + Amb) * LightData.LightColor * LightData.Strength);
    OutSpecular = OutSpecular + Spec * LightData.LightColor * LightData.Strength;

}

void PointLight(PIXEL_LIGHT_MATERIAL M, float4 posv, float4 nrm, matrix mView, LIGHT LightData, inout float4 OutDiffuse, inout float4 OutSpecular)
{
    float4 Diff = float4(0.0f, 0.0f, 0.0f, 0.0f);
    float4 Spec = float4(0.0f, 0.0f, 0.0f, 0.0f);
    float4 Amb = float4(0.0f, 0.0f, 0.0f, 0.0f);
    
    float4 ViewLightPosition = mul(mView, LightData.LightPosition);
    float4 L = float4((ViewLightPosition.xyz - posv.xyz), 0.0f);
    
    float4 Normal = float4(nrm.xyz, 0.0f);
    float4 N = Normal;
    N.w = 0;
    N = normalize(N);
    
    posv.w = 0;
    float4 V = normalize(-(posv));
    
    float Distance = max(length(L), 0.01);
    
    //광원 도달 거리 벗어남
    if (Distance > LightData.Range)
        return;
    
    //정규화
    L /= Distance;
    
    //거리 감쇠 공식
    float Under_att = (LightData.Attenuation.x + LightData.Attenuation.y * Distance + LightData.Attenuation.z * Distance * Distance);
    
    float att = 1 / max(Under_att, 0.0001f);
    
    //Ambient SmoothStep
    float Fade = 1.0f - smoothstep(LightData.Range * 0.8f, LightData.Range, Distance);

    
    Diff = LambertLight(N, L, LightData.Diffuse, M.Diffuse) * att * Fade * M.BaseColor;
    Spec = SpecularBlinPhongLight(N, L, V, LightData.Specular, M.Specular, M.Roughness) * att * Fade;
    Amb = LightData.Ambient * M.Ambient * att * Fade * M.BaseColor;
    
    OutDiffuse = OutDiffuse + ((Diff + Amb) * LightData.LightColor * LightData.Strength);
    OutSpecular = OutSpecular + Spec * LightData.LightColor * LightData.Strength;
}

void SpotLight(PIXEL_LIGHT_MATERIAL M, float4 posv, float4 nrm, matrix mView, LIGHT LightData, inout float4 OutDiffuse, inout float4 OutSpecular)
{
    //미구현이므로 Light 연산을 하지 않음
    float4 Col = { 0.0f, 0.0f, 0.0f, 0.0f };
    OutDiffuse = OutDiffuse + Col;
    OutSpecular = OutSpecular + Col;
}

void RectLight(PIXEL_LIGHT_MATERIAL M, float4 posv, float4 nrm, matrix mView, LIGHT LightData, inout float4 OutDiffuse, inout float4 OutSpecular)
{
    //미구현이므로 Light 연산을 하지 않음
    float4 Col = { 0.0f, 0.0f, 0.0f, 0.0f };
    OutDiffuse = OutDiffuse + Col;
    OutSpecular = OutSpecular + Col;
}

void EnvLight(PIXEL_LIGHT_MATERIAL M, float4 posv, matrix mInverseView, float4 nrm, inout float4 OutAmbient)
{
    float3 N = normalize(nrm.xyz);
    //posv는 뷰 공간 위치이므로 카메라(원점)에서 표면으로 향하는 시선 벡터
    float3 V = normalize(posv.xyz);
    float3 R = reflect(V, N);

    //반사 벡터를 월드 공간으로 변환
    R = mul(mInverseView, float4(R, 0)).xyz;

    float3 Dir = normalize(R);
    float Roughness = saturate(M.Roughness.r);

    float ReflectionLOD = lerp(0.0f, 14.0f, Roughness);

    //월드 공간 방향을 SphereMap(Equirectangular) UV로 변환
    float2 UV;
    UV.x = atan2(Dir.z, Dir.x) / (2.0f * PI) + 0.5f;
    UV.y = acos(clamp(Dir.y, -1.0f, 1.0f)) / PI;

    OutAmbient = EnvTex.SampleLevel(EnvSampler, UV, ReflectionLOD) * LightColor * LightIntensity * M.BaseColor;
}

//기존 호출 형태 유지 (전역 MaterialConstBuffer 사용) : GPU Instancing 을 쓰지 않는 기존 Shader 가 그대로 컴파일 · 동작함
void CalculateLight(float4 posv, float4 nrm, matrix mView, matrix mInverseView, out float4 OutDiffuse, out float4 OutSpecular, out float4 OutEmissive, out float4 OutAmbient)
{
    CalculateLight(Material, posv, nrm, mView, mInverseView, OutDiffuse, OutSpecular, OutEmissive, OutAmbient);
}

void DirLight(float4 posv, float4 nrm, matrix mView, LIGHT LightData, inout float4 OutDiffuse, inout float4 OutSpecular)
{
    DirLight(Material, posv, nrm, mView, LightData, OutDiffuse, OutSpecular);
}

void PointLight(float4 posv, float4 nrm, matrix mView, LIGHT LightData, inout float4 OutDiffuse, inout float4 OutSpecular)
{
    PointLight(Material, posv, nrm, mView, LightData, OutDiffuse, OutSpecular);
}

void EnvLight(float4 posv, matrix mInverseView, float4 nrm, inout float4 OutAmbient)
{
    EnvLight(Material, posv, mInverseView, nrm, OutAmbient);
}

#endif
