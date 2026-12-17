#ifndef BUMP_MAPPING_HLSLI
#define BUMP_MAPPING_HLSLI

//투입되는 Normal과 Tangent는 View 공간으로 옮길 것 Out Normal은 View 공간 Normal로 나옴
//미사용 초기값 CalculateBumpNormal( float4(0.5f, 0.5f, 1.0f, 1.0f), T, N, mWV, Surface.Normal);

void CalculateBumpNormal(float4 texNorm, float4 T, float3 N, matrix mWV, float NormalStrength, out float3 Normal)
{
    //노말 변환
    float3 NormalVS = normalize(N);

    //탄젠트 기저, 정규 직교화
    float3 Tangent = normalize(T.xyz - (dot(NormalVS, T.xyz) * NormalVS));
    //음수 행렬식(Mirror)에 따른 방향 반전 보정은 Vertex Shader에서 T.w에 이미 반영되어 있으므로 여기서는 하지 않는다
    float H = T.w < 0.0f ? -1.0f : 1.0f;
    
    float3 BiTangent = H * cross(NormalVS, Tangent);
    
    float3x3 TBN = {
                        Tangent.x, BiTangent.x, NormalVS.x,
                        Tangent.y, BiTangent.y, NormalVS.y,
                        Tangent.z, BiTangent.z, NormalVS.z
                     };
    
    
    float3 NormalTS = normalize((texNorm * 2 - 1).xyz);
    NormalTS.xy *= NormalStrength;  // BumpScale과 곱해지는 순간 (x, y, 1)
    NormalTS = normalize(NormalTS);
    
    NormalVS = normalize(mul(TBN, NormalTS));
    
    Normal = NormalVS;
}
#endif