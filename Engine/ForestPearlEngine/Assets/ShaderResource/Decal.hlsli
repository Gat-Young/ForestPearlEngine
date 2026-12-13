//Decal 공용 Shader 함수 (Screen Space Decal Projection)
//Scene Depth로부터 복원한 World Position을 Decal의 Local Space로 변환하는 과정에서 공통으로 쓰이는 함수들을 모아둠

//Screen Position(SV_POSITION, Render Target 기준 Pixel 좌표)과 Scene Depth, 현재 Viewport를 이용해 View Position을 복원
//Viewport : x = TopLeftX, y = TopLeftY, z = Width, w = Height
float4 ReconstructViewPosition(float2 ScreenPosition, float Depth, float4 Viewport, matrix mInverseProj)
{
    float2 ScreenUV = (ScreenPosition.xy - Viewport.xy) / Viewport.zw;

    float4 NDC = float4(
        ScreenUV.x * 2.0f - 1.0f,
        1.0f - ScreenUV.y * 2.0f,
        Depth,
        1.0f
    );

    float4 ViewPosition = mul(mInverseProj, NDC);
    ViewPosition /= ViewPosition.w;

    return ViewPosition;
}

//View Position을 World Position으로 복원
float4 ReconstructWorldPosition(float4 ViewPosition, matrix mInverseView)
{
    return mul(mInverseView, ViewPosition);
}

//World Position을 Decal의 Local Position(공용 Cube 기준, Local Position 범위 -0.5 ~ 0.5)으로 변환
//mInverseWorld에는 DecalSize 및 Component Scale이 모두 반영되어 있어야 함
float3 CalculateDecalLocalPosition(float4 WorldPosition, matrix mInverseWorld)
{
    return mul(mInverseWorld, WorldPosition).xyz;
}

//Decal Local Position을 Decal UV로 변환 (Local Z축을 투영 진행 방향으로 사용)
float2 CalculateDecalUV(float3 DecalLocalPosition)
{
    float2 DecalUV = DecalLocalPosition.xy + 0.5f;
    DecalUV.y = 1.0f - DecalUV.y;

    return DecalUV;
}

//Scene Depth에서 복원한 View Position의 Screen Space Derivative(ddx/ddy)로 실제 Geometry의 View Space Normal을 복원
//ddx/ddy를 사용하므로 clip/discard 등 비균일 분기보다 먼저 호출해야 함
float3 ReconstructGeometryNormal(float3 ViewPosition)
{
    float3 PositionDX = ddx(ViewPosition);
    float3 PositionDY = ddy(ViewPosition);

    float3 GeometryNormalVS = normalize(cross(PositionDX, PositionDY));

    //ddx/ddy의 부호 규약에 의존하지 않도록, Normal이 항상 Camera(원점)를 향하게 보정
    if (dot(GeometryNormalVS, ViewPosition) > 0.0f)
    {
        GeometryNormalVS = -GeometryNormalVS;
    }

    return GeometryNormalVS;
}

//GeometryNormalVS와 Decal의 Local X/Y축을 이용해 Decal Tangent Basis(Tangent.xyz + Handedness.w)를 계산
//Decal UV는 Local +X -> U 증가, Local -Y -> V 증가 방향이므로 그 규약에 맞춰 Handedness를 결정함
//CalculateBumpNormal/CalculatePBR이 기대하는 T(View Space Tangent + Handedness) 형식으로 반환
float4 CalculateDecalTangentBasis(float3 GeometryNormalVS, matrix mWV)
{
    float3 N = normalize(GeometryNormalVS);

    //Decal Local X축(U 증가 방향)을 View Space로 변환
    float3 RawTangent = mul((float3x3) mWV, float3(1.0f, 0.0f, 0.0f));

    //Normal에 직교하도록 Gram-Schmidt 보정
    float3 Tangent = RawTangent - dot(N, RawTangent) * N;

    //Tangent Basis가 퇴화하는 경우(Normal과 Local X축이 거의 평행한 경우) Local Y축을 보조 축으로 사용
    if (dot(Tangent, Tangent) < 1e-6f)
    {
        float3 FallbackAxis = mul((float3x3) mWV, float3(0.0f, 1.0f, 0.0f));
        Tangent = FallbackAxis - dot(N, FallbackAxis) * N;
    }

    Tangent = normalize(Tangent);

    //Decal Local -Y축(V 증가 방향) 기준으로 Bitangent의 Handedness 결정
    float3 VDirectionVS = normalize(mul((float3x3) mWV, float3(0.0f, -1.0f, 0.0f)));
    float3 RawBitangent = cross(N, Tangent);

    float Handedness = (dot(RawBitangent, VDirectionVS) < 0.0f) ? -1.0f : 1.0f;

    return float4(Tangent, Handedness);
}

//Decal Local +Z축(투영 진행 방향)과 Geometry Normal 사이의 각도를 기준으로 Opacity Fade 비율을 계산
//Facing = 1 : 투영 방향과 표면이 정면으로 마주함 (Stretching 없음), Facing = 0 : 투영 방향과 표면이 거의 평행(Grazing)
//MinFacing >= MaxFacing이면 기능이 비활성화된 것으로 보고 항상 1(Fade 없음)을 반환
float CalculateProjectionAngleFade(float3 GeometryNormalVS, matrix mWV, float MinFacing, float MaxFacing)
{
    if (MinFacing >= MaxFacing)
    {
        return 1.0f;
    }

    float3 ProjectionDirectionVS = normalize(mul((float3x3) mWV, float3(0.0f, 0.0f, 1.0f)));

    float Facing = saturate(dot(normalize(GeometryNormalVS), -ProjectionDirectionVS));

    return smoothstep(MinFacing, MaxFacing, Facing);
}
