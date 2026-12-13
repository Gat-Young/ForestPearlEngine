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
    //View Space로 먼저 변환 (mWV = World * View)
    float4 ViewPos = mul(mWV, Position);

    //카메라가 Decal Box에 가까워지거나 내부로 들어가면 공용 Cube의 일부 정점이 Near Plane 뒤로 넘어가
    //Clipping되어 Decal이 부분적으로 또는 전체가 사라져 보일 수 있다. View Space Z(LH 기준, +Z가 카메라 전방
    //거리)를 작은 양수로 고정해 Near Plane 뒤로 넘어가지 않게 한다 (X/Y는 그대로 둬서 실루엣 방향은 유지).
    //실제 Decal이 보이는 범위는 Pixel Shader가 World Position을 복원해 clip()으로 판정하므로, 여기서
    //정점 위치를 살짝 밀어도 화면에 보이는 결과(투영 결과)는 달라지지 않고 Clipping만 방지된다.
    ViewPos.z = max(ViewPos.z, 0.01f);

    return mul(mProj, ViewPos);
}
