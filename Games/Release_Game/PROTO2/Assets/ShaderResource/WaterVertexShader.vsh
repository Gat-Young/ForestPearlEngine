//
// Water VertexShader
// Uses the same b0/b13 layout as DefaultPlanarReflectionVertexShader, and passes
// ReflectionClip using the ReflectionViewProj computed by FPPlanarReflectionComponent.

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

//Planar Reflection Clip Plane / ReflectionViewProj constant buffer (fixed slot b13)
cbuffer ClipPlanarReflectionConstantBuffer : register(b13)
{
    float4 GlobalClipPlane;
    uint ClipPlaneEnabled;
    float3 Padding;
    matrix ReflectionViewProj;
};

struct VSOutput
{
    float4 pos : SV_POSITION;
    float4 posv : TEXCOORD1;
    float2 uv : TEXCOORD0;
    float4 T : TEXCOORD2;
    float4 N : TEXCOORD3;
    float4 ReflectionClip : TEXCOORD4;
    float ClipDistance : SV_ClipDistance0;
};

VSOutput VS_Main(
                float4 pos : POSITION,
                float4 nrm : NORMAL,
                float4 col : COLOR0,
                float2 uv : TEXCOORD0,
                float4 T : TANGENT
                )
{
    VSOutput o = (VSOutput) 0;

    o.pos = mul(mWVP, pos);
    o.posv = mul(mWV, pos);
    o.uv = uv;

    //View 공간 Normal : PBR 라이팅 + Shadow의 Slope-Scaled Bias 계산용
    float4 N = float4(nrm.xyz, 0.0f);
    N = mul(mInverseTranseposeWV, N);
    o.N = float4(normalize(N.xyz), 0.0f);

    //PBR 범프 노멀용 Tangent (View 공간, w = 손 방향)
    float TangentSign = T.w;

    //음수 행렬식에 따른 방향 반전 보정 (Mirror 대응) : VS에서만 보정하고 PS(BumpMapping.hlsli)에서는 하지 않는다
    if (determinant((float3x3) mWV) < 0.0f)
    {
        TangentSign = -TangentSign;
    }
    o.T = float4(normalize(mul(mWV, float4(T.xyz, 0.0f)).xyz), TangentSign);

    float4 WorldPos = mul(mWorld, pos);

    //Default: no clipping
    o.ClipDistance = 1.0f;
    if (ClipPlaneEnabled != 0)
    {
        o.ClipDistance = dot(WorldPos, GlobalClipPlane);
    }

    //Clip-space position for sampling the reflection RenderTarget, using the
    //reflection camera's View*Projection (left un-divided; the divide happens
    //per-pixel in the pixel shader to avoid stretching).
    o.ReflectionClip = mul(ReflectionViewProj, WorldPos);

    return o;
}
