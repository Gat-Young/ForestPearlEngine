//
// 기본 VertexShader 소스

// Vertex Light 운용 Shader
// b2 : Light,  b3 : Material
//#include "VertexLight.hlsli"

//상수 버퍼
//MVP 공용 정의 : StructuredBuffer(t120) 에서 읽음 (GetMVP)
#include "MVPData.hlsli"

//Planar Reflection Clip Plane 상수 버퍼 (고정 슬롯 b13)
cbuffer ClipPlanarReflectionConstantBuffer : register(b13)
{
    float4 GlobalClipPlane;
    uint ClipPlaneEnabled;
    float3 Padding;
};

//VS 출력 구조체
struct VSOutput
{
    float4 pos  : SV_POSITION;
    float4 col  : COLOR0;
    float4 posv : TEXCOORD1;
    float2 uv   : TEXCOORD0;
    float4 T    : TEXCOORD2;
    float4 N    : TEXCOORD3;
    float ClipDistance : SV_ClipDistance0;

    //GPU Instancing : PS 가 같은 Instance 의 MVP / Material 을 참조하도록 전달 (보간하지 않음)
    nointerpolation uint InstanceID : TEXCOORD7;
};

////////////////////////////////////////////////////////////////////////////// 
//
//! Vertex Shader Main : 정점 셰이더 메인 함수.
//
////////////////////////////////////////////////////////////////////////////// 

VSOutput VS_Main(
                float4 pos : POSITION,       //[입력] 정점좌표. Vertex Position(Model Space, 3D) 
                float4 nrm : NORMAL,         //[입력] 노멀 normal
                float4 col : COLOR0,         //[입력] 정점색
                float2 uv : TEXCOORD0,       //[입력] UV
                float4 T : TANGENT,          //[입력] 탄젠트 노멀 Tangent Normal
                uint InstanceID : SV_InstanceID  //[입력] GPU Instancing Instance 번호 (일반 Draw 는 항상 0)
                )
{
    //일반 Draw 는 기존 ConstantBuffer, Instancing Draw 는 InstanceID 번째 MVP
    MVPConstBuffer MVP = MeshMVPBuffer[InstanceID];

    float4 VSpos = pos;
    float4 VScol = col;
    float4 VSposv = mul(MVP.mWV, pos);
    float2 VSuv = uv;
    float4 VST = T;
    float4 VSN = nrm;

    //변환
    VSpos = mul(MVP.mWVP, pos);
    
       
    //float4 LitColor = CalculateLight(posv, nrm, MVP.mWV, MVP.mView, MVP.mInverseTranseposeWV);
    
    
    //View Space로 변환
    
    float4 N = float4(nrm.xyz, 0.0f);
    N = mul(MVP.mInverseTranseposeWV, N);
    VSN = float4(normalize(N.xyz), 0.0f);
    
    float TangentSign = T.w;
    float4 TangentVector = float4(T.xyz, 0.0f);
    float3 Tangent = mul(MVP.mWV, TangentVector);
    Tangent = normalize(Tangent);
    
    //Gram - Schmudt 직교화
    Tangent = Tangent - VSN.xyz * dot(VSN.xyz, Tangent);
    Tangent = normalize(Tangent);
    
    float TagentSign = T.w;
    
    //음수 행렬식에 따른 방향 반전 보전 (Mirror 대응)
    if(determinant((float3x3)MVP.mWV) < 0.0f)
    {
        TangentSign = -TangentSign;
    }
    VST = float4(Tangent, TangentSign);
    
    //입력된 정보 그대로 출력..
    VSOutput o = (VSOutput) 0;
    o.pos = VSpos;

    o.col = VScol;

    o.posv = VSposv;

    o.uv = VSuv;

    o.T = VST;

    o.N = VSN;

    o.InstanceID = InstanceID;

    //기본값: 클리핑하지 않음
    o.ClipDistance = 1.0f;

    //Clip Plane이 활성화된 경우
    if (ClipPlaneEnabled != 0)
    {
        float4 WorldPos = mul(MVP.mWorld, pos);
        o.ClipDistance = dot(WorldPos, GlobalClipPlane);
    }

    return o;
}
