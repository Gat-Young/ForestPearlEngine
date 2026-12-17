//
// MVP (World / View / Projection 과 파생 행렬) 공용 정의
//   Mesh 는 항상 GPU Instancing 으로 그려지며 MVP 는 MeshMVPBuffer(t120) 의 InstanceID 번째 원소 (Object ConstantBuffer 는 없음)
//   VS : uint InstanceID : SV_InstanceID  /  PS : nointerpolation uint InstanceID : TEXCOORD7 (VS 가 전달)
// C++ RenderingData::MVPConstBuffer 와 데이터 순서 · 크기(1280 Byte) 가 같음. Matrix 의 CPU 저장 방식과 mul() 순서도 기존과 동일
//

#ifndef FP_MVP_DATA_HLSLI
#define FP_MVP_DATA_HLSLI

#include "ShaderSlot.hlsli"

struct MVPConstBuffer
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

StructuredBuffer<MVPConstBuffer> MeshMVPBuffer : register(SB_MESH_MVP);

// 기존 Shader 코드(mWorld, mView, mWVP ... 를 전역 변수처럼 쓰던 코드)를 그대로 쓰기 위한 호환 전역 변수
// 사용하는 Shader 가 #include "MVPData.hlsli" 앞에 #define FP_MVP_GLOBALS 를 쓰면 선언되며, 진입 함수 맨 앞에서 LoadMVPGlobals(InstanceID) 를 호출한다
// (ConstantBuffer 가 아니라 이 Instance 의 MVP 를 복사해 둔 Shader 내부 전역 변수이며 사용하지 않는 행렬의 복사는 컴파일러가 제거함)
#ifdef FP_MVP_GLOBALS
static matrix mWorld;
static matrix mInverseWorld;
static matrix mTranseposeWorld;
static matrix mInverseTranseposeWorld;
static matrix mView;
static matrix mInverseView;
static matrix mTranseposeView;
static matrix mInverseTranseposeView;
static matrix mProj;
static matrix mInverseProj;
static matrix mTranseposeProj;
static matrix mInverseTranseposeProj;
static matrix mWV;
static matrix mInverseWV;
static matrix mTranseposeWV;
static matrix mInverseTranseposeWV;
static matrix mWVP;
static matrix mInverseWVP;
static matrix mTranseposeWVP;
static matrix mInverseTranseposeWVP;

void LoadMVPGlobals(uint InstanceID)
{
    MVPConstBuffer FP_MVP = MeshMVPBuffer[InstanceID];
    mWorld = FP_MVP.mWorld;
    mInverseWorld = FP_MVP.mInverseWorld;
    mTranseposeWorld = FP_MVP.mTranseposeWorld;
    mInverseTranseposeWorld = FP_MVP.mInverseTranseposeWorld;
    mView = FP_MVP.mView;
    mInverseView = FP_MVP.mInverseView;
    mTranseposeView = FP_MVP.mTranseposeView;
    mInverseTranseposeView = FP_MVP.mInverseTranseposeView;
    mProj = FP_MVP.mProj;
    mInverseProj = FP_MVP.mInverseProj;
    mTranseposeProj = FP_MVP.mTranseposeProj;
    mInverseTranseposeProj = FP_MVP.mInverseTranseposeProj;
    mWV = FP_MVP.mWV;
    mInverseWV = FP_MVP.mInverseWV;
    mTranseposeWV = FP_MVP.mTranseposeWV;
    mInverseTranseposeWV = FP_MVP.mInverseTranseposeWV;
    mWVP = FP_MVP.mWVP;
    mInverseWVP = FP_MVP.mInverseWVP;
    mTranseposeWVP = FP_MVP.mTranseposeWVP;
    mInverseTranseposeWVP = FP_MVP.mInverseTranseposeWVP;
}
#endif

#endif
