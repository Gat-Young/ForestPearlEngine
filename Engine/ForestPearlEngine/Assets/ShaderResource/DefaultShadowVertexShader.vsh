//
// Cascade Shadow Map 전용 Vertex Shader
//
// Model Position을 World Position으로만 변환해 Geometry Shader로 넘긴다.
// View/Projection 연산은 하지 않는다 (Cascade별 LightViewProj는 Geometry Shader에서 적용).
// 일반 Mesh Shader와 달리 Position Vertex Buffer만 사용하며, Normal/Color/UV/Tangent는 입력받지 않는다.
//

#include "ShadowRenderData.hlsli"
#include "ShaderSlot.hlsli"

//Mesh 마다 World Matrix 하나를 담은 StructuredBuffer (Instancing Draw 는 Instance 수만큼, 일반 Draw 는 1개)
//Object 상수 버퍼(b0)와 UseInstancing 분기 없이 이 Buffer 하나로 통합 : 일반 Draw 도 InstanceID 가 0 이라 Buffer[0] 을 읽음
//(LightViewProj 는 Geometry Shader 가 Cascade 별로 적용하므로 전체 MVP 가 필요 없고 World Matrix 만 전달)
//일반 Mesh 의 MeshMVPBuffer 와 같은 Slot(t120) 이지만 Element 가 matrix 하나(64 Byte)인 별도의 Buffer 이며, ShadowPass 에서만 바인딩됨
StructuredBuffer<matrix> ShadowWorldBuffer : register(SB_MESH_MVP);

ShadowVSOutput VS_Main(float4 Position : POSITION, uint InstanceID : SV_InstanceID)
{
    ShadowVSOutput Output;

    Output.WorldPosition = mul(ShadowWorldBuffer[InstanceID], Position);

    return Output;
}
