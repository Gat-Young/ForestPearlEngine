#ifndef CASCADE_SHADOW_HLSLI
#define CASCADE_SHADOW_HLSLI

//Cascade ShadowMap
//텍스처 배열 형태 : 각각의 레이어가 Cascade 1개에 대응됨.
Texture2DArray<float> CascadeShadowMap : register(t123);

//텍스처 샘플러 (비교샘플러)  기본값은 s0
SamplerComparisonState ShadowSampler : register(s13);       //PCF Percentage Closer Filtering

//한 Light가 가질 수 있는 최대 Cascade 개수 (FPDirectionalLightComponent::SetCascadeCount()의 Clamp 값과 일치해야 함)
#define MAX_CASCADE 8

//Cascade Shadow에 필요한 상수버퍼 (Pixel Shader에서 Shadow 샘플링 시 사용)
cbuffer CascadeShadowConstBuffer : register(b13)
{
    float4x4 mLightViewProj[MAX_CASCADE];           //Shadow Map 투영 좌표 계산

    float CascadeNear[MAX_CASCADE];                 //Cascade 시작 깊이
    float CascadeFar[MAX_CASCADE];                  //Cascade 종료 깊이 및 선택
    float CascadeDepthRange[MAX_CASCADE];            //Light Projection의 Far-Near, Bias 정규화

    //HLSL은 float 배열 다음에 오는 스칼라를 배열 마지막 레지스터의 남는 12B에 끼워 넣어(Offset 884),
    //항상 16B 단위로 배치되는 C++ 구조체(CascadeCount가 Offset 896)와 어긋나 버림. 12B Padding으로 정렬을 맞춤
    float3 PaddingCascadeDepthRangeAlign;

    uint CascadeCount;                               //Cascade 개수
    float DynamicShadowDistance;                     //최대 그림자 적용 거리
    float CascadeTransitionFraction;                 //Cascade Blending

    float ShadowDistanceFadeoutFraction;             //거리 기반 Shadow Fade Out
    float ShadowBias;                                //깊이 비교 보정 (고정값)
    float ShadowSlopeBias;                           //Slope-Scaled Bias 계수
    uint CastShadow;                                  //그림자 적용 여부
    float PaddingCascadeShadow;                                   //16B 배수 유지용 Padding

    float3 LightDirectionView;                       //Slope-Scaled Bias 계산용 View Space 빛 방향
};

uint SelectCascade(float ViewDepth)
{

    for (uint i = 0; i < CascadeCount; ++i)
    {
        if (ViewDepth <= CascadeFar[i])
            return i;
    }

    return CascadeCount;
}

//Bias : 호출부에서 미리 계산한 (고정 Bias + Slope-Scaled Bias) 값
float SampleCascadeShadow(float4 WorldPos, uint Index, float Bias)
{
    float4 LightClip = mul(mLightViewProj[Index], WorldPos);

    float3 NDC = LightClip.xyz / LightClip.w;

    float2 UV;

    UV.x = NDC.x * 0.5f + 0.5f;
    UV.y = 0.5f - NDC.y * 0.5f;

    if (any(UV < 0.0f) || any(UV > 1.0f) || NDC.z < 0.0f || NDC.z > 1.0f)
    {
        return 1.0f;
    }

    //Cascade별 깊이 범위에 따른 Bias 정규화
    float NormalizedBias = Bias / max(CascadeDepthRange[Index], 0.000001f);
    float CompareDepth = NDC.z - NormalizedBias;

    //ShadowResolution을 몰라도 되도록 텍스처 크기를 직접 조회해 텍셀 크기 계산
    uint MapWidth, MapHeight, MapElements;
    CascadeShadowMap.GetDimensions(MapWidth, MapHeight, MapElements);
    float2 TexelSize = 1.0f / float2(MapWidth, MapHeight);

    //3x3 PCF : ShadowSampler 자체가 이미 2x2 하드웨어 Bilinear 비교 샘플링이라,
    //9탭을 더 섞으면 그림자 경계의 계단현상(Texel 격자가 그대로 비치는 현상)이 크게 줄어듦
    float Shadow = 0.0f;
    [unroll]
    for (int y = -1; y <= 1; ++y)
    {
        [unroll]
        for (int x = -1; x <= 1; ++x)
        {
            float2 Offset = float2(x, y) * TexelSize;
            Shadow += CascadeShadowMap.SampleCmpLevelZero(ShadowSampler, float3(UV + Offset, Index), CompareDepth);
        }
    }

    return Shadow / 9.0f;
}

//ViewNormal : 표면의 View Space Normal (Slope-Scaled Bias 계산용, 기존 Lighting에서 쓰는 N과 동일한 값을 그대로 넘기면 됨)
float CalculateShadow(float4 WorldPos, float ViewDepth, float3 ViewNormal)
{
    if (CastShadow == 0 || CascadeCount == 0) return 1.0f;

    if (CascadeCount > MAX_CASCADE) return 1.0f;

    uint Index = SelectCascade(ViewDepth);

    if (Index >= CascadeCount) return 1.0f;

    //빛과 표면이 이루는 각도가 커질수록(= 거의 평행해질수록) Bias를 더 키워서,
    //경사면에서 Shadow Map Texel 격자를 따라 생기는 계단형 자기 그림자(Self-Shadowing Terracing)를 줄임
    float NdotL = saturate(dot(normalize(ViewNormal), normalize(LightDirectionView)));
    float SlopeScale = sqrt(saturate(1.0f - NdotL * NdotL)) / max(NdotL, 0.05f);
    SlopeScale = min(SlopeScale, 3.0f);  //과도한 그림자 분리(Peter-Panning) 방지용 Clamp

    float TotalBias = ShadowBias + ShadowSlopeBias * SlopeScale;

    //현재 Cascade의 그림자 계산
    float ShadowFactor = SampleCascadeShadow(WorldPos, Index, TotalBias);

    //Cascade Blending
    //마지막 Cascade가 아닌 경우에만 처리
    if (Index + 1 < CascadeCount)
    {
        float BlendEnd = CascadeFar[Index];

        float BlendRange = (CascadeFar[Index] - CascadeNear[Index]) * saturate(CascadeTransitionFraction);

        float BlendStart = BlendEnd - BlendRange;

        //Blending 영역인 경우
        if (BlendRange > 0.0f && ViewDepth > BlendStart)
        {
            //다음 Cascade의 그림자 계산
            float NextShadow = SampleCascadeShadow(WorldPos, Index + 1, TotalBias);

            //Cascade Blending 비율 계산
            float BlendFactor = saturate( (ViewDepth - BlendStart) / BlendRange);

            ShadowFactor = lerp( ShadowFactor, NextShadow, BlendFactor);
        }
    }

    if (ViewDepth >= DynamicShadowDistance) return 1.0f;
    //거리 기반 Shadow Fade Out
    float FadeRange = DynamicShadowDistance * saturate(ShadowDistanceFadeoutFraction);

    float FadeStart = DynamicShadowDistance - FadeRange;

    if (FadeRange > 0.0f && ViewDepth > FadeStart)
    {
        float FadeFactor = saturate( (ViewDepth - FadeStart) / FadeRange);

        ShadowFactor = lerp(ShadowFactor, 1.0f, FadeFactor);
    }

    return ShadowFactor;
}

//===================================================================
//Shadow Position Distortion
//Shadow Map을 샘플링하기 전에 Terracing/Self-Shadowing Artifact을 줄이기 위해
//World Position을 Normal 또는 HeightMap 기준으로 미리 왜곡시켜주는 함수들
//ShadowDistortionStrength는 상수버퍼에 두지 않고, 호출하는 셰이더 코드에서 직접 넘겨받아 사용한다
//===================================================================

//WorldNormal 방향으로 WorldPos를 밀어내 Shadow Acne/Self-Shadowing Terracing을 줄이는 Normal Offset 방식
//DistortionStrength : 밀어낼 거리(World 단위), 호출부에서 Material/Light 특성에 맞춰 넘겨줌
float4 CalculateNormalDistortedShadowPosition(float4 WorldPos, float3 WorldNormal, float DistortionStrength)
{
    float3 DistortedPos = WorldPos.xyz + normalize(WorldNormal) * DistortionStrength;

    return float4(DistortedPos, WorldPos.w);
}

//HeightMap의 높이값을 이용해 WorldPos를 Normal 방향으로 밀어내는 방식
//Height : HeightMap에서 호출부가 미리 샘플링해 넘겨주는 높이값(0~1), 이 함수 내부에서는 텍스처를 직접 샘플링하지 않음
//DistortionStrength : Height 샘플값에 곱해질 왜곡 강도(World 단위), 호출부에서 넘겨줌
float4 CalculateHeightMapDistortedShadowPosition(float4 WorldPos, float Height, float3 WorldNormal, float DistortionStrength)
{
    float3 DistortedPos = WorldPos.xyz + normalize(WorldNormal) * (Height * DistortionStrength);

    return float4(DistortedPos, WorldPos.w);
}

//Normal 왜곡과 HeightMap 왜곡을 모두 적용해 최종 Shadow 샘플링 위치를 구하는 Full Position Distortion
//Height : HeightMap에서 호출부가 미리 샘플링해 넘겨주는 높이값(0~1)
//NormalDistortionStrength, HeightDistortionStrength를 각각 독립적으로 넘겨받아 두 효과를 누적시킴
float4 CalculateFullDistortedShadowPosition(float4 WorldPos, float3 WorldNormal, float Height, float NormalDistortionStrength, float HeightDistortionStrength)
{
    float4 NormalDistorted = CalculateNormalDistortedShadowPosition(WorldPos, WorldNormal, NormalDistortionStrength);

    return CalculateHeightMapDistortedShadowPosition(NormalDistorted, Height, WorldNormal, HeightDistortionStrength);
}

//HeightMap 기반 Self-Shadowing : 표면에서 Light 방향으로 Height Field를 레이마칭하며 가려짐 여부를 판정
//UV : 현재 픽셀의 HeightMap 샘플링 좌표, SurfaceHeight : 해당 UV에서의 실제 높이(World 단위)
//LightDirectionWorld : 표면에서 Light를 향하는 방향(World Space, 정규화 불필요)
//UVPerWorldUnit : World 1단위 이동 시 변하는 UV 비율(텍셀 밀도), HeightScale : HeightMap 샘플값(0~1)을 World 높이로 변환하는 배율
//MaxDistance : 레이마칭을 진행할 최대 World 거리, StepCount : 레이마칭 샘플 수(많을수록 정밀하지만 비용 증가)
float CalculateHeightMapSelfShadow(Texture2D<float> HeightMap, SamplerState HeightMapSampler, float2 UV, float SurfaceHeight, float3 LightDirectionWorld, float2 UVPerWorldUnit, float HeightScale, float MaxDistance, uint StepCount)
{
    float3 LightDir = normalize(LightDirectionWorld);

    //빛이 지평선에 거의 수평이거나 Step이 없으면 레이마칭이 의미가 없으므로 그대로 밝게 처리
    if (LightDir.y <= 0.001f || StepCount == 0)
    {
        return 1.0f;
    }

    float StepDistance = MaxDistance / (float) StepCount;

    //한 스텝 이동 시 UV 변화량과 Ray 높이 증가량 (World 거리 -> HeightMap UV/높이 단위로 변환)
    float2 StepUV = LightDir.xz * StepDistance * UVPerWorldUnit;
    float StepRayHeight = LightDir.y * StepDistance;

    float2 CurrentUV = UV;
    float CurrentRayHeight = SurfaceHeight;

    float Shadow = 1.0f;

    [loop]
    for (uint i = 1; i <= StepCount; ++i)
    {
        CurrentUV += StepUV;
        CurrentRayHeight += StepRayHeight;

        //UV가 [0,1]을 벗어나도 여기서 중단하지 않음 : HeightMapSampler가 Wrap이면 Tiling된 반복 패턴을
        //그대로 따라가며 레이마칭해야 하고(끝에서 끊으면 Tiling 경계에서 자기 그림자가 사라짐),
        //Clamp라면 가장자리 Texel이 반복 샘플링될 뿐이라 결과에 지장이 없음
        float TerrainHeight = HeightMap.SampleLevel(HeightMapSampler, CurrentUV, 0) * HeightScale;

        //Ray보다 지형이 높으면 빛이 가려짐 (Self-Shadowing)
        if (TerrainHeight > CurrentRayHeight)
        {
            Shadow = 0.0f;
            break;
        }
    }

    return Shadow;
}
#endif
