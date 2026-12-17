#pragma once
#include "FPRenderingCommon.h"
#include <cstddef>
#include <memory>

////////////////////////////////////////////////
//
//	Engine 이 직접 정의하는 Mesh Material 데이터 (Shader Reflection 으로 분석하지 않음)
//
//	HLSL 의 PBRMaterialData.hlsli / PixelLightMaterialData.hlsli 의 구조체와 Byte Layout 이 같아야 한다.
//	Instance 하나의 데이터이며, Renderer 가 Batch 를 구성할 때 Instance 순서대로 모아 StructuredBuffer 로 올린다.
//
////////////////////////////////////////////////

//PBR Material : HLSL MATERIAL (PBRMaterialData.hlsli) / StructuredBuffer PBRMaterialBuffer (t121)
struct alignas(16) FPPBRMaterialData
{
	FPVector4 BaseColor;

	float Metallic = 0.0f;
	float Roughness = 0.0f;
	float AmbientOcclusion = 0.0f;
	float NormalStrength = 0.0f;

	FPVector3 Emissive;
	float EmissiveIntensity = 0.0f;

	float Specular = 0.0f;
	float Padding[3] = {};
};

//PixelLight Material : HLSL PIXEL_LIGHT_MATERIAL (PixelLightMaterialData.hlsli) / StructuredBuffer PixelLightMaterialBuffer (t119)
struct alignas(16) FPPixelLightMaterialData
{
	FPVector4 BaseColor;
	FPVector4 Diffuse;
	FPVector4 Ambient;
	FPVector4 Specular;
	FPVector4 Roughness;
	FPVector4 Emissive;
};

//C++ 과 HLSL 의 Memory Layout 이 같은지 컴파일 시점에 검증 (FPVector3 = 12 Byte, FPVector4 = 16 Byte 가정)
static_assert(sizeof(FPVector3) == 12 && sizeof(FPVector4) == 16, "FPVector3 / FPVector4 크기가 HLSL float3 / float4 와 달라 Material 구조체 Layout 을 보장할 수 없음");

static_assert(sizeof(FPPBRMaterialData) == 64, "FPPBRMaterialData 는 HLSL MATERIAL(PBR) 과 같은 64 Byte 여야 함");
static_assert(offsetof(FPPBRMaterialData, BaseColor) == 0, "PBR BaseColor Offset");
static_assert(offsetof(FPPBRMaterialData, Metallic) == 16, "PBR Metallic Offset");
static_assert(offsetof(FPPBRMaterialData, Roughness) == 20, "PBR Roughness Offset");
static_assert(offsetof(FPPBRMaterialData, AmbientOcclusion) == 24, "PBR AmbientOcclusion Offset");
static_assert(offsetof(FPPBRMaterialData, NormalStrength) == 28, "PBR NormalStrength Offset");
static_assert(offsetof(FPPBRMaterialData, Emissive) == 32, "PBR Emissive Offset");
static_assert(offsetof(FPPBRMaterialData, EmissiveIntensity) == 44, "PBR EmissiveIntensity Offset");
static_assert(offsetof(FPPBRMaterialData, Specular) == 48, "PBR Specular Offset");

static_assert(sizeof(FPPixelLightMaterialData) == 96, "FPPixelLightMaterialData 는 HLSL PIXEL_LIGHT_MATERIAL 과 같은 96 Byte 여야 함");
static_assert(offsetof(FPPixelLightMaterialData, Diffuse) == 16, "PixelLight Diffuse Offset");
static_assert(offsetof(FPPixelLightMaterialData, Emissive) == 80, "PixelLight Emissive Offset");

//Engine Material 종류
enum class FPEngineMaterialKind
{
	PBR,
	PixelLight
};

namespace FPEngineMaterial
{
	//Engine 이 정의한 StructuredBuffer 의 이름 (HLSL 변수 이름과 같아야 함)
	inline const char* MeshMVPBufferName = "MeshMVPBuffer";
	inline const char* ShadowWorldBufferName = "ShadowWorldBuffer";
	inline const char* DecalDataBufferName = "DecalDataBuffer";
	inline const char* PBRMaterialBufferName = "PBRMaterialBuffer";
	inline const char* PixelLightMaterialBufferName = "PixelLightMaterialBuffer";

	//기존 Material JSON / Game Code 가 쓰던 ConstantBuffer 이름. Engine Material 의 별칭으로 인식해 기존 SetParameter 호출을 그대로 받아 줌
	inline const char* LegacyMaterialBufferAlias = "MaterialConstBuffer";

	//Engine Material 의 Layout (Parameter 이름 / Offset / 크기). Shader Reflection 이 아니라 C++ 구조체에서 만든다
	const std::shared_ptr<const FPStructuredBufferLayout>& GetPBRMaterialLayout();
	const std::shared_ptr<const FPStructuredBufferLayout>& GetPixelLightMaterialLayout();

	//Reflection 으로 얻은 StructuredBuffer 가 Engine 이 정의한 것과 이름 · Slot · Stride 가 일치하는지
	bool IsEngineStructuredBuffer(const std::string& Name, unsigned int Slot, unsigned int Stride);
}
