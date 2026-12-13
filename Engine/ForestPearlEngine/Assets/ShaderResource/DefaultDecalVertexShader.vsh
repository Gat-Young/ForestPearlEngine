//Decal 전용 VertexShader 소스
//공용 Cube의 Position Buffer만 사용함 (Cube의 Normal/UV/Tangent는 실제 Decal 투영/Lighting에 사용하지 않음)

//기존 Object 상수 버퍼 규약 그대로 사용 (DefaultVertexShader.vsh와 동일 레이아웃)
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

//////////////////////////////////////////////////////////////////////////////
//
//! Vertex Shader Main : 공용 Cube의 Position만 WVP로 변환해 화면에 투영
//  Pixel Shader가 실행될 화면 영역(공용 Cube의 실루엣)을 결정하는 용도일 뿐, 실제 표면 표현에는 쓰이지 않음
//
//////////////////////////////////////////////////////////////////////////////

float4 VS_Main(float4 Position : POSITION) : SV_POSITION
{
    return mul(mWVP, Position);
}
