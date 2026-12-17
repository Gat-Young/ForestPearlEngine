#include "MVPData.hlsli"

struct Ribbon
{
	float3 StartLeft;
	float LeftDuration;
	float3 StartRight;
	float RightDuration;
	float3 LeftInitialVelocity;
	float3 RightInitialVelocity;
	float3 Gravity;
	float4 Color;
};
StructuredBuffer<Ribbon> RibbonData : register(t10);

struct Output
{
	float4 Position : SV_POSITION;
	float2 UV : TEXCOORD0;
	float4 Tint : COLOR0;
};

Output VS_Main(float4 Position : POSITION, float4 Normal : NORMAL, float4 Color : COLOR0,
	float2 UV : TEXCOORD0, float4 Tangent : TANGENT, uint ID : SV_InstanceID)
{
	MVPConstBuffer M = MeshMVPBuffer[ID];
	Ribbon R = RibbonData[ID];
	float TL = UV.y * R.LeftDuration;
	float TR = UV.y * R.RightDuration;
	float3 L = R.StartLeft + R.LeftInitialVelocity * TL + 0.5 * R.Gravity * TL * TL;
	float3 H = R.StartRight + R.RightInitialVelocity * TR + 0.5 * R.Gravity * TR * TR;
	float3 P = lerp(L, H, UV.x);
	Output O;
	O.Position = mul(M.mProj, mul(M.mView, float4(P, 1)));
	O.UV = UV;
	O.Tint = R.Color;
	return O;
}
