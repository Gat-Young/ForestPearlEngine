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

cbuffer ObejctConstBuffer : register(b0)
{
    matrix mWorld;
    matrix mInverseWorld;
    matrix mTranseposeWorld;
    matrix mInverseTranseposeWorld;

    matrix mView;
    matrix mInverseView;
    matrix mTranseposeView;
    matrix mInverseTranseposeView;

    matrix mProj;
    matrix mInverseProj;
    matrix mTranseposeProj;
    matrix mInverseTranseposeProj;

    matrix mWV;
    matrix mInverseWV;
    matrix mTranseposeWV;
    matrix mInverseTranseposeWV;

    matrix mWVP;
    matrix mInverseWVP;
    matrix mTranseposeWVP;
    matrix mInverseTranseposeWVP;
};

//머티리얼 JSON의 "FXVertexCB"와 이름이 같아야 엔진이 관리함 (EffectRenderPass 가 이 이름으로 Axis · Size 를 넣음)
cbuffer FXVertexCB : register(b3)
{
    float4 Axis;    //xyz = 판 u 축 (월드, 수평, 정규화), w = 안 씀
    float4 Size;    //x = u 축 길이, y = v 축 길이, zw = 안 씀
};

struct VSOutput
{
    float4 pos : SV_POSITION;
    float2 uv  : TEXCOORD0;
};

//입력은 "Default" 입력 레이아웃과 같게 받아 둠 (안 쓰는 것도 선언)
VSOutput VS_Main(
                float4 pos : POSITION,
                float4 nrm : NORMAL,
                float4 col : COLOR0,
                float2 uv  : TEXCOORD0,
                float4 T   : TANGENT
                )
{
    VSOutput o = (VSOutput) 0;
    float2 q = float2(uv.x - 0.5f, 0.5f - uv.y);           //판 모서리 : -0.5 ~ 0.5

    float3 C = mul(mWorld, float4(0, 0, 0, 1)).xyz;        //판 가운데 (월드)
    float3 r = Axis.xyz;
    float3 s = cross(float3(0, 1, 0), r);                   //수면 위에서 r 에 직각

    float3 P = C + r * (q.x * Size.x) + s * (q.y * Size.y);
    o.pos = mul(mProj, mul(mView, float4(P, 1)));

    o.uv = uv;
    return o;
}
