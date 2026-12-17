//
// 배 물거품 VertexShader : 수면에 눕힌 판 (ShipWakeEffectSystem 전용, Engine FXParticleVertexShader 를 복사해 고침)
//
//  Plane_StaticMesh의 정점 위치는 쓰지 않고 UV로 네 모서리를 만든다 → 메쉬 방향과 무관하게 동작
//  Effect의 월드 위치 = 판 가운데
//
//  판은 늘 수평 (Y 위 축에 직각) : 카메라 쪽으로 돌지 않음
//    u 축 (텍스처 가로, u = 0 → 1) = Axis.xyz (월드, 수평, 정규화)
//    v 축 = 위(0,1,0) × Axis : 수면 위에서 u 축에 직각
//    Size.x = u 축 길이, Size.y = v 축 길이
//
// ★ 엔진 행렬은 C++ 행우선 그대로 올라옴 → HLSL에서는 mul(행렬, 벡터) 순서 (DefaultVertexShader와 같음)

//Instance별 MVP (RenderingData::MVPConstBuffer 와 1:1, EffectRenderPass 가 t0 에 바인딩) : Position 을 Location 삼아 계산됨
struct MVPConstBuffer
{
    matrix World;
    matrix InverseWorld;
    matrix TranseposeWorld;
    matrix InverseTranseposeWorld;

    matrix View;
    matrix InverseView;
    matrix TranseposeView;
    matrix InverseTranseposeView;

    matrix Proj;
    matrix InverseProj;
    matrix TranseposeProj;
    matrix InverseTranseposeProj;

    matrix WV;
    matrix InverseWV;
    matrix TranseposeWV;
    matrix InverseTranseposeWV;

    matrix WVP;
    matrix InverseWVP;
    matrix TranseposeWVP;
    matrix InverseTranseposeWVP;
};

StructuredBuffer<MVPConstBuffer> MVPCBBuffer : register(t0);

//Instance 데이터 (RenderingData::FXInstanceItem 과 1:1 대응, EffectRenderPass 가 t10 에 바인딩)
//  Color = 이펙트 코드가 FPEffectRenderData.Color 로 넣은 값 (머티리얼 JSON 파라미터 아님)
struct FXInstanceItem
{
    float4 Axis;    //xyz = 판 u 축 (월드, 수평, 정규화), w = 안 씀
    float4 Size;    //x = u 축 길이, y = v 축 길이, zw = 안 씀
    float4 Color;
};

StructuredBuffer<FXInstanceItem> InstanceBuffer : register(t10);

struct VSOutput
{
    float4 pos : SV_POSITION;
    float2 uv  : TEXCOORD0;
    nointerpolation uint InstanceID : TEXCOORD1;	//PixelShader 가 같은 Instance 의 Color 를 읽을 Index
};

//입력은 "Default" 입력 레이아웃과 같게 받아 둠 (안 쓰는 것도 선언)
VSOutput VS_Main(
                float4 pos : POSITION,
                float4 nrm : NORMAL,
                float4 col : COLOR0,
                float2 uv  : TEXCOORD0,
                float4 T   : TANGENT,
                uint InstanceID : SV_InstanceID
                )
{
    VSOutput o = (VSOutput) 0;
    MVPConstBuffer MVPCB = MVPCBBuffer[InstanceID];
    FXInstanceItem Inst = InstanceBuffer[InstanceID];
    float2 q = float2(uv.x - 0.5f, 0.5f - uv.y);           //판 모서리 : -0.5 ~ 0.5

    float3 C = mul(MVPCB.World, float4(0, 0, 0, 1)).xyz;        //판 가운데 (월드)
    float3 r = Inst.Axis.xyz;
    float3 s = cross(float3(0, 1, 0), r);                   //수면 위에서 r 에 직각

    float3 P = C + r * (q.x * Inst.Size.x) + s * (q.y * Inst.Size.y);
    o.pos = mul(MVPCB.Proj, mul(MVPCB.View, float4(P, 1)));

    o.uv = uv;
    o.InstanceID = InstanceID;
    return o;
}
