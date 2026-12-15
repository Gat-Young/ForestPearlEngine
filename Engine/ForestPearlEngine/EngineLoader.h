#pragma once
#include "FPGameInstance.h"
#include "FPAssetLoader.h"

void LoadEngineAssets()
{
	FPAssetLoader* AssetLoader = static_cast<FPAssetLoader*>(FPGameInstance::Get().GetAssetLoader());

	//BuiltIn Mesh Load
	AssetLoader->LoadBuiltInStaticMesh("Quad2D_Mesh.json");

	//Decal 전용 공용 Cube Mesh Load (Local Position 범위 -0.5 ~ 0.5, CCW-From-Outside Winding)
	AssetLoader->LoadBuiltInStaticMesh("DecalCube_Mesh.json");

	//BuiltIn Vertex/Pixel Shader Load
	AssetLoader->LoadBuiltInVertexShader("DefaultQuad2DVertexShader.json");
	AssetLoader->LoadBuiltInPixelShader("DefaultQuad2DPixelShader.json");
	AssetLoader->LoadBuiltInPixelShader("BloomExtractPixelShader.json");
	AssetLoader->LoadBuiltInPixelShader("GaussianBlurPixelShader.json");
	AssetLoader->LoadBuiltInPixelShader("BloomCompositePixelShader.json");

	//BackBuffer DepthStencil BuiltIn Load
	AssetLoader->LoadBuiltInDepthStencil("BackBufferDepthStencil.json");

	//Custom DepthStencil BuiltIn Load
	AssetLoader->LoadBuiltInDepthStencil("CustomDepthStencil.json");

	//PlanarReflection DepthStencil BuiltIn Load
	AssetLoader->LoadBuiltInDepthStencil("DefaultPlanarReflectionDepthStencil.json");

	//Default Shadow Map (Engine 리소스, JSON Load) : ShadowMap이 없거나 Shadow를 그리는 오브젝트가 없어 ShadowMap이 생성되지 않은 경우를 위한 대체 리소스
	AssetLoader->LoadDepthStencilArray("DefaultShadowMap.json", AssetOwner::Engine);

	//BuiltIn RenderTarget Load
	AssetLoader->LoadBuiltInRenderTargetTexture2D("MeshRenderPass_RenderTargetTexture2D-BuiltIn.json");
	AssetLoader->LoadBuiltInRenderTargetTexture2D("BloomRenderPass_RenderTargetTexture2D-BuiltIn.json");
	AssetLoader->LoadBuiltInRenderTargetTexture2D("GizmoRenderPass_RenderTargetTexture2D-BuiltIn.json");
	AssetLoader->LoadBuiltInRenderTargetTexture2D("PostProcessRenderPass_RenderTargetTexture2D-BuiltIn.json");
	AssetLoader->LoadBuiltInRenderTargetTexture2D("DefaultPlanarReflectionRenderTarget.json");

	//Default Vertex/Pixel Shader
	AssetLoader->LoadVertexShader("DefaultVertexShader.json", AssetOwner::Engine);
	AssetLoader->LoadPixelShader("DefaultPixelShader.json", AssetOwner::Engine);
	AssetLoader->LoadVertexShader("DefaultGizmoVertexShader.json", AssetOwner::Engine);
	AssetLoader->LoadPixelShader("DefaultGizmoPixelShader.json", AssetOwner::Engine);
	AssetLoader->LoadVertexShader("NormalDebugVertexShader.json", AssetOwner::Engine);
	AssetLoader->LoadPixelShader("NormalDebugPixelShader.json", AssetOwner::Engine);
	AssetLoader->LoadVertexShader("DefaultSkyBoxQuadVertexShader.json", AssetOwner::Engine);
	AssetLoader->LoadPixelShader("DefaultSkyBoxQuadPixelShader.json", AssetOwner::Engine);
	AssetLoader->LoadVertexShader("DefaultPlanarReflectionVertexShader.json", AssetOwner::Engine);
	AssetLoader->LoadPixelShader("DefaultPlanarReflectionPixelShader.json", AssetOwner::Engine);

	//Cascade Shadow Map Layered Rendering 전용 Vertex/Geometry Shader
	//Geometry Shader는 CascadeCount(1~8)별로 미리 컴파일된 Variant가 각각 존재하며, RenderPass에서 실제 CascadeCount에 맞는 Asset Name을 선택해 사용
	AssetLoader->LoadVertexShader("DefaultShadowVertexShader.json", AssetOwner::Engine);
	AssetLoader->LoadGeometryShader("DefaultShadowCascadeGS1.json", AssetOwner::Engine);
	AssetLoader->LoadGeometryShader("DefaultShadowCascadeGS2.json", AssetOwner::Engine);
	AssetLoader->LoadGeometryShader("DefaultShadowCascadeGS3.json", AssetOwner::Engine);
	AssetLoader->LoadGeometryShader("DefaultShadowCascadeGS4.json", AssetOwner::Engine);
	AssetLoader->LoadGeometryShader("DefaultShadowCascadeGS5.json", AssetOwner::Engine);
	AssetLoader->LoadGeometryShader("DefaultShadowCascadeGS6.json", AssetOwner::Engine);
	AssetLoader->LoadGeometryShader("DefaultShadowCascadeGS7.json", AssetOwner::Engine);
	AssetLoader->LoadGeometryShader("DefaultShadowCascadeGS8.json", AssetOwner::Engine);

	//Effect(빌보드) 파티클 전용 Vertex/Pixel Shader : FPEffectSystem/FPEffectRenderList와 짝을 이루는 Engine 공용 셰이더
	AssetLoader->LoadVertexShader("FXParticleVertexShader.json", AssetOwner::Engine);
	AssetLoader->LoadPixelShader("FXParticlePixelShader.json", AssetOwner::Engine);

	//PBR 머티리얼용 Pixel Shader (Vertex Shader는 DefaultVertexShader 재사용)
	AssetLoader->LoadPixelShader("DefaultPBRPixelShader.json", AssetOwner::Engine);

	//Ocean 전용 Vertex/Pixel Shader
	AssetLoader->LoadVertexShader("DefaultOceanVertexShader.json", AssetOwner::Engine);
	AssetLoader->LoadPixelShader("DefaultOceanPixelShader.json", AssetOwner::Engine);

	//Decal 전용 Vertex/Pixel Shader
	AssetLoader->LoadVertexShader("DefaultDecalVertexShader.json", AssetOwner::Engine);
	AssetLoader->LoadPixelShader("DefaultDecalPixelShader.json", AssetOwner::Engine);

	//Decal Scene Depth Resolve 전용 Pixel Shader (Vertex Shader는 DefaultQuad2DVertexShader 재사용)
	//MSAA가 켜진 프로젝트에서 Decal이 Scene Depth(Texture2DMS)를 안전하게 읽을 수 있도록 1-Sample로 미리 옮겨 담는 용도
	AssetLoader->LoadPixelShader("DecalSceneDepthResolvePixelShader.json", AssetOwner::Engine);

	//IBL 굽기용 Pixel Shader (Vertex Shader는 DefaultQuad2DVertexShader 재사용)
	AssetLoader->LoadPixelShader("IBLBRDFIntegrationPixelShader.json", AssetOwner::Engine);
	AssetLoader->LoadPixelShader("IBLIrradianceConvolutionPixelShader.json", AssetOwner::Engine);
	AssetLoader->LoadPixelShader("IBLPrefilterConvolutionPixelShader.json", AssetOwner::Engine);

	//UI(FPImage) 전용 Pixel Shader (Vertex Shader는 DefaultQuad2DVertexShader 재사용)
	AssetLoader->LoadPixelShader("DefaultUIImagePixelShader.json", AssetOwner::Engine);

	//UI(중첩 FPCanvasPanel) 전용 Pixel Shader (Vertex Shader는 DefaultQuad2DVertexShader 재사용)
	AssetLoader->LoadPixelShader("DefaultUICanvasPixelShader.json", AssetOwner::Engine);

	//StaticMesh Load
	AssetLoader->LoadStaticMesh("Cube_StaticMesh.json", AssetOwner::Engine);
	AssetLoader->LoadStaticMesh("Sphere_StaticMesh.json", AssetOwner::Engine);
	AssetLoader->LoadStaticMesh("Plane_StaticMesh.json", AssetOwner::Engine);
	AssetLoader->LoadStaticMesh("SkyBoxQuad_StaticMesh.json", AssetOwner::Engine);

	//Texture Load
	AssetLoader->LoadTexture("Default_Texture512.json", AssetOwner::Engine);
	AssetLoader->LoadTexture("Checker_bmp.json", AssetOwner::Engine);
	AssetLoader->LoadTexture("Checker_dds.json", AssetOwner::Engine);
	AssetLoader->LoadTexture("DefaultSphereMap.json", AssetOwner::Engine);

	//Material Load
	AssetLoader->LoadMaterial("DefaultMaterial.json", AssetOwner::Engine);
	AssetLoader->LoadMaterial("DefaultSkyBoxMaterial.json", AssetOwner::Engine);
	AssetLoader->LoadMaterial("DefaultPBRMaterial.json", AssetOwner::Engine);
	AssetLoader->LoadMaterial("DefaultOceanMaterial.json", AssetOwner::Engine);
	AssetLoader->LoadMaterial("DefaultDecalMaterial.json", AssetOwner::Engine);
	AssetLoader->LoadMaterial("DefaultFXMaterial.json", AssetOwner::Engine);
	AssetLoader->LoadMaterial("DefaultUIImageMaterial.json", AssetOwner::Engine);
	AssetLoader->LoadMaterial("DefaultUICanvasMaterial.json", AssetOwner::Engine);
	AssetLoader->LoadMaterial("DefaultWidgetComponentMaterial.json", AssetOwner::Engine);

	//DepthStencilState Load
	AssetLoader->LoadDepthStencilState("DS_DEPTH_ON.json", AssetOwner::Engine);
	AssetLoader->LoadDepthStencilState("DS_DEPTH_OFF.json", AssetOwner::Engine);
	AssetLoader->LoadDepthStencilState("DS_DEPTH_WRITE_OFF.json", AssetOwner::Engine);
	AssetLoader->LoadDepthStencilState("DS_DEPTH_ON_STENCIL_ON.json", AssetOwner::Engine);
	AssetLoader->LoadDepthStencilState("DS_DEPTH_OFF_STENCIL_ON.json", AssetOwner::Engine);
	AssetLoader->LoadDepthStencilState("DS_DEPTH_WRITE_OFF_STENCIL_ON.json", AssetOwner::Engine);
	AssetLoader->LoadDepthStencilState("DS_DEPTH_ON_STENCIL_EQUAL_KEEP.json", AssetOwner::Engine);
	AssetLoader->LoadDepthStencilState("DS_DEPTH_ON_STENCIL_EQUAL_INCR.json", AssetOwner::Engine);
	AssetLoader->LoadDepthStencilState("DS_DEPTH_ON_STENCIL_NOTEQUAL_KEEP.json", AssetOwner::Engine);

	//BlendState Load
	AssetLoader->LoadBlendState("BS_DEFAULT.json", AssetOwner::Engine);
	AssetLoader->LoadBlendState("BS_ADD.json", AssetOwner::Engine);
	AssetLoader->LoadBlendState("BS_FX_ALPHA.json", AssetOwner::Engine);
	AssetLoader->LoadBlendState("BS_PREMULT_ALPHA.json", AssetOwner::Engine);
	AssetLoader->LoadBlendState("BS_DECAL_ALPHA.json", AssetOwner::Engine);

	//RasterizerState Load
	AssetLoader->LoadRasterizerState("RS_SOLID.json", AssetOwner::Engine);
	AssetLoader->LoadRasterizerState("RS_WIREFRM.json", AssetOwner::Engine);
	AssetLoader->LoadRasterizerState("RS_CULLBACK.json", AssetOwner::Engine);
	AssetLoader->LoadRasterizerState("RS_CULLFRONT.json", AssetOwner::Engine);

	//Decal 전용 CullFront : 카메라가 Decal Box에 가깝거나 내부로 들어가도 Near Plane에 Box Mesh가 잘려 사라지지
	//않도록 DepthClipEnable을 꺼둔 버전 (Decal은 Depth Test를 쓰지 않고 Pixel Shader에서 직접 Clip하므로 안전함)
	AssetLoader->LoadRasterizerState("RS_DECAL_CULLFRONT.json", AssetOwner::Engine);
	AssetLoader->LoadRasterizerState("RS_DECAL_CULLFRONT_FCCW.json", AssetOwner::Engine);
	AssetLoader->LoadRasterizerState("RS_WIRECULLBACK.json", AssetOwner::Engine);
	AssetLoader->LoadRasterizerState("RS_WIRECULLFRONT.json", AssetOwner::Engine);

	//FrontCounterClockwise = true 짝 (반사로 핸드니스가 뒤집히는 PlanarReflectionRenderPass 전용)
	AssetLoader->LoadRasterizerState("RS_SOLID_FCCW.json", AssetOwner::Engine);
	AssetLoader->LoadRasterizerState("RS_WIREFRM_FCCW.json", AssetOwner::Engine);
	AssetLoader->LoadRasterizerState("RS_CULLBACK_FCCW.json", AssetOwner::Engine);
	AssetLoader->LoadRasterizerState("RS_CULLFRONT_FCCW.json", AssetOwner::Engine);
	AssetLoader->LoadRasterizerState("RS_WIRECULLBACK_FCCW.json", AssetOwner::Engine);
	AssetLoader->LoadRasterizerState("RS_WIRECULLFRONT_FCCW.json", AssetOwner::Engine);

	//SamplerState Load
	//Point
	AssetLoader->LoadSamplerState("Filter_Point_Sampler_CLAMP.json", AssetOwner::Engine);
	AssetLoader->LoadSamplerState("Filter_Point_Sampler_Wrap.json", AssetOwner::Engine);
	AssetLoader->LoadSamplerState("Filter_Point_Sampler_Mirror.json", AssetOwner::Engine);
	AssetLoader->LoadSamplerState("Filter_Point_Sampler_Mirror_Once.json", AssetOwner::Engine);
	AssetLoader->LoadSamplerState("Filter_Point_Sampler_Border.json", AssetOwner::Engine);
	AssetLoader->LoadSamplerState("Filter_Point_Sampler_BorderColor_RED.json", AssetOwner::Engine);
	AssetLoader->LoadSamplerState("Filter_Point_Sampler_BorderColor_BLUE.json", AssetOwner::Engine);
	AssetLoader->LoadSamplerState("Filter_Point_Sampler_BorderColor_GREEN.json", AssetOwner::Engine);
	AssetLoader->LoadSamplerState("Filter_Point_Sampler_BorderColor_MAGENTA.json", AssetOwner::Engine);

	//Bi-Linear
	AssetLoader->LoadSamplerState("Filter_Bi_Linear_Sampler_CLAMP.json", AssetOwner::Engine);
	AssetLoader->LoadSamplerState("Filter_Bi_Linear_Sampler_Wrap.json", AssetOwner::Engine);
	AssetLoader->LoadSamplerState("Filter_Bi_Linear_Sampler_Mirror.json", AssetOwner::Engine);
	AssetLoader->LoadSamplerState("Filter_Bi_Linear_Sampler_Mirror_Once.json", AssetOwner::Engine);
	AssetLoader->LoadSamplerState("Filter_Bi_Linear_Sampler_Border.json", AssetOwner::Engine);
	AssetLoader->LoadSamplerState("Filter_Bi_Linear_Sampler_BorderColor_RED.json", AssetOwner::Engine);
	AssetLoader->LoadSamplerState("Filter_Bi_Linear_Sampler_BorderColor_BLUE.json", AssetOwner::Engine);
	AssetLoader->LoadSamplerState("Filter_Bi_Linear_Sampler_BorderColor_GREEN.json", AssetOwner::Engine);
	AssetLoader->LoadSamplerState("Filter_Bi_Linear_Sampler_BorderColor_MAGENTA.json", AssetOwner::Engine);

	//Tri-Linear (Mip-Map On)
	AssetLoader->LoadSamplerState("Filter_Tri_Linear_Sampler_CLAMP.json", AssetOwner::Engine);
	AssetLoader->LoadSamplerState("Filter_Tri_Linear_Sampler_SphereMap.json", AssetOwner::Engine);
	AssetLoader->LoadSamplerState("Filter_Tri_Linear_Sampler_Wrap.json", AssetOwner::Engine);
	AssetLoader->LoadSamplerState("Filter_Tri_Linear_Sampler_Mirror.json", AssetOwner::Engine);
	AssetLoader->LoadSamplerState("Filter_Tri_Linear_Sampler_Mirror_Once.json", AssetOwner::Engine);
	AssetLoader->LoadSamplerState("Filter_Tri_Linear_Sampler_Border.json", AssetOwner::Engine);
	AssetLoader->LoadSamplerState("Filter_Tri_Linear_Sampler_BorderColor_RED.json", AssetOwner::Engine);
	AssetLoader->LoadSamplerState("Filter_Tri_Linear_Sampler_BorderColor_BLUE.json", AssetOwner::Engine);
	AssetLoader->LoadSamplerState("Filter_Tri_Linear_Sampler_BorderColor_GREEN.json", AssetOwner::Engine);
	AssetLoader->LoadSamplerState("Filter_Tri_Linear_Sampler_BorderColor_MAGENTA.json", AssetOwner::Engine);

	//Anistropy
	AssetLoader->LoadSamplerState("Filter_Anistropy_Linear_Sampler_CLAMP.json", AssetOwner::Engine);
	AssetLoader->LoadSamplerState("Filter_Anistropy_Linear_Sampler_Wrap.json", AssetOwner::Engine);
	AssetLoader->LoadSamplerState("Filter_Anistropy_Linear_Sampler_Mirror.json", AssetOwner::Engine);
	AssetLoader->LoadSamplerState("Filter_Anistropy_Linear_Sampler_Mirror_Once.json", AssetOwner::Engine);
	AssetLoader->LoadSamplerState("Filter_Anistropy_Linear_Sampler_Border.json", AssetOwner::Engine);
	AssetLoader->LoadSamplerState("Filter_Anistropy_Linear_Sampler_BorderColor_RED.json", AssetOwner::Engine);
	AssetLoader->LoadSamplerState("Filter_Anistropy_Linear_Sampler_BorderColor_BLUE.json", AssetOwner::Engine);
	AssetLoader->LoadSamplerState("Filter_Anistropy_Linear_Sampler_BorderColor_GREEN.json", AssetOwner::Engine);
	AssetLoader->LoadSamplerState("Filter_Anistropy_Linear_Sampler_BorderColor_MAGENTA.json", AssetOwner::Engine);

	//Shadow Map PCF Comparison Sampler
	AssetLoader->LoadSamplerState("Filter_Shadow_Comparison_Sampler.json", AssetOwner::Engine);
};