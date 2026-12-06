/////////////////////////////////////
//
// PBR 운용 셰이더 코드
// - BumpMapping이 자동으로 동작
//

#ifndef PBR_HLSLI
#define PBR_HLSLI

#include "BumpMapping.hlsli"
#include "LightData.hlsli"
#include "IBL.hlsli"
#include "PBRMaterialData.hlsli"
#include "PlanarReflection.hlsli"

#define     PI                  3.14159265359f

//셰이더 내부에서 사용할 구조체
//Texture 사용시 각각의 Texture를 Sampling한 정보를 넣을 것, 없을 경우 1
//Normal의 경우만 미사용시 float4(0.5f, 0.5f, 1.0f, 1.0f)를 넘길 것
struct PBRSurfaceData
{
    float4 BaseColor;                           //BaseColor <- Albedo, Diffuse 
    float4 Normal;
    float Metallic;
    float Roughness;
    float AmbientOcclusion;
    float3 Emissive;
};

//MATERIAL 구조체 / MaterialConstBuffer(b3)는 PBRMaterialData.hlsli로 분리됨 (LightData.hlsli와 동일한 패턴)

//SkyLight 상수버퍼 (PixelLight.hlsli와 동일, IBL 간접광에 색상/강도를 곱하는 용도)
cbuffer SkyLightConstantBuffer : register(b1)
{
    float4 LightColor;
    float LightIntensity;
};

//조명 계산 함수
void DirLight(PBRSurfaceData InPBRSurfaceData, float4 posv, float4 nrm, matrix mView, LIGHT LightData, float4 F0, inout float3 OutDirectLighting, inout float3 OutIndirectLighting);
void PointLight(PBRSurfaceData InPBRSurfaceData, float4 posv, float4 nrm, matrix mView, LIGHT LightData, float4 F0, inout float3 OutDirectLighting, inout float3 OutIndirectLighting);
void SpotLight(PBRSurfaceData InPBRSurfaceData, float4 posv, float4 nrm, matrix mView, LIGHT LightData, float4 F0, inout float3 OutDirectLighting, inout float3 OutIndirectLighting);
void RectLight(PBRSurfaceData InPBRSurfaceData, float4 posv, float4 nrm, matrix mView, LIGHT LightData, float4 F0, inout float3 OutDirectLighting, inout float3 OutIndirectLighting);


//BRDF 연산 : 광원 종류와 무관한 순수 재질 응답 (N/V/L은 전부 같은 공간이어야 함, 광원별 연산은 DirLight/PointLight가 담당)
float4 Diffuse_BRDF(PBRSurfaceData MaterialSurfaceData);
float4 Specular_BRDF(float4 N, float4 V, float4 L, PBRSurfaceData MaterialSurfaceData, float4 F0);

///////////////////////////////////////
//
// D 함수
//
//

float4 NDF(float4 N, float4 H, float4 smooth, float ka);
float D_Beckmann(float Roughness, float NH);
float D_GGX(float Roughness, float NH);

//계산 함수
float4 CookTorrance(float4 D, float4 F, float4 G, float NL, float NV);

/////////////////////////////////////////
//
// F 함수
//
//
float4 SchlickFresnel(float4 R0, float4 V, float4 H);
float4 UE_SchlickFresnel(float4 R0, float4 V, float4 H);

/////////////////////////////////////////
//
// G 함수
//
//

//GGX 용
float G_SmithGGX(float Roughness, float NV, float NL);
float G_SchlickGGX(float Roughness, float NoV, float NoL);

//Beckmann 용
float G1_Beckmann(float a, float NoX);
float G_SmithBeckmann(float Roughness, float NoV, float NoL);

//초기 CookTorrance 반사 모델
float G_CookTorrance(float NoV, float NoL, float NoH, float VoH);


//입력 구조체 PBRSurfaceData를 받는다
//해당 구조체에 TextureMap을 통한 값 정보를 담아서 보낸다.
//없다면 모든 값을 1로하여 보낸다.
//Shadow : CascadeShadow에서 계산된 값으로, DirectLighting에만 곱해서 적용한다 (IBL/Emissive는 그대로 유지한다)
//PBR은 직접광(Direct Lighting)만 계산해서 out으로 넘긴다
void CalculatePBR(PBRSurfaceData InPBRSurfaceData, float4 posv, float4 nrm, float4 T, matrix mWV, matrix mView, matrix mInverseView, float Shadow,
    out float3 OutDirectLighting, out float3 OutEmissive, out float OutAlpha)
{
    PBRSurfaceData MaterialSurfaceData;
    MaterialSurfaceData.BaseColor = InPBRSurfaceData.BaseColor * Material.BaseColor;

    float3 Normal;

    CalculateBumpNormal(InPBRSurfaceData.Normal, T, nrm.xyz, mWV, Material.NormalStrength, Normal);

    MaterialSurfaceData.Normal = float4(Normal, 0.0f);

    MaterialSurfaceData.Metallic = saturate(InPBRSurfaceData.Metallic * Material.Metallic);

    MaterialSurfaceData.Roughness = saturate(InPBRSurfaceData.Roughness * Material.Roughness);

    MaterialSurfaceData.AmbientOcclusion = saturate(InPBRSurfaceData.AmbientOcclusion * Material.AmbientOcclusion);

    MaterialSurfaceData.Emissive = InPBRSurfaceData.Emissive * Material.Emissive * Material.EmissiveIntensity;

    //F0(수직 입사 반사율) : Direct Lighting 전용으로 여기서 계산
    float4 F0 = lerp(0.08 * Material.Specular, MaterialSurfaceData.BaseColor, MaterialSurfaceData.Metallic);
    //직접광(PBR) 결과
    float3 DirectLighting = 0.0f;
    float3 IndirectLighting = 0.0f;


    for (uint i = 0; i < min(LightCnt, (uint) Light_MAX); ++i)
    {
        switch (Light[i].LightType)
        {
            case LightType_Direction:
                DirLight(MaterialSurfaceData, posv, MaterialSurfaceData.Normal, mView, Light[i], F0, DirectLighting, IndirectLighting);
                break;

            case LightType_Point:
                PointLight(MaterialSurfaceData, posv, MaterialSurfaceData.Normal, mView, Light[i], F0, DirectLighting, IndirectLighting);
                break;

            case LightType_Spot:
                //SpotLight(MaterialSurfaceData, posv, MaterialSurfaceData.Normal, mView, Light[i], F0, DirectLighting, IndirectLighting);
                break;

            case LightType_Rect:
                //RectLight(MaterialSurfaceData, posv, MaterialSurfaceData.Normal, mView, Light[i], F0, DirectLighting, IndirectLighting);
                break;
        }
    }

    OutDirectLighting = DirectLighting * Shadow;
    OutEmissive = MaterialSurfaceData.Emissive;

    //Alpha는 Material만이 아니라 텍스처(InPBRSurfaceData)까지 반영된 MaterialSurfaceData.BaseColor.a를 사용
    OutAlpha = MaterialSurfaceData.BaseColor.a;
}

//IBL도 CalculatePBR과 동일하게 원본 Surface 데이터(InPBRSurfaceData, posv, nrm, T, mWV, mView, mInverseView)를
//그대로 넘겨받아서, CalculatePBR 내부와 동일한 Material 반영/BumpNormal/World Space 변환/F0 계산을
//독립적으로 다시 수행한 뒤 IBL.hlsli(CalculateIBL)을 호출한다 (CalculatePBR과 서로 호출하지 않는 별개 경로)
float3 CalculatePBRIBL(PBRSurfaceData InPBRSurfaceData, float4 posv, float4 nrm, float4 T, matrix mWV, matrix mView, matrix mInverseView)
{
    PBRSurfaceData MaterialSurfaceData;
    MaterialSurfaceData.BaseColor = InPBRSurfaceData.BaseColor * Material.BaseColor;

    float3 Normal;

    CalculateBumpNormal(InPBRSurfaceData.Normal, T, nrm.xyz, mWV, Material.NormalStrength, Normal);

    MaterialSurfaceData.Normal = float4(Normal, 0.0f);

    MaterialSurfaceData.Metallic = saturate(InPBRSurfaceData.Metallic * Material.Metallic);

    MaterialSurfaceData.Roughness = saturate(InPBRSurfaceData.Roughness * Material.Roughness);

    MaterialSurfaceData.AmbientOcclusion = saturate(InPBRSurfaceData.AmbientOcclusion * Material.AmbientOcclusion);

    float4 F0 = lerp(0.08 * Material.Specular, MaterialSurfaceData.BaseColor, MaterialSurfaceData.Metallic);

    float3 WorldNormal = normalize(mul(mInverseView, float4(MaterialSurfaceData.Normal.xyz, 0.0f)).xyz);
    float3 ViewDir = normalize(-posv.xyz);
    float3 WorldViewDir = normalize(mul(mInverseView, float4(ViewDir, 0.0f)).xyz);

    return CalculateIBL(WorldNormal, WorldViewDir, MaterialSurfaceData.BaseColor.rgb, MaterialSurfaceData.Roughness, MaterialSurfaceData.Metallic, MaterialSurfaceData.AmbientOcclusion, F0.rgb).rgb;
}

//Planar Reflection도 IBL과 마찬가지로 CalculatePBR과 동일한 원본 Surface 데이터를 그대로 넘겨받아서,
//CalculatePBR 내부와 동일한 연산을 독립적으로 다시 수행한 뒤 PlanarReflection.hlsli
//(CalculatePlanarReflectionColor)를 호출한다
float3 CalculatePBRPlanarReflection(PBRSurfaceData InPBRSurfaceData, float4 posv, float4 nrm, float4 T, matrix mWV, matrix mView, matrix mInverseView, float4 ReflectionClip)
{
    PBRSurfaceData MaterialSurfaceData;
    MaterialSurfaceData.BaseColor = InPBRSurfaceData.BaseColor * Material.BaseColor;

    float3 Normal;

    CalculateBumpNormal(InPBRSurfaceData.Normal, T, nrm.xyz, mWV, Material.NormalStrength, Normal);

    MaterialSurfaceData.Normal = float4(Normal, 0.0f);

    MaterialSurfaceData.Metallic = saturate(InPBRSurfaceData.Metallic * Material.Metallic);

    float3 WorldNormal = normalize(mul(mInverseView, float4(MaterialSurfaceData.Normal.xyz, 0.0f)).xyz);
    float3 ViewDir = normalize(-posv.xyz);
    float3 WorldViewDir = normalize(mul(mInverseView, float4(ViewDir, 0.0f)).xyz);

    return CalculatePlanarReflectionColor(ReflectionClip, WorldNormal, WorldViewDir, MaterialSurfaceData.BaseColor, MaterialSurfaceData.Metallic);
}

void DirLight(PBRSurfaceData InPBRSurfaceData, float4 posv, float4 nrm, matrix mView, LIGHT LightData, float4 F0, inout float3 OutDirectLighting, inout float3 OutIndirectLighting)
{
    //광원별 연산 : Directional Light는 L이 고정 방향(월드 스페이스 Direction -> 뷰 스페이스로 변환)
    float4 N = nrm; N.w = 0; N = normalize(N);
    float4 L = LightData.Direction; L.w = 0;
    L = normalize(mul(mView, L));

    float4 P = posv; P.w = 0;
    float4 V = normalize(-P);

    float NoL = saturate(dot(N, L));
    float3 DiffuseRadiance = LightData.Diffuse.rgb * LightData.Strength;
    float3 SpecularRadiance = LightData.Specular.rgb * LightData.Strength;

    //BRDF 연산 : 광원 종류와 무관한 순수 재질 응답
    float4 Diffuse = Diffuse_BRDF(InPBRSurfaceData);
    float4 Specular = Specular_BRDF(N, V, L, InPBRSurfaceData, F0);

    OutDirectLighting += (Diffuse.rgb * DiffuseRadiance + Specular.rgb * SpecularRadiance) * NoL * LightData.LightColor.rgb;
}
void PointLight(PBRSurfaceData InPBRSurfaceData, float4 posv, float4 nrm, matrix mView, LIGHT LightData, float4 F0, inout float3 OutDirectLighting, inout float3 OutIndirectLighting)
{
    //광원별 연산 : Point Light는 위치 기반 L + 거리 감쇠
    float4 ViewLightPosition = mul(mView, LightData.LightPosition);
    float4 L = float4((ViewLightPosition.xyz - posv.xyz), 0.0f);

    float4 N = float4(nrm.xyz, 0.0f);
    N = normalize(N);

    posv.w = 0;
    float4 V = normalize(-posv);

    float Distance = max(length(L), 0.01f);

    //광원 도달 거리 벗어남
    if (Distance > LightData.Range)
        return;

    //정규화
    L /= Distance;

    //거리 감쇠 공식
    float UnderAtt = (LightData.Attenuation.x + LightData.Attenuation.y * Distance + LightData.Attenuation.z * Distance * Distance);
    float Att = 1.0f / max(UnderAtt, 0.0001f);

    //Ambient SmoothStep
    float Fade = 1.0f - smoothstep(LightData.Range * 0.8f, LightData.Range, Distance);

    float NoL = saturate(dot(N, L));
    float3 DiffuseRadiance = LightData.Diffuse.rgb * LightData.Strength * Att * Fade;
    float3 SpecularRadiance = LightData.Specular.rgb * LightData.Strength * Att * Fade;

    //BRDF 연산 : Directional Light와 동일한 순수 재질 응답 함수를 그대로 재사용
    float4 Diffuse = Diffuse_BRDF(InPBRSurfaceData);
    float4 Specular = Specular_BRDF(N, V, L, InPBRSurfaceData, F0);

    OutDirectLighting += (Diffuse.rgb * DiffuseRadiance + Specular.rgb * SpecularRadiance) * NoL * LightData.LightColor.rgb;
}

//////////////////////////
//
//BRDF 연산 : 광원 종류와 무관한 순수 재질 응답 (Lambertian Diffuse)
//
float4 Diffuse_BRDF(PBRSurfaceData MaterialSurfaceData)
{
     //확산색 결정 : 비 Metallic 지역의 입자별 반사색 ★
    //float4 diff0 = MaterialSurfaceData.BaseColor;                                                                                                                 //<방식0> Base 일괄 선택 (NG, "페인트 벗겨진 금속 부위" 표현 불가)★
    float4 diff0 = MaterialSurfaceData.BaseColor - MaterialSurfaceData.BaseColor * MaterialSurfaceData.Metallic;                                                    //<방식1> 비금속지역 일괄 선택 ★
    //float4 diff0 = lerp(MaterialSurfaceData.BaseColor,  0.08*(1-MaterialSurfaceData.BaseColor * MaterialSurfaceData.Metallic), MaterialSurfaceData.Metallic);     //<방식2> 금속-비금속 지역 보간.★

    //diff = albedo / π (irradiance * NoL은 광원별 연산(DirLight/PointLight)에서 곱함)
    return diff0 / PI;
}

//BRDF 연산 : 광원 종류와 무관한 순수 재질 응답 (Cook-Torrance Specular)
float4 Specular_BRDF(float4 N, float4 V, float4 L, PBRSurfaceData MaterialSurfaceData, float4 F0)
{
    //하프벡터 계산.
    float4 H = normalize(L + V);

    float n_l = dot(N, L);
    float n_v = dot(N, V);
    float NH = saturate(dot(N.xyz, H.xyz));

    float4 D = D_GGX(MaterialSurfaceData.Roughness, NH);
    float4 F = UE_SchlickFresnel(F0, V, H); //UE 방식 프레넬 (F90 보정 포함) ★
    float4 G = G_SchlickGGX(MaterialSurfaceData.Roughness, saturate(n_v), saturate(n_l));

    return CookTorrance(D, F, G, n_l, n_v); //Cook-Torrance 표준.★
}

float4 NDF(float4 N, float4 H, float4 smooth, float ka)
{
        //ND 편차 <테스트>
    //float a = 1;                                     //미세면 노말 연산 없음, 기본값 처리됨. "수퍼 골드"
    //float a = 64;                                    //보통 거침, 광택.
    //float a = 128;                                   //보통 매끈, 더 광택.
    //float a = 512;                                   //아주 매끈, 더 고광택.
    //float a = smooth.r * 1;                          //100% 거침, 광택 0
    //float a = smooth.r * 8;                          //아주 거침, 광택 극소, 미량.
    //float a = smooth.r * 16;                         //거침, 광택 적음,
    //float a = smooth.r * 32;                         //덜 거침, 광택 적음, 더 부드러운 광택 ★
    //float a = smooth.r * 64;                         //약간 거침, 광택 있음, 부드러운 광택, 매끈 없음. 
    //float a = smooth.r * 128;                        //보통 거침, 광택, 금속 광택, (기준)★
    //float a = smooth.r * 256;                        //약한 거침, 광택x2, 더 금속 광택, ★   
    //float a = smooth.r * 512;                        //매끈, 더 광택, 더 강한 금속 광택.
    //float a = smooth.r * 1024;                       //아주 매끈, 고 광택, 피막 광택.
    
    float a = smooth.r * ka; //ND 분표도, 광택량, rough 값으로 조절.★    
    
    
    //미세면 노말 분포 함수 (D) : BlinnPhong 사용.★
    //float4 D = 1;
    float4 D = ((a + 2) / (2 * PI)) * pow(dot(N, H), a); //BlinnPhong NDF 기본.     
    //float4 D = ((a+4)/(4*PI))*pow(dot(N,H), a);      //BlinnPhong NDF 기본 x2
    //float4 D = ((a+8)/8)*pow(dot(N,H), a);           //BlinnPhong NDF 기본 x4 
    
    return D;
}

float D_GGX(float Roughness, float NH)
{
    float R = clamp(Roughness, 0.045f, 1.0f);

    float a = R * R;
    float a2 = a * a;

    float NH2 = NH * NH;
    float d = (1.0f - NH2) + a2 * NH2;

    return a2 / (PI * d * d);
}

float D_Beckmann(float Roughness, float NH)
{
    float R = clamp(Roughness, 0.045f, 1.0f);

    float a = R * R;
    float a2 = a * a;
    
    NH = saturate(NH);
    
    // 0으로 나누는 문제 방지
    if (NH <= 0.0001f)
        return 0.0f;

    float NH2 = NH * NH;
    float NH4 = NH2 * NH2;

    float Exponential = exp((NH2 - 1.0f) / (a2 * NH2));

    return Exponential / (PI * a2 * NH4);
}

//계산 함수
float4 CookTorrance(float4 D, float4 F, float4 G, float NL, float NV)
{
    if (NL <= 0.0f || NV <= 0.0f)
        return 0.0f;

    float Denominator =
        max(4.0f * NL * NV, 0.000001f);
    
    // 추후 감쇠 배율 테스트 4pi , 8pi, 16pi
    // 현재 표준
    return (F * G * D) / Denominator;
}

/////////////////////////////////////////////////////////////////////
//
// Fresnel 반사 함수 : F 함수
//
//

float4 SchlickFresnel(float4 R0 , float4 V, float4 H)
{
    float base = 1.0f - saturate(dot(V.xyz, H.xyz));
    float exponential = pow(base, 5.0f);

    float4 fresnel = exponential + R0 * (1.0f - exponential);

    return fresnel;
}

float4 UE_SchlickFresnel(float4 R0, float4 V, float4 H)
{
    float base = 1.0f - saturate(dot(V.xyz, H.xyz));
    float exponential = pow(base, 5.0f);

    float F90 = saturate(50.0f * R0.g);

    float4 fresnel = F90 * exponential
                   + R0 * (1.0f - exponential);

    return fresnel;
}

/////////////////////////////////////////////////////////
//
// G 함수
//
//

float G_SmithGGX(float Roughness, float NV, float NL)
{
    float R = clamp(Roughness, 0.045f, 1.0f);

    float a = R * R;
    float a2 = a * a;

    NV = saturate(NV);
    NL = saturate(NL);

    // 시선 방향의 미세면 가림
    float Gv = (2.0f * NV) / (NV + sqrt(a2 + (1.0f - a2) * NV * NV));

    // 광원 방향의 미세면 차폐
    float Gl = (2.0f * NL) / (NL + sqrt(a2 + (1.0f - a2) * NL * NL));

    return Gv * Gl;
}

float G_SchlickGGX(float Roughness, float NoV, float NoL)
{
    float R = clamp(Roughness, 0.045f, 1.0f);

    float r = R + 1.0f;
    float k = (r * r) / 8.0f;
    
    /* IBL, BRDF 적분에 Schlick-GGX 근사 사용시 변경
        float k = (R * R) / 2.0f;
        Direct Lighting용 Roughness 보정을 IBL에 그대로 적용하면 스침각에서 반사가 지나치게 어두워질 수 있음
    */

    NoV = saturate(NoV);
    NoL = saturate(NoL);

    float Gv = NoV / (NoV * (1.0f - k) + k);
    float Gl = NoL / (NoL * (1.0f - k) + k);

    return Gv * Gl;
}

float G_SmithBeckmann(float Roughness, float NoV, float NoL)
{
    float R = clamp(Roughness, 0.045f, 1.0f);
    float a = R * R;

    float Gv = G1_Beckmann(a, NoV);
    float Gl = G1_Beckmann(a, NoL);

    return Gv * Gl;
}

float G1_Beckmann(float a, float NoX)
{
    NoX = saturate(NoX);

    if (NoX <= 0.0f)
        return 0.0f;

    if (NoX >= 1.0f)
        return 1.0f;

    float NoX2 = NoX * NoX;

    float c = NoX / (a * sqrt(1.0f - NoX2));

    if (c >= 1.6f)
        return 1.0f;

    float c2 = c * c;

    return saturate(
        (3.535f * c + 2.181f * c2) /
        (1.0f + 2.276f * c + 2.577f * c2)
    );
}


float G_CookTorrance(float NoV, float NoL, float NoH, float VoH)
{
    NoV = saturate(NoV);
    NoL = saturate(NoL);
    NoH = saturate(NoH);
    VoH = saturate(VoH);

    // 유효하지 않은 반사 방향 처리
    if (VoH <= 0.0001f)
        return 0.0f;

    float Gv = (2.0f * NoH * NoV) / VoH;
    float Gl = (2.0f * NoH * NoL) / VoH;

    return min(1.0f, min(Gv, Gl));
}

#endif