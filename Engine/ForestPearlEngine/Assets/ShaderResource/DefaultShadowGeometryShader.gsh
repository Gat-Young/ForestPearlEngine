//
// Cascade Shadow Map 전용 Geometry Shader
//
// Geometry Shader Instancing을 사용해, 입력 Triangle 하나를 CascadeCount개의 Instance로 복제하고
// 각 Instance를 서로 다른 Cascade의 LightViewProj로 변환해 DepthStencilArray의 각 Cascade Slice에 출력한다.
// CascadeCount는 CASCADE_COUNT Compile Macro로 전달되며, Cascade Count별로 별도의 Geometry Shader
// 목적 파일(Variant)을 미리 컴파일해 둔다 (Runtime에 Shader를 다시 컴파일하지 않음).
//

#include "ShadowRenderData.hlsli"

#ifndef CASCADE_COUNT
#define CASCADE_COUNT 4
#endif

cbuffer ShadowCascadeConstBuffer : register(b0)
{
    matrix LightViewProj[MAX_CASCADE];

    uint CascadeCount;
    float3 Padding;
};

[instance(CASCADE_COUNT)]
[maxvertexcount(3)]
void GS_Main(
    triangle ShadowVSOutput Input[3],
    uint InstanceID : SV_GSInstanceID,
    inout TriangleStream<ShadowGSOutput> OutputStream)
{
    //실제 CascadeCount가 이 Variant의 CASCADE_COUNT보다 작은 경우, 남는 Instance는 아무것도 출력하지 않음
    if (InstanceID >= CascadeCount)
    {
        return;
    }

    ShadowGSOutput Output;
    Output.CascadeIndex = InstanceID;

    [unroll]
    for (uint VertexIndex = 0; VertexIndex < 3; ++VertexIndex)
    {
        Output.Position = mul(LightViewProj[InstanceID], Input[VertexIndex].WorldPosition);
        OutputStream.Append(Output);
    }

    OutputStream.RestartStrip();
}
