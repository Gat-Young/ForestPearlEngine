//
// Shader Register Slot 공용 정의 (Register Slot 번호만 관리 : 구조체 · Buffer 선언 · 연산 함수는 넣지 않음)
//
// C++ 쪽 Engine/ForestPearlEngine/Renderers/FPShaderSlot.h 와 값이 반드시 같아야 함
// 같은 번호라도 VS / PS / GS 또는 서로 다른 RenderPass 에서는 독립적으로 쓰일 수 있음
//
// 예약 Slot
//   t119 ~ t121: 일반 Mesh GPU Instancing StructuredBuffer (엔진이 직접 관리 : Material Texture 로 쓰지 말 것)
//   t112 ~ t118: 사용자 정의 Instance StructuredBuffer 권장 영역 (강제는 아니며, 엔진 예약 Slot 과 같은 Stage 의 다른 Resource 와만 겹치지 않으면 됨)
//   t122 ~ t127: 엔진 공용 Resource (Planar Reflection / Shadow / IBL)
//

#ifndef FP_SHADER_SLOT_HLSLI
#define FP_SHADER_SLOT_HLSLI

// Engine ConstantBuffer (Frame · View · RenderPass 공용 데이터만 ConstantBuffer 를 사용)
#define CB_SKYLIGHT                 b1
#define CB_LIGHT                    b2
#define CB_OCEAN                    b4
#define CB_PLANAR_REFLECTION        b12
#define CB_CLIP_PLANE               b13
#define CB_CASCADE_SHADOW           b13
#define CB_SHADOW_CASCADE_GS        b0
#define CB_DECAL_VIEW               b11

// Mesh Instance StructuredBuffer
#define SB_PIXEL_LIGHT_MATERIAL     t119
#define SB_MESH_MVP                 t120
#define SB_PBR_MATERIAL             t121

// Decal Instance StructuredBuffer (Decal 전용 : Color · Opacity · Facing Fade)
#define SB_DECAL_DATA               t118

// Shadow Instance StructuredBuffer (Shadow Pass 에서는 t120 을 Instance 별 World Matrix 배열로 사용)
#define SB_SHADOW_WORLD             t120

// Engine Shader Resource
#define SRV_PLANAR_REFLECTION       t122
#define SRV_DECAL_SCENE_DEPTH       t122
#define SRV_CASCADE_SHADOW          t123
#define SRV_BRDF_LUT                t124
#define SRV_PREFILTERED_MAP         t125
#define SRV_IRRADIANCE_MAP          t126
#define SRV_ENVIRONMENT_MAP         t127

// Engine Sampler
#define SAMPLER_PLANAR_REFLECTION   s12
#define SAMPLER_SHADOW              s13
#define SAMPLER_BRDF_LUT            s14
#define SAMPLER_IBL                 s15

// 기존 Effect StructuredBuffer
#define SB_FX_MVP                   t0
#define SB_FX_INSTANCE              t10

#endif
