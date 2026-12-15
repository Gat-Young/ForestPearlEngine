//
// Cascade Shadow Map 전용 Vertex Shader
//
// Model Position을 World Position으로만 변환해 Geometry Shader로 넘긴다.
// View/Projection 연산은 하지 않는다 (Cascade별 LightViewProj는 Geometry Shader에서 적용).
// 일반 Mesh Shader와 달리 Position Vertex Buffer만 사용하며, Normal/Color/UV/Tangent는 입력받지 않는다.
//

#include "ShadowRenderData.hlsli"

cbuffer ShadowObjectConstBuffer : register(b0)
{
    matrix WorldMatrix;
};

ShadowVSOutput VS_Main(float4 Position : POSITION)
{
    ShadowVSOutput Output;

    Output.WorldPosition = mul(WorldMatrix, Position);

    return Output;
}
