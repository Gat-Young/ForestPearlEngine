//
// FX 파티클 VertexShader : 빌보드 (Engine 공용, GPU Instancing)
//
//  Plane_StaticMesh의 정점 위치는 쓰지 않고 UV로 네 모서리를 만든다 → 메쉬 방향과 무관하게 동작
//  Instance 데이터는 서로 다른 StructuredBuffer 두 개에서 같은 SV_InstanceID로 짝을 맞춰 읽는다
//   - MVPCBBuffer(t0)  : Instance별 MVPConstBuffer(World/View/Proj, Position을 Location 삼아 계산됨)
//   - InstanceBuffer(t10) : Instance별 Axis/Size (FXInstanceItem, Material Parameter로 리플렉션하지 않음)
//  (공용 Object 상수버퍼(b0)는 쓰지 않음)
//
//  Axis.w = 0 : 보통 빌보드 (화면에 붙은 판. Size.xy = 가로·세로, Size.z = 화면 안 회전)
//  Axis.w = 1 : 늘인 빌보드 (판의 u축을 Axis.xyz에 고정, v축만 카메라 쪽으로 돌림. Size.x = 길이, Size.y = 폭)
//
// ★ 엔진 행렬은 C++ 행우선 그대로 올라옴 → HLSL에서는 mul(행렬, 벡터) 순서 (DefaultVertexShader와 같음)

//Instance별로 미리 계산해 둔 MVP 상수 버퍼 (RenderingData::MVPConstBuffer와 레이아웃 1:1 대응)
//Position을 Location 삼아 계산되었으며, View/Proj는 모든 Instance가 같은 값을 가짐
struct MVPConstBuffer
{
    matrix WorldMatrix;
    matrix InverseWorldMatrix;
    matrix TranseposeWorldMatrix;
    matrix InverseTranseposeWorldMatrix;

    matrix ViewMatrix;
    matrix InverseViewMatrix;
    matrix TranseposeViewMatrix;
    matrix InverseTranseposeViewMatrix;

    matrix ProjMatrix;
    matrix InverseProjMatrix;
    matrix TranseposeProjMatrix;
    matrix InverseTranseposeProjMatrix;

    matrix WVMatrix;
    matrix InverseWVMatrix;
    matrix TranseposeWVMatrix;
    matrix InverseTranseposeWVMatrix;

    matrix WVPMatrix;
    matrix InverseWVPMatrix;
    matrix TranseposeWVPMatrix;
    matrix InverseTranseposeWVPMatrix;
};

StructuredBuffer<MVPConstBuffer> MVPCBBuffer : register(t0);

//Instance 데이터 : Axis/Size (RenderingData::FXInstanceItem과 1:1 대응)
struct FXInstanceItem
{
    float4 Axis;		//xyz = 늘인 축 (월드, 정규화), w = 0 보통 빌보드 / 1 늘인 빌보드
    float4 Size;		//x = 가로(길이), y = 세로(폭), z = 화면 안 회전 (라디안), w = 미사용
    float4 Color;		//RGBA (PixelShader에서 사용)
};

StructuredBuffer<FXInstanceItem> InstanceBuffer : register(t10);

struct VSOutput
{
    float4 pos : SV_POSITION;
    float2 uv  : TEXCOORD0;
    nointerpolation uint InstanceID : TEXCOORD1;	//PixelShader에서 같은 Instance의 Color를 가져오기 위한 Index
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

    float3 Position = mul(MVPCB.WorldMatrix, float4(0, 0, 0, 1)).xyz;	//World의 이동값 = Position (Location으로 계산되었음)

    float2 q = float2(uv.x - 0.5f, 0.5f - uv.y);           //판 모서리 : -0.5 ~ 0.5

    if (Inst.Axis.w < 0.5f)
    {
        //보통 빌보드 : 뷰 공간에서 Instance 월드 위치 + 모서리 → 늘 카메라를 봄
        float s, c;
        sincos(Inst.Size.z, s, c);
        q *= Inst.Size.xy;
        q = float2(q.x * c - q.y * s, q.x * s + q.y * c);   //화면 안 회전 : 저마다 다르게 돌려 같은 그림 티 안 나게

        float4 Pv = mul(MVPCB.ViewMatrix, float4(Position, 1));
        Pv.xy += q;
        o.pos = mul(MVPCB.ProjMatrix, Pv);
    }
    else
    {
        //늘인 빌보드 : r = 축, s = normalize(r × 카메라쪽)
        float3 C   = Position;                                             //판 가운데 (월드, Instance 데이터)
        float3 Eye = mul(MVPCB.InverseViewMatrix, float4(0, 0, 0, 1)).xyz;	//뷰 역행렬의 원점 = 카메라 위치
        float3 r   = Inst.Axis.xyz;
        float3 s   = cross(r, normalize(Eye - C));
        float  len = length(s);
        s = (len > 0.001f) ? s / len : float3(0, 1, 0);             //카메라가 축 방향 그대로 봄 : 아무 쪽

        float3 P = C + r * (q.x * Inst.Size.x) + s * (q.y * Inst.Size.y);
        o.pos = mul(MVPCB.ProjMatrix, mul(MVPCB.ViewMatrix, float4(P, 1)));
    }

    o.uv = uv;
    o.InstanceID = InstanceID;
    return o;
}
