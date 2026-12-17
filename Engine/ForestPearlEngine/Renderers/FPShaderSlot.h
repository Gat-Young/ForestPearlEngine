#pragma once

//Shader Register Slot 공용 정의 (Renderer 가 Engine 전용 Resource 를 바인딩할 때 쓰는 Slot)
//Assets/ShaderResource/ShaderSlot.hlsli 와 값이 반드시 같아야 함 (HLSL 과 C++ 의 Slot 불일치는 컴파일 오류 없이 잘못된 Resource 를 읽게 됨)
//사용자 정의 Instance StructuredBuffer 는 t112 ~ t118 을 권장 (강제는 아니며 엔진 예약 Slot 과 같은 Stage 의 다른 Resource 와만 겹치지 않으면 됨)
//같은 번호라도 VS / PS / GS 또는 서로 다른 RenderPass 에서는 독립적으로 쓰일 수 있음
namespace FPShaderSlot
{
	//ConstantBuffer (b#)
	constexpr unsigned int CB_SkyLight = 1;
	constexpr unsigned int CB_Light = 2;
	constexpr unsigned int CB_Ocean = 4;
	constexpr unsigned int CB_PlanarReflection = 12;	//PS
	constexpr unsigned int CB_ClipPlane = 13;			//VS
	constexpr unsigned int CB_CascadeShadow = 13;		//PS
	constexpr unsigned int CB_ShadowCascadeGS = 0;		//GS
	constexpr unsigned int CB_DecalView = 11;			//PS : Decal Pass 공용 Viewport

	//기존 Effect StructuredBuffer
	constexpr unsigned int SB_FXMVP = 0;
	constexpr unsigned int SB_FXInstance = 10;

	//Mesh GPU Instancing StructuredBuffer (엔진 예약 : Material Texture 로 쓰지 말 것)
	constexpr unsigned int SB_DecalData = 118;			//PS : Decal 전용 Instance Property (FPDecalInstanceData)
	constexpr unsigned int SB_PixelLightMaterial = 119;	//PS
	constexpr unsigned int SB_MeshMVP = 120;			//VS · PS
	constexpr unsigned int SB_ShadowWorld = 120;		//Shadow VS : Instance 별 World Matrix 배열 (Mesh Pass 의 MeshMVPBuffer 와 같은 Slot, 다른 Buffer)
	constexpr unsigned int SB_PBRMaterial = 121;		//PS

	//Engine Shader Resource (t#)
	constexpr unsigned int SRV_PlanarReflection = 122;
	constexpr unsigned int SRV_DecalSceneDepth = 122;
	constexpr unsigned int SRV_CascadeShadow = 123;
	constexpr unsigned int SRV_BRDFLUT = 124;
	constexpr unsigned int SRV_PrefilteredMap = 125;
	constexpr unsigned int SRV_IrradianceMap = 126;
	constexpr unsigned int SRV_EnvironmentMap = 127;

	//Engine Sampler (s#)
	constexpr unsigned int SAMPLER_PlanarReflection = 12;
	constexpr unsigned int SAMPLER_Shadow = 13;
	constexpr unsigned int SAMPLER_BRDFLUT = 14;
	constexpr unsigned int SAMPLER_IBL = 15;
}
