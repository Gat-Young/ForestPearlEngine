#ifndef SHADOW_RENDER_DATA_HLSLI
#define SHADOW_RENDER_DATA_HLSLI

//한 Light가 가질 수 있는 최대 Cascade 개수 (FPRenderingCommon.h의 Cascade_MAX, CascadeShadow.hlsli의 MAX_CASCADE와 일치해야 함)
#define MAX_CASCADE 8

//Shadow Vertex Shader -> Geometry Shader 전달용 (World Position만 전달. View/Projection 연산은 Cascade별로 Geometry Shader에서 수행)
struct ShadowVSOutput
{
    float4 WorldPosition : POSITION0;
};

//Shadow Geometry Shader 출력
//SV_RenderTargetArrayIndex로 DepthStencilArray의 Cascade Slice를 선택해 Layered Rendering으로 출력
struct ShadowGSOutput
{
    float4 Position : SV_POSITION;
    uint CascadeIndex : SV_RenderTargetArrayIndex;
};

#endif
