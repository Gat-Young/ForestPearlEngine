//Ocean 전용 VertexShader 소스
// Animated noise heights and analytical surface slopes.
//FPOceanComponent가 MakeOceanGrid로 만든 격자 Mesh(Position만 사용)에 대응

// Animated noise heights and analytical surface slopes.
#include "OceanWave.hlsli"

//상수 버퍼 (DefaultVertexShader.vsh와 동일한 구성, Engine Shader 정책을 그대로 따름)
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

//Planar Reflection Clip Plane / ReflectionViewProj 상수 버퍼 (고정 슬롯 b13, Ocean 자신의 반사 소비용)
cbuffer ClipPlanarReflectionConstantBuffer : register(b13)
{
    float4 GlobalClipPlane;
    uint ClipPlaneEnabled;
    float3 Padding;
    matrix ReflectionViewProj;
};

//VS 출력 구조체 (DefaultOceanPixelShader.psh의 PS_Main 입력과 1:1 대응)
struct VSOutput
{
    float4 pos  : SV_POSITION;
    float4 col  : COLOR0;
    float4 posv : TEXCOORD1;
    float2 uv   : TEXCOORD0;
    float4 T    : TEXCOORD2;
    float4 N    : TEXCOORD3;
    float4 ReflectionClip : TEXCOORD4;
    float2 Distortion : TEXCOORD5;
};

//////////////////////////////////////////////////////////////////////////////
//
//! Vertex Shader Main : Ocean 정점 셰이더 메인 함수.
//  로컬 공간 격자 정점(pos.xz)을 baseXZ로 사용해 OceanConstructBuffer에 등록된 Wave들을 누적 변위시킨 뒤,
//  변위된 표면의 접선(TangentU/TangentZ)으로부터 Normal/Tangent를 분석적으로 계산한다.
// Animated noise heights and analytical surface slopes.
//
//////////////////////////////////////////////////////////////////////////////

VSOutput VS_Main(float4 pos : POSITION)    //[입력] 정점좌표. Vertex Position(Model Space, 3D)
{
    float2 BaseXZ = pos.xz;

    //float3 TotalDisplacement = float3(0.0f, 0.0f, 0.0f);

    //변위되지 않은 평면의 접선(+X, +Z)에서 시작해서, 각 Wave의 편미분을 더해 실제 표면의 접선을 구한다
    float3 TangentU = float3(1.0f, 0.0f, 0.0f);
    float3 TangentZ = float3(0.0f, 0.0f, 1.0f);

    float2 NoiseSum = float2(0.0f, 0.0f);
    uint WaveLoopCount = min(WaveCount, (uint) OCEAN_MAX_WAVES);

    float TotalHeight = 0.0f;
    
    for (uint i = 0; i < WaveLoopCount; ++i)
    {
        WaveParameter Wave = Waves[i];

        OceanNoiseSample sampleValue = SampleOceanNoise(BaseXZ.x, BaseXZ.y, ElapsedTime,
            Wave.dx, Wave.dz, Wave.Amplitude, Wave.Wavelength, Wave.Steepness, Wave.Phase);
        //TotalDisplacement.y += sampleValue.Height;
        TangentU.y += sampleValue.SlopeX;
        TangentZ.y += sampleValue.SlopeZ;
        TotalHeight += sampleValue.Height;
        
        if ((i & 1u) == 0u)
            NoiseSum.x += sampleValue.Noise;
        else
            NoiseSum.y += sampleValue.Noise;
    }

    //변위된 로컬 공간 위치
    //float4 DisplacedPos = float4(pos.xyz + TotalDisplacement, 1.0f);
    float4 DisplacedPos = float4(pos.xyz, 1.0f);
    DisplacedPos.y += TotalHeight;
    
    //평면이 변위되지 않았을 때 위(+Y)를 향하도록 Cross 순서를 맞춘 분석적 Normal (로컬 공간)
    float3 LocalNormal = normalize(cross(TangentZ, TangentU));

    float4 VSpos = mul(mWVP, DisplacedPos);
    float4 VSposv = mul(mWV, DisplacedPos);

    //View 공간으로 변환 (DefaultVertexShader.vsh와 동일한 변환 방식)
    float4 N = float4(LocalNormal, 0.0f);
    N = mul(mInverseTranseposeWV, N);
    
    float4 VSN = float4(normalize(N.xyz), 0.0f);

    
    float4 TangentVector = float4(TangentU, 0.0f);
    float3 Tangent = mul(mWV, TangentVector).xyz;
    Tangent = normalize(Tangent);

    //Gram-Schmidt 직교화
    Tangent = Tangent - VSN.xyz * dot(VSN.xyz, Tangent);
    Tangent = normalize(Tangent);
    
    //Tangent 부호(Handedness) : Ocean UV는 +Z 방향으로 V가 증가하므로 기본 부호는 -1
    float TangentSign = -1.0f;

    //음수 행렬식에 따른 방향 반전 보정 (Mirror 대응) : VS에서만 보정하고 PS(BumpMapping.hlsli)에서는 하지 않는다
    if (determinant((float3x3) mWV) < 0.0f)
    {
        TangentSign = -TangentSign;
    }

    float4 VST = float4(Tangent, TangentSign);
    
    //Vertex Color가 없으므로 흰색을 그대로 둬서 Material.BaseColor가 색을 전부 결정하게 한다
    float4 VScol = float4(1.0f, 1.0f, 1.0f, 1.0f);

    //변형 전 좌표로 UV 생성 (지금은 BumpTexture를 쓰지 않아 미사용, 추후 확장을 위해 남겨둔다)
    float2 VSuv = BaseXZ / max(OceanPlaneSize, 0.001f) + 0.5f;

    VSOutput o = (VSOutput) 0;
    o.pos = VSpos;
    o.col = VScol;
    o.posv = VSposv;
    o.uv = VSuv;
    // Average even and odd slots separately, including flat and single-wave modes.
    float2 GroupSize = float2((WaveLoopCount + 1u) / 2u, WaveLoopCount / 2u);
    o.Distortion = NoiseSum / max(GroupSize, 1.0f);
    o.T = VST;
    o.N = VSN;

    //반사 카메라의 View*Projection으로 반사 RenderTarget 샘플링용 클립좌표 계산 (w로 나누지 않고 PS에서 나눔)
    float4 WorldPos = mul(mWorld, DisplacedPos);
    o.ReflectionClip = mul(ReflectionViewProj, WorldPos);

    return o;
}
