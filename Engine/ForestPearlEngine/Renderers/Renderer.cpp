#include "Renderer.h"
#include "DirectXMath.h"
#include <queue>
#include <assert.h>
#include <iostream>
#include <algorithm>
#include <cmath>

#include "../FPGameInstance.h"
#include "../FPAssetManager.h"
#include "../FPMaterialInterface.h"
#include "../FPGameProjectSetting.h"
#include "../FPAssetLoadingSystem.h"

#include "FPRenderingCommon.h"
#include "../FPTextRenderProxyList.h"
#include "../FPMeshRenderProxyList.h"
#include "../FPOceanRenderProxyList.h"
#include "../FPDecalRenderProxyList.h"
#include "../FPCameraRenderProxyList.h"
#include "../FPBloomRenderProxyList.h"
#include "../FPGizmoRenderProxyList.h"
#include "../FPLightRenderProxyList.h"
#include "../FPSkyLightRenderProxyList.h"
#include "../FPMeshNormalRenderProxyList.h"
#include "../FPSceneCaptureRenderProxyList.h"
#include "../FPPlanarReflectionRenderProxyList.h"
#include "../FPCascadeShadowRenderProxyList.h"
#include "../FPEffectRenderList.h"
#include "../FPStaticMesh.h"
#include "../FPCanvasRenderProxyList.h"
#include "../FPCanvasPanel.h"
#include "../FPImage.h"
#include "../FPWidgetComponent.h"
#include "../FPWidgetComponentRenderProxyList.h"
#include "../FTransform.h"

//맘에 안들기는 하는 데 우선..
#include "../Object/Actor.h"


//객체 해제/제거 매크로()
#ifndef SafeRelease
template<typename T> void _SafeRelease(T*& ptr)
{
	if (ptr) { ptr.Release(); ptr = nullptr; }
}
template<typename T> void _SafeDelete(T*& ptr)
{
	//if (ptr)					//조건 생략가.
	{ delete ptr;	ptr = nullptr; }
}
template<typename T> void _SafeDelArray(T*& ptr)
{
	//if (ptr)					//조건 생략가.
	{ delete[] ptr;	ptr = nullptr; }
}
#define SafeRelease		_SafeRelease
#define SafeDelete		_SafeDelete
#define SafeDelArray	_SafeDelArray
#endif

//DirectX Math 타입
// XMMATRIX		<행렬		: 16바이트 정렬,	SIMD 버전,	전역/지역 변수용,		Register Type
// XMFLOAT4X4	<행렬		: 일반 버전,		SIMD 미지원, Class 데이터 저장용,	Storage Type
// XMVECTOR		<4성분 백터	: 16바이트 정렬,	SIMD 버전,	전역/지역 변수용,		RegisterType
// XMFLOAT4		<4성분 벡터	: 일반 버전,		SIMD 미지원,	Class 데이터 저장용,	Storage Type
// XMFLOAT4		<3성분 벡터	: 일반 버전,		SIMD 미지원,	Class 데이터 저장용,	Storage Type
// XMFLOAT4		<2성분 벡터	: 일반 버전,		SIMD 미지원,	Class 데이터 저장용,	Storage Type

//색상 타입 2가지
// XMCOLOR		<색상,	4성분 (r, g, b, a)	[정수형 0 ~ 255]
// XMFLOAT4		<색상,	4성분 (r, g, b, a)	[실수형 0 ~ 1.0]
// 


void Renderer::SetRasterizerState(FPAssetManager* AssetManager, bool bFillSolid, bool bCullBack, bool bFlipCull)
{
	std::string Name;
	if (bFillSolid) Name = bCullBack ? FPDefaultAssetName::RasterizerState_CullBack : FPDefaultAssetName::RasterizerState_Solid;
	else Name = bCullBack ? FPDefaultAssetName::RasterizerState_WireCullBack : FPDefaultAssetName::RasterizerState_WireFrame;

	//반사 등으로 핸드니스가 뒤집히는 경우 CullMode는 그대로 두고 FrontCounterClockwise만 뒤집은 전용 State 사용
	if (bFlipCull) Name += FPDefaultAssetName::RasterizerState_FrontCounterClockwiseSuffix;

	FPRasterizerStateData& RasterizerStateData = AssetManager->GetRasterizerStateData(Name);
	Device.RSSetState(RasterizerStateData.RasterizerStateData);
}

void Renderer::Quad2DRenderPass(std::string& InRenderTarget)
{
	if (!Device.IsDeviceReady()) return;		//Device 가 소실되면 이 Pass 를 건너뜀

	Device.SetCurrentRenderPass(FPRenderPassName::Quad2DRenderPass);

	//상수 버퍼 14개씩 Set
	for (int i = 0; i < 14; ++i)
	{
		Device.VSSetConstantBuffers(i, 1);
		Device.PSSetConstantBuffers(i, 1);
	}

	//화면 해상도 정보를 가져옴
	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
	FPGameProjectSetting* GameProjectSetting = static_cast<FPGameProjectSetting*>(FPGameInstance::Get().GetGameProjectSetting());

	float DisplayWidth = static_cast<float>(GameProjectSetting->GetDisplayWidth());
	float DisplayHeight = static_cast<float>(GameProjectSetting->GetDeisplayHeight());


	//////////////////////////////////////////////////////////////////////////
	// 
	// 필요한 행렬 연산
	// 
	//Quad용 모델링 행렬
	RenderingData::MVPConstBuffer MVPCB;
	
	//단위 행렬 사용
	MakeQuad2DMVP(MVPCB, DisplayWidth, DisplayHeight);
	//
	//
	//
	///////////////////////////////////////////////////////////////////////////

	//렌더링 관련 설정
	
	// BackBuffer Setting
	//BackBuffer RenderTarget / DepthStencil Default Set
	FPDepthStencilData& BackBufferDepthStencilData = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager())->GetDepthStencilData(FPDefaultAssetName::DepthStencil_BackBuffer);
	Device.OMSetBackBufferRenderTargets(1, BackBufferDepthStencilData.DepthStencilView);

	//컬링 OFF
	SetRasterizerState(AssetManager, bFill, false);

	//Blend 설정 우선 OFF
	Device.OMSetBlendState(static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager())->GetBlendStateData(FPDefaultAssetName::BlendState_Default).BlendStateData);

	//Topology 설정
	Device.IASetPrimitiveTopology(Topology::TRIANGLESTRIP);

	//깊이버퍼 쓰기는 우선 OFF
	FPDepthStencilStateData& DepthStencilStateData = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager())->GetDepthStencilStateData(FPDefaultAssetName::DepthStencilState_DepthOff);
	Device.OMSetDepthStencilState(DepthStencilStateData.DepthStencilData);

	//ViewPort설정 우선 전체 화면
	Device.SetViewPort(0, 0, (float)DisplayWidth, (float)DisplayHeight, 0, 1);

	//셰이더 / InputLayout Set
	std::string VertexShaderPath = FPDefaultAssetName::VertexShader_DefaultQuad2D;
	std::string PixelShaderPath = FPDefaultAssetName::PixelShader_DefaultQuad2D;
	std::tuple<void*, void*, void*> VertexShaderData = AssetManager->GetVertexShader(VertexShaderPath);
	std::pair<void*, void*> PixelShaderData = AssetManager->GetPixelShader(PixelShaderPath);

	//입력 레이아웃 설정
	Device.IASetInputLayout(std::get<2>(VertexShaderData));

	//Shader 설정
	Device.VSSetShader(std::get<0>(VertexShaderData));
	Device.PSSetShader(std::get<0>(PixelShaderData));

	//Object 상수 버퍼 갱신
	Device.UpdateVertexShaderSubresource(0, reinterpret_cast<const uint8_t*>(&MVPCB), 0, 1280);
	RenderingData::ClipPlanarReflectionConstBuffer ClipCB;
	Device.UpdateVertexShaderSubresource(13, reinterpret_cast<const uint8_t*>(&ClipCB), 0, sizeof(RenderingData::ClipPlanarReflectionConstBuffer));
	Device.UpdatePixelShaderSubresource(0, reinterpret_cast<const uint8_t*>(&MVPCB), 0, 1280);

	//Texture 세팅
	void* TextureData = nullptr;

	//Texture 가져옴 (우선, RenderTarget에 있는 데이터만 가져옴)
	TextureData = AssetManager->GetRenderTargetData(InRenderTarget).ShaderResourceView;
	
	//Texture 설정
	Device.PSSetShaderResources(0, 1, TextureData);

	//텍스처 샘플러는 Clamp를 씀
	Device.PSSetSamplers(0, 1, AssetManager->GetSamplerStateData(FPDefaultAssetName::SamplerState_TriLinearClamp).SamplerStateData);

	//Quad Mesh Setting
	FPVertexBufferData PositionVB = AssetManager->GetPositionVertexBuffer(FPDefaultAssetName::Mesh_Quad2D);
	FPVertexBufferData NormalVB = AssetManager->GetNormalVertexBuffer(FPDefaultAssetName::Mesh_Quad2D);
	FPVertexBufferData ColorVB = AssetManager->GetColorVertexBuffer(FPDefaultAssetName::Mesh_Quad2D);
	FPVertexBufferData UVVB = AssetManager->GetUVVertexBuffer(FPDefaultAssetName::Mesh_Quad2D);
	FPIndexBufferData IndexB = AssetManager->GetIndexBuffer(FPDefaultAssetName::Mesh_Quad2D);
	FPVertexBufferData TangentVB = AssetManager->GetTangentVertexBuffer(FPDefaultAssetName::Mesh_Quad2D);

	Device.IASetVertexBuffers(0, 1, PositionVB.VertexBuffer, &(PositionVB.Stride), &(PositionVB.Offset));
	Device.IASetVertexBuffers(1, 1, NormalVB.VertexBuffer, &(NormalVB.Stride), &(NormalVB.Offset));
	Device.IASetVertexBuffers(2, 1, ColorVB.VertexBuffer, &(ColorVB.Stride), &(ColorVB.Offset));
	Device.IASetVertexBuffers(3, 1, UVVB.VertexBuffer, &(UVVB.Stride), &(UVVB.Offset));
	Device.IASetVertexBuffers(4, 1, TangentVB.VertexBuffer, &(TangentVB.Stride), &(TangentVB.Offset));
	Device.IASetIndexBuffers(IndexB.IndexBuffer, IndexB.Offset);

	Device.DrawIndexed(IndexB.Index_Cnt, 0, 0);
	Device.PSSetShaderResources(0, 1, nullptr);
}

Renderer::~Renderer() = default;

Renderer::Renderer(RenderingDevice& Device) : Device(Device)
{
}

////////////////////////////
//
// Loading Screen
//
// Asset Loading 중 World 가 만들어지기 전에 쓰이므로 Camera · World · Actor · RenderProxyList 를 쓰지 않음
// PreLoad 로 만들어 둔 Quad2D Mesh · DefaultQuad2D Vertex Shader · State · Material 만 사용
//
void Renderer::CreateLoadingScreenMaterials()
{
	if (LoadingScreenMaterial != nullptr && LoadingBarMaterial != nullptr) return;

	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
	FPAssetLoadingSystem* LoadingSystem = static_cast<FPAssetLoadingSystem*>(FPGameInstance::Get().GetAssetLoadingSystem());

	//프로젝트가 지정한 Material (GameProject.json 의 Loading.LoadingMaterial) 이 없으면 엔진 기본 Material
	const std::string& CustomMaterial = LoadingSystem->GetSettings().LoadingMaterial;
	const std::string ScreenMaterialName = (!CustomMaterial.empty() && AssetManager->HasMaterialData(CustomMaterial)) ? CustomMaterial : FPDefaultAssetName::Material_DefaultLoadingScreen;

	if (!CustomMaterial.empty() && ScreenMaterialName != CustomMaterial)
	{
		std::cout << "[Renderer] Loading Material 이 PreLoad 에 등록되어 있지 않아 기본 Material 을 사용합니다 : " << CustomMaterial << "\n";
	}

	//Loading Screen 은 Vertex Shader 를 DefaultQuad2DVertexShader 로 고정해서 만듦 (PostProcess Material 과 동일)
	if (LoadingScreenMaterial == nullptr) LoadingScreenMaterial = AssetManager->MakeMaterial(ScreenMaterialName, true);
	if (LoadingBarMaterial == nullptr) LoadingBarMaterial = AssetManager->MakeMaterial(FPDefaultAssetName::Material_DefaultLoadingBar, true);

	if ((LoadingScreenMaterial == nullptr || LoadingBarMaterial == nullptr) && !bLoadingScreenMaterialMissing)
	{
		bLoadingScreenMaterialMissing = true;
		std::cout << "[Renderer] Loading Screen Material 을 만들지 못했습니다 : Clear 색만 출력합니다" << "\n";
	}
}

void Renderer::DrawLoadingQuad(FPMaterialInterface* Material, float X, float Y, float W, float H)
{
	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
	FPGameProjectSetting* GameProjectSetting = static_cast<FPGameProjectSetting*>(FPGameInstance::Get().GetGameProjectSetting());

	const float DisplayWidth = static_cast<float>(GameProjectSetting->GetDisplayWidth());
	const float DisplayHeight = static_cast<float>(GameProjectSetting->GetDeisplayHeight());

	//Material 이 Quad 가 아닌 영역에 그리도록 Viewport 만 바꿈 (Quad 는 항상 Viewport 전체를 채움)
	Device.SetViewPort(X, Y, W, H, 0.0f, 1.0f);

	//Blend : Material 에 지정된 BlendState
	Device.OMSetBlendState(AssetManager->GetBlendStateData(*(Material->GetBlendState())).BlendStateData);

	//Pixel Shader : Material 의 Pixel Shader (Vertex Shader 는 DefaultQuad2DVertexShader 로 고정)
	std::pair<void*, void*> PixelShaderData = AssetManager->GetPixelShader(*(Material->GetPixelShader()));
	Device.PSSetShader(std::get<0>(PixelShaderData));

	//Object 상수 버퍼 (슬롯 0) : Quad2DRenderPass 와 동일
	RenderingData::MVPConstBuffer MVPCB;
	MakeQuad2DMVP(MVPCB, DisplayWidth, DisplayHeight);
	Device.UpdateVertexShaderSubresource(0, reinterpret_cast<const uint8_t*>(&MVPCB), 0, 1280);
	RenderingData::ClipPlanarReflectionConstBuffer ClipCB;
	Device.UpdateVertexShaderSubresource(13, reinterpret_cast<const uint8_t*>(&ClipCB), 0, sizeof(RenderingData::ClipPlanarReflectionConstBuffer));
	Device.UpdatePixelShaderSubresource(0, reinterpret_cast<const uint8_t*>(&MVPCB), 0, 1280);

	//Material 상수 버퍼
	FPConstantBufferRenderData* VertexConstBuffer = Material->GetVertexConstantBufferRenderData();
	for (FPConstantBufferInfo ConstantBufferInfo : VertexConstBuffer->ConstantBuffers)
	{
		Device.UpdateVertexShaderSubresource(ConstantBufferInfo.Slot, VertexConstBuffer->Buffer.data(), static_cast<UINT>(ConstantBufferInfo.Offset), static_cast<UINT>(ConstantBufferInfo.Size));
	}

	FPConstantBufferRenderData* PixelConstBuffer = Material->GetPixelConstantBufferRenderData();
	for (FPConstantBufferInfo ConstantBufferInfo : PixelConstBuffer->ConstantBuffers)
	{
		Device.UpdatePixelShaderSubresource(ConstantBufferInfo.Slot, PixelConstBuffer->Buffer.data(), static_cast<UINT>(ConstantBufferInfo.Offset), static_cast<UINT>(ConstantBufferInfo.Size));
	}

	//Material JSON 에 지정된 텍스처 / 샘플러 (PreLoad 된 Texture 만 사용)
	const std::vector<FPReflectionResourceInfo>& Resources = Material->GetReflectionData()->Resources;
	for (const FPReflectionResourceInfo& TextureItem : Resources)
	{
		void* TextureData = nullptr;
		if (TextureItem.TextureType == Texture2D && AssetManager->HasTextureData(TextureItem.AssetName)) { TextureData = AssetManager->GetTextureData(TextureItem.AssetName).ShaderResourceView; }

		Device.PSSetShaderResources(TextureItem.Slot, 1, TextureData);
	}

	const std::vector<FPReflectionSamplerInfo>& Samplers = Material->GetReflectionData()->Samplers;
	for (const FPReflectionSamplerInfo& SamplerItem : Samplers)
	{
		Device.PSSetSamplers(SamplerItem.Slot, 1, AssetManager->GetSamplerStateData(SamplerItem.SamplerType).SamplerStateData);
	}

	FPIndexBufferData IndexB = AssetManager->GetIndexBuffer(FPDefaultAssetName::Mesh_Quad2D);
	Device.DrawIndexed(IndexB.Index_Cnt, 0, 0);

	//텍스처 바인딩 해제 (다른 RenderPass 에 영향을 주지 않도록)
	for (const FPReflectionResourceInfo& TextureItem : Resources)
	{
		Device.PSSetShaderResources(TextureItem.Slot, 1, nullptr);
	}
}

void Renderer::DrawLoadingText(float Width, float Height)
{
	if (!Device.IsDeviceReady()) return;		//Device 가 소실되면 이 Pass 를 건너뜀

	if (FontBatch == nullptr) return;

	//Loading Screen 은 Engine Asset 의 DefaultFont 를 씀 (일반 Load 그룹의 Font 가 아직 없어도 동작해야 하므로 PreLoad 로 만들어 둔 것). 없으면 글자를 그리지 않음
	FPAssetManager* FontAssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
	SpriteFont* Font = FontAssetManager->GetFontOrDefault(FPDefaultAssetName::Font_Default);
	if (Font == nullptr) return;

	FPAssetLoadingSystem* LoadingSystem = static_cast<FPAssetLoadingSystem*>(FPGameInstance::Get().GetAssetLoadingSystem());

	//Font 에 없는 글자(한글 등)는 SpriteFont 가 예외를 던지므로 ASCII 만 출력
	auto ToAscii = [](const std::string& Text)
	{
		std::basic_string<TCHAR> Out;
		for (unsigned char C : Text) Out.push_back((C >= 32 && C < 127) ? static_cast<TCHAR>(C) : static_cast<TCHAR>('?'));
		return Out;
	};

	const int Percent = static_cast<int>(LoadingSystem->GetLoadingProgress() * 100.0f + 0.5f);
	std::basic_string<TCHAR> Line1 = ToAscii("Loading " + std::to_string(Percent) + "%  " + LoadingSystem->GetStageName());
	std::basic_string<TCHAR> Line2 = ToAscii(LoadingSystem->GetCurrentLoadingAsset());

	if (Line2.size() > 90) Line2 = Line2.substr(Line2.size() - 90);

	const float BarTop = Height * 0.85f;

	try
	{
		//SpriteBatch 는 Geometry Shader 를 쓰지 않으므로, 이전 Pass 의 Geometry Shader 가 남아 있지 않게 먼저 해제
		Device.ResetGeometryShader();

		FontBatch->Begin();

		XMFLOAT4 White = { 1.0f, 1.0f, 1.0f, 1.0f };
		XMFLOAT4 Gray = { 0.7f, 0.7f, 0.75f, 1.0f };
		XMFLOAT2 Pos1 = { Width * 0.2f, BarTop - 42.0f };
		XMFLOAT2 Pos2 = { Width * 0.2f, BarTop + Height * 0.012f + 10.0f };

		Font->DrawString(FontBatch, Line1.c_str(), Pos1, XMLoadFloat4(&White));
		Font->DrawString(FontBatch, Line2.c_str(), Pos2, XMLoadFloat4(&Gray));

		FontBatch->End();
	}
	catch (...)
	{
		HandleSpriteBatchFailure("Renderer::DrawLoadingText");

		//글자 출력 실패는 Loading 을 막지 않음
	}
}

void Renderer::LoadingScreenRenderPass()
{
	if (!Device.IsDeviceReady()) return;		//Device 가 소실되면 이 Pass 를 건너뜀

	Device.SetCurrentRenderPass(FPRenderPassName::LoadingScreenRenderPass);

	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
	FPAssetLoadingSystem* LoadingSystem = static_cast<FPAssetLoadingSystem*>(FPGameInstance::Get().GetAssetLoadingSystem());
	FPGameProjectSetting* GameProjectSetting = static_cast<FPGameProjectSetting*>(FPGameInstance::Get().GetGameProjectSetting());

	const FPAssetLoadingSettings& Settings = LoadingSystem->GetSettings();

	const float DisplayWidth = static_cast<float>(GameProjectSetting->GetDisplayWidth());
	const float DisplayHeight = static_cast<float>(GameProjectSetting->GetDeisplayHeight());

	CreateLoadingScreenMaterials();

	//BackBuffer RenderTarget / DepthStencil
	FPDepthStencilData& BackBufferDepthStencilData = AssetManager->GetDepthStencilData(FPDefaultAssetName::DepthStencil_BackBuffer);
	Device.OMSetBackBufferRenderTargets(1, BackBufferDepthStencilData.DepthStencilView);

	//상수 버퍼 14개 슬롯 바인딩
	for (int i = 0; i < 14; ++i)
	{
		Device.VSSetConstantBuffers(i, 1);
		Device.PSSetConstantBuffers(i, 1);
	}

	//Render State 를 직접 설정 : 컬링 없음, Solid, 깊이 없음, Triangle Strip
	SetRasterizerState(AssetManager, true, false);
	Device.OMSetDepthStencilState(AssetManager->GetDepthStencilStateData(FPDefaultAssetName::DepthStencilState_DepthOff).DepthStencilData);
	Device.IASetPrimitiveTopology(Topology::TRIANGLESTRIP);

	//Loading Screen 에서는 Geometry Shader 를 쓰지 않으므로 이전 RenderPass 의 GS 를 반드시 해제
	Device.ResetGeometryShader();

	//Vertex Shader / InputLayout : DefaultQuad2DVertexShader
	std::tuple<void*, void*, void*> VertexShaderData = AssetManager->GetVertexShader(FPDefaultAssetName::VertexShader_DefaultQuad2D);
	Device.IASetInputLayout(std::get<2>(VertexShaderData));
	Device.VSSetShader(std::get<0>(VertexShaderData));

	//Quad2D Mesh
	FPVertexBufferData PositionVB = AssetManager->GetPositionVertexBuffer(FPDefaultAssetName::Mesh_Quad2D);
	FPVertexBufferData NormalVB = AssetManager->GetNormalVertexBuffer(FPDefaultAssetName::Mesh_Quad2D);
	FPVertexBufferData ColorVB = AssetManager->GetColorVertexBuffer(FPDefaultAssetName::Mesh_Quad2D);
	FPVertexBufferData UVVB = AssetManager->GetUVVertexBuffer(FPDefaultAssetName::Mesh_Quad2D);
	FPIndexBufferData IndexB = AssetManager->GetIndexBuffer(FPDefaultAssetName::Mesh_Quad2D);
	FPVertexBufferData TangentVB = AssetManager->GetTangentVertexBuffer(FPDefaultAssetName::Mesh_Quad2D);

	Device.IASetVertexBuffers(0, 1, PositionVB.VertexBuffer, &(PositionVB.Stride), &(PositionVB.Offset));
	Device.IASetVertexBuffers(1, 1, NormalVB.VertexBuffer, &(NormalVB.Stride), &(NormalVB.Offset));
	Device.IASetVertexBuffers(2, 1, ColorVB.VertexBuffer, &(ColorVB.Stride), &(ColorVB.Offset));
	Device.IASetVertexBuffers(3, 1, UVVB.VertexBuffer, &(UVVB.Stride), &(UVVB.Offset));
	Device.IASetVertexBuffers(4, 1, TangentVB.VertexBuffer, &(TangentVB.Stride), &(TangentVB.Offset));
	Device.IASetIndexBuffers(IndexB.IndexBuffer, IndexB.Offset);

	if (LoadingScreenMaterial != nullptr && LoadingBarMaterial != nullptr)
	{
		//엔진 기본 배경 Material 은 설정의 BackgroundColor 를 Tint 로 사용 (프로젝트 지정 Material 은 그대로 둠)
		if (Settings.LoadingMaterial.empty() || !AssetManager->HasMaterialData(Settings.LoadingMaterial))
		{
			LoadingScreenMaterial->SetParameter(FPShaderType::PS, "UIConstantBuffer", "TintColor", FPVector4(Settings.BackgroundColor[0], Settings.BackgroundColor[1], Settings.BackgroundColor[2], 1.0f));
		}

		//배경 : 화면 전체
		DrawLoadingQuad(LoadingScreenMaterial, 0.0f, 0.0f, DisplayWidth, DisplayHeight);

		//진행률 Bar : 화면 가로 60%, 세로 1.2%, 아래에서 15% 위치
		if (Settings.bShowProgressBar)
		{
			const float BarWidth = DisplayWidth * 0.6f;
			const float BarHeight = (std::max)(DisplayHeight * 0.012f, 4.0f);
			const float BarX = (DisplayWidth - BarWidth) * 0.5f;
			const float BarY = DisplayHeight * 0.85f;

			//Bar 가 화면 가로 20% ~ 80% 이므로 문구는 20% 위치에 맞춤
			float Progress = LoadingSystem->GetLoadingProgress();
			Progress = (std::min)((std::max)(Progress, 0.0f), 1.0f);

			LoadingBarMaterial->SetParameter(FPShaderType::PS, "UIConstantBuffer", "TintColor", FPVector4(Settings.BarBackColor[0], Settings.BarBackColor[1], Settings.BarBackColor[2], 1.0f));
			DrawLoadingQuad(LoadingBarMaterial, BarX, BarY, BarWidth, BarHeight);

			const float FillWidth = BarWidth * Progress;
			if (FillWidth >= 1.0f)
			{
				LoadingBarMaterial->SetParameter(FPShaderType::PS, "UIConstantBuffer", "TintColor", FPVector4(Settings.BarColor[0], Settings.BarColor[1], Settings.BarColor[2], 1.0f));
				DrawLoadingQuad(LoadingBarMaterial, BarX, BarY, FillWidth, BarHeight);
			}
		}

		//다음 RenderPass 가 쓸 수 있도록 Viewport 를 전체 화면으로 되돌림
		Device.SetViewPort(0.0f, 0.0f, DisplayWidth, DisplayHeight, 0.0f, 1.0f);
	}

	if (Settings.bShowProgressBar)
	{
		DrawLoadingText(DisplayWidth, DisplayHeight);
	}
}

void Renderer::CreateCamList()
{
	//객체는 남기고 유효 개수만 초기화
	this->CameraList.Reset();
	BloomList.Reset();

	//Camera List
	FPCameraRenderProxyList* CameraList = static_cast<FPCameraRenderProxyList*>(FPGameInstance::Get().GetCameraList());
	auto& CamList = CameraList->GetRenderList();

	for (const auto& CamItemPtr : CamList)
	{
		CameraProxy& CamItem = *CamItemPtr;

		//Cam이 활성 상태가 아니라면 넘어감
		if (!(*(CamItem.Active))) continue;

		RenderingData::CameraItem& RenderCamItem = this->CameraList.Acquire();
		RenderCamItem.Location = *(CamItem.Location);
		RenderCamItem.Rotation = *(CamItem.Rotation);
		RenderCamItem.Scale = *(CamItem.Scale);

		RenderCamItem.View = *(CamItem.View);
		RenderCamItem.Projection = *(CamItem.Projection);

		RenderCamItem.Fov = *(CamItem.Fov);
		RenderCamItem.Aspect = *(CamItem.Aspect);
		RenderCamItem.Zn = *(CamItem.Zn);
		RenderCamItem.Zf = *(CamItem.Zf);
		RenderCamItem.ProjectionMode = *(CamItem.ProjectionMode);
		RenderCamItem.OrthoWidth = *(CamItem.OrthoWidth);

		//Frustum Culling : 설정은 값으로 복사하고, 이 View 의 최종 View · Projection 으로 Culling Frustum 을 한 번만 계산 (같은 CameraItem 을 쓰는 Pass 가 재사용)
		RenderCamItem.FrustumCullingSettings = (CamItem.FrustumCullingSettings != nullptr) ? *(CamItem.FrustumCullingSettings) : FPFrustumCullingSettings();
		UpdateCameraFrustum(RenderCamItem);
	}

	//Bloom List : BloomComponent가 등록한 Proxy 중 사용 중인 것만 복사
	FPBloomRenderProxyList* BloomRenderList = static_cast<FPBloomRenderProxyList*>(FPGameInstance::Get().GetBloomRenderList());
	for (const auto& BloomItemPtr : BloomRenderList->GetRenderList())
	{
		const BloomProxy& BloomItem = *BloomItemPtr;

		//소유 Camera가 비활성이거나 Bloom이 꺼져 있으면 넘어감
		if (BloomItem.Active && !(*BloomItem.Active)) continue;
		if (!(*BloomItem.Enabled)) continue;

		RenderingData::BloomItem& RenderBloomItem = BloomList.Acquire();
		RenderBloomItem.Threshold = *BloomItem.Threshold;
		RenderBloomItem.Intensity = *BloomItem.Intensity;
		RenderBloomItem.BlurScale = *BloomItem.BlurScale;
		RenderBloomItem.BlurIterations = *BloomItem.BlurIterations;
		std::copy_n(BloomItem.BlurWeights, 5, RenderBloomItem.BlurWeights);
		std::copy_n(BloomItem.LumaCoefficients, 3, RenderBloomItem.LumaCoefficients);
		RenderBloomItem.ExtractScale = *BloomItem.ExtractScale;
	}

}

void Renderer::CreateMeshRenderList()
{
	//객체와 내부 String · Vector 메모리는 남기고 유효 개수만 초기화
	OpaqueRenderList.Reset();
	MaskedRenderList.Reset();
	TranslucentRenderList.Reset();
	SkyBoxRenderList.Reset();
	PlanarReflectionOpaqueRenderList.Reset();
	PlanarReflectionMaskedRenderList.Reset();
	PlanarReflectionmTranslucentRenderList.Reset();

	//Mesh Render List
	FPMeshRenderProxyList* MeshRenderList = static_cast<FPMeshRenderProxyList*>(FPGameInstance::Get().GetMeshRenderList());
	auto& RenderList = MeshRenderList->GetRenderList();

	for (const auto& RenderItemDataPtr : RenderList)
	{
		const RenderProxy& RenderItemData = *RenderItemDataPtr;

		//활성화된 객체가 아니라면 넘어감
		if (!(*(RenderItemData.Active)))
		{
			continue;
		}

		//Proxy 정보로 먼저 담을 목록을 정함 (분류용 임시 RenderItem 을 만들지 않음)
		const bool bIsSky = *(RenderItemData.bIsSky);
		const bool bUsePlanarForwardReflections = *(RenderItemData.bUsePlanarForwardReflections);
		const FPMaterialDetail Detail = *(RenderItemData.Detail);

		FPReusableRenderList<RenderingData::MeshRenderItem>* TargetList = &SkyBoxRenderList;
		if (!bIsSky)
		{
			switch (Detail)
			{
				case FPMaterialDetail::Masked:
					if (bUsePlanarForwardReflections) TargetList = &PlanarReflectionMaskedRenderList;
					else TargetList = &MaskedRenderList;
					break;
				case FPMaterialDetail::Translucent:
					if (bUsePlanarForwardReflections) TargetList = &PlanarReflectionmTranslucentRenderList;
					else TargetList = &TranslucentRenderList;
					break;
				default:
					if (bUsePlanarForwardReflections) TargetList = &PlanarReflectionOpaqueRenderList;
					else TargetList = &OpaqueRenderList;
					break;
			}
		}

		//재사용 슬롯 : 이전 Frame 의 값이 남아 있으므로 모든 멤버를 갱신
		RenderingData::MeshRenderItem& MeshRenderData = TargetList->Acquire();
		MeshRenderData.Bounds = *(RenderItemData.Bounds);
		MeshRenderData.ActorName = static_cast<FPActor*>(RenderItemData.OwnActor)->GetName();		//살짝 맘에 들지는 않네...
		MeshRenderData.MeshPath = *(RenderItemData.MeshPath);
		MeshRenderData.NodeName = *(RenderItemData.NodeName);
		MeshRenderData.Location = *(RenderItemData.Location);
		MeshRenderData.Rotation = *(RenderItemData.Rotation);
		MeshRenderData.Scale = *(RenderItemData.Scale);
		MeshRenderData.VertexConstBuffer = *(RenderItemData.VertexConstBuffer);		//Material에 있는 모든 Vertex Constatnt Buffer를 넘겨 받음
		MeshRenderData.PixelConstBuffer = *(RenderItemData.PixelConstBuffer);		//Material에 있는 모든 Pixel Constatnt Buffer를 넘겨 받음

		//Material Instance 의 StructuredBuffer 데이터(Engine Material · 사용자 정의 Buffer)
		if (RenderItemData.InstanceBuffers != nullptr) MeshRenderData.InstanceBuffers = *(RenderItemData.InstanceBuffers);
		else MeshRenderData.InstanceBuffers.clear();

		if (RenderItemData.Resources != nullptr) MeshRenderData.Resources = *(RenderItemData.Resources);
		else MeshRenderData.Resources.clear();

		if (RenderItemData.Samplers != nullptr) MeshRenderData.Samplers = *(RenderItemData.Samplers);
		else MeshRenderData.Samplers.clear();

		//모델링 행렬 계산
		FPMatrix WorldMatrix = ((MeshRenderData.Scale) * (MeshRenderData.Rotation) * (MeshRenderData.Location));

		//Light / SkyLight 는 Frame 공용 데이터(GlobalLightData / GlobalSkyLightData)를 Renderer 가 한 번만 바인딩하므로 RenderItem 에 복사하지 않음

		//Material 처리
		MeshRenderData.VertexShaderPath = *(RenderItemData.VertexShaderPath);
		MeshRenderData.PixelShaderPath = *(RenderItemData.PixelShaderPath);
		MeshRenderData.TwoSided = *(RenderItemData.TwoSided);
		MeshRenderData.BlendState = *(RenderItemData.BlendState);
		MeshRenderData.Detail = Detail;
		MeshRenderData.bIsSky = bIsSky;
		MeshRenderData.bUsePlanarForwardReflections = bUsePlanarForwardReflections;
		MeshRenderData.StencilRefValue = *(RenderItemData.StencilRefValue);
		MeshRenderData.bCustomDepthStencil = *(RenderItemData.bCustomDepthStencil);
		MeshRenderData.bCastShadow = *(RenderItemData.bCastShadow);

		//World Bounds : RenderList 수집 때 항목당 한 번만 계산 (카메라가 여러 개여도 재사용). SkyBox 와 Component 가 Culling 에서 제외한 Mesh 는 항상 그림
		MeshRenderData.WorldBounds = TransformBounds(MeshRenderData.Bounds, WorldMatrix);
		MeshRenderData.bVisibleInCaptures = RenderItemData.bVisibleInCaptures;
		MeshRenderData.bFrustumCullable = !bIsSky && (RenderItemData.bFrustumCulling == nullptr || *(RenderItemData.bFrustumCulling));
	}

}

//Ocean Render List 생성 : FPOceanRenderProxyList를 순회해 OceanRenderItem으로 복사
//(Light/SkyLight 상수버퍼 병합, Detail별 분류는 OceanRenderPass 구현 시점에 추가)
void Renderer::CreateOceanRenderList()
{
	OceanRenderList.Reset();

	//Ocean Tile 통계는 Frame 마다 새로 집계
	OceanTileStatsMain = RenderingData::FPOceanTileStats();
	OceanTileStatsCapture = RenderingData::FPOceanTileStats();

	FPOceanRenderProxyList* OceanProxyList = static_cast<FPOceanRenderProxyList*>(FPGameInstance::Get().GetOceanRenderList());
	auto& RenderList = OceanProxyList->GetRenderList();

	for (const auto& RenderItemDataPtr : RenderList)
	{
		const OceanRenderProxy& RenderItemData = *RenderItemDataPtr;

		//활성화된 객체가 아니라면 넘어감
		if (!(*(RenderItemData.Active)))
		{
			continue;
		}

		//Tile Pool 이 아직 배치되지 않았으면(Plane 크기가 유효하지 않은 경우 등) 그릴 수 없음
		if (RenderItemData.Tiles == nullptr || RenderItemData.bTilePoolInitialized == nullptr || !(*(RenderItemData.bTilePoolInitialized)))
		{
			continue;
		}

		//재사용 슬롯 : 모든 멤버를 갱신
		RenderingData::OceanRenderItem& OceanRenderData = OceanRenderList.Acquire();
		OceanRenderData.Bounds = *(RenderItemData.Bounds);
		OceanRenderData.ActorName = static_cast<FPActor*>(RenderItemData.OwnActor)->GetName();
		OceanRenderData.MeshPath = *(RenderItemData.MeshPath);
		OceanRenderData.NodeName = *(RenderItemData.NodeName);
		OceanRenderData.VertexConstBuffer = *(RenderItemData.VertexConstBuffer);
		OceanRenderData.PixelConstBuffer = *(RenderItemData.PixelConstBuffer);

		if (RenderItemData.Resources != nullptr) OceanRenderData.Resources = *(RenderItemData.Resources);
		else OceanRenderData.Resources.clear();
		if (RenderItemData.Samplers != nullptr) OceanRenderData.Samplers = *(RenderItemData.Samplers);
		else OceanRenderData.Samplers.clear();

		OceanRenderData.VertexShaderPath = *(RenderItemData.VertexShaderPath);
		OceanRenderData.PixelShaderPath = *(RenderItemData.PixelShaderPath);
		OceanRenderData.TwoSided = *(RenderItemData.TwoSided);
		OceanRenderData.BlendState = *(RenderItemData.BlendState);
		OceanRenderData.Detail = *(RenderItemData.Detail);
		OceanRenderData.bIsSky = *(RenderItemData.bIsSky);
		OceanRenderData.bUsePlanarForwardReflections = *(RenderItemData.bUsePlanarForwardReflections);
		OceanRenderData.bCastShadow = *(RenderItemData.bCastShadow);

		//Ocean 전용 Wave/WaterBump/Grid 파라미터
		OceanRenderData.OceanBuffer = *(RenderItemData.OceanBuffer);
		OceanRenderData.StencilMask = *(RenderItemData.StencilMask);

		//Ocean Tile 9개 : World 변환 · Bounds · Active 만 값으로 복사 (공용 Mesh / Material 정보는 위에서 한 번만 복사). Tile 원본은 변경하지 않음
		unsigned int ActiveTiles = 0;
		for (unsigned int i = 0; i < MaxOceanTiles; ++i)
		{
			const FPOceanTile& Tile = (*RenderItemData.Tiles)[i];
			OceanRenderData.Tiles[i].WorldMatrix = Tile.WorldMatrix;
			OceanRenderData.Tiles[i].WorldBounds = Tile.WorldBounds;
			OceanRenderData.Tiles[i].bActive = Tile.bActive;
			if (Tile.bActive) ++ActiveTiles;
		}

		//Active 상태는 View 와 무관하므로 Frame 당 한 번만 집계 (Main Camera 통계에 기록)
		OceanTileStatsMain.TileCount += MaxOceanTiles;
		OceanTileStatsMain.ActiveTileCount += ActiveTiles;

		//Light / SkyLight 는 Frame 공용 데이터를 OceanRenderPass 가 바인딩
	}
}

void Renderer::CreateDecalRenderList()
{
	DecalRenderList.Reset();

	FPDecalRenderProxyList* DecalProxyList = static_cast<FPDecalRenderProxyList*>(FPGameInstance::Get().GetDecalRenderList());
	auto& RenderList = DecalProxyList->GetRenderList();

	//공용 Cube의 Local Bounds (공용 Cube의 Local Position 범위는 -0.5 ~ 0.5)
	static const FPBoxSphereBounds DecalLocalBounds = { FPVector3(0.0f, 0.0f, 0.0f), FPVector3(0.5f, 0.5f, 0.5f), 0.5f * sqrtf(3.0f) };

	for (const auto& RenderItemDataPtr : RenderList)
	{
		const FPDecalRenderProxy& RenderItemData = *RenderItemDataPtr;

		//활성화된 객체가 아니라면 넘어감
		if (!(*(RenderItemData.Active)))
		{
			continue;
		}

		//Material이 유효하지 않으면 넘어감
		FPMaterialInterface* DecalMaterial = *(RenderItemData.Material);
		if (DecalMaterial == nullptr)
		{
			continue;
		}

		//DecalWorldMatrix = DecalSizeScaleMatrix * ComponentScaleMatrix * ComponentRotationMatrix * ComponentLocationMatrix
		FPMatrix DecalSizeScaleMatrix = MatrixScaling(*(RenderItemData.DecalSize));

		FPMatrix DecalWorldMatrix =
			DecalSizeScaleMatrix
			* (*(RenderItemData.Scale))
			* (*(RenderItemData.Rotation))
			* (*(RenderItemData.Location));

		//재사용 슬롯 : 모든 멤버를 갱신
		RenderingData::DecalRenderItem& DecalRenderData = DecalRenderList.Acquire();
		DecalRenderData.WorldMatrix = DecalWorldMatrix;
		DecalRenderData.Bounds = TransformBounds(DecalLocalBounds, DecalWorldMatrix);
		DecalRenderData.ActorName = static_cast<FPActor*>(RenderItemData.OwnActor)->GetName();
		DecalRenderData.DecalColor = *(RenderItemData.DecalColor);
		DecalRenderData.Opacity = *(RenderItemData.Opacity);
		DecalRenderData.MinFacing = *(RenderItemData.MinFacing);
		DecalRenderData.MaxFacing = *(RenderItemData.MaxFacing);

		//Stencil Test 조건 : ReadMask 범위 밖 Bit 는 비교에 의미가 없으므로 Ref 를 ReadMask 로 정규화해 Batch 비교 · DepthStencilState 캐시를 단순하게 함
		DecalRenderData.bStencilTest = (RenderItemData.bStencilTest != nullptr) && *(RenderItemData.bStencilTest);
		if (DecalRenderData.bStencilTest)
		{
			DecalRenderData.StencilReadMask = *(RenderItemData.StencilReadMask);
			DecalRenderData.StencilRef = *(RenderItemData.StencilRef) & DecalRenderData.StencilReadMask;
		}
		else
		{
			DecalRenderData.StencilReadMask = 0xFF;
			DecalRenderData.StencilRef = 0;
		}

		DecalRenderData.VertexShaderPath = *(DecalMaterial->GetVertexShader());
		DecalRenderData.PixelShaderPath = *(DecalMaterial->GetPixelShader());
		DecalRenderData.VertexConstBuffer = *(DecalMaterial->GetVertexConstantBufferRenderData());
		DecalRenderData.PixelConstBuffer = *(DecalMaterial->GetPixelConstantBufferRenderData());
		DecalRenderData.Resources = DecalMaterial->GetReflectionData()->Resources;
		DecalRenderData.Samplers = DecalMaterial->GetReflectionData()->Samplers;

		if (std::vector<FPInstanceBufferData>* DecalInstanceBuffers = DecalMaterial->GetInstanceBuffers()) DecalRenderData.InstanceBuffers = *DecalInstanceBuffers;
		else DecalRenderData.InstanceBuffers.clear();

		DecalRenderData.Material = DecalMaterial;

		//Light / SkyLight 는 Frame 공용 데이터를 DecalRenderPass 가 바인딩
	}
}

void Renderer::CreateGizmoRenderList()
{
	//비어 있지 않다면 비우기
	this->GizmoRenderList.Reset();

	//Gizmo Render List
	FPGizmoRenderProxyList* GizmoRenderList = static_cast<FPGizmoRenderProxyList*>(FPGameInstance::Get().GetGizmoRenderList());
	auto& RenderList = GizmoRenderList->GetRenderList();

	for (const auto& RenderItemDataPtr : RenderList)
	{
		const GizmoRenderProxy& RenderItemData = *RenderItemDataPtr;

		//활성화된 객체가 아니라면 넘어감
		if (!(*(RenderItemData.Active)))
		{
			continue;
		}

		RenderingData::GizmoRenderItem& GizmoRenderData = this->GizmoRenderList.Acquire();
		GizmoRenderData.Priority = *(RenderItemData.Priority);
		GizmoRenderData.MeshPath = *(RenderItemData.MeshPath);
		GizmoRenderData.Location = *(RenderItemData.Location);
		GizmoRenderData.Rotation = *(RenderItemData.Rotation);
		GizmoRenderData.Scale = *(RenderItemData.Scale);
		GizmoRenderData.VertexShaderPath = *(RenderItemData.VertexShaderPath);
		GizmoRenderData.PixelShaderPath = *(RenderItemData.PixelShaderPath);

		if (RenderItemData.VertexConstBuffer != nullptr) GizmoRenderData.VertexConstBuffer = *(RenderItemData.VertexConstBuffer);
		else { GizmoRenderData.VertexConstBuffer.Buffer.clear(); GizmoRenderData.VertexConstBuffer.ConstantBuffers.clear(); }
		if (RenderItemData.PixelConstBuffer != nullptr) GizmoRenderData.PixelConstBuffer = *(RenderItemData.PixelConstBuffer);
		else { GizmoRenderData.PixelConstBuffer.Buffer.clear(); GizmoRenderData.PixelConstBuffer.ConstantBuffers.clear(); }
	}

	std::sort(this->GizmoRenderList.begin(), this->GizmoRenderList.end(), RenderingData::GizmoRenderItemCompare{});

}

void Renderer::CreateUIRenderList()
{
	//비어 있지 않다면 비우기
	UIRenderList.Reset();

	//Text Render List
	FPTextRenderProxyList* TextRenderList = static_cast<FPTextRenderProxyList*>(FPGameInstance::Get().GetTextRenderList());
	auto& RenderList = TextRenderList->GetRenderList();

	for (const auto& UIItemPtr : RenderList)
	{
		const UIContextProxy& UIItem = *UIItemPtr;

		//활성 상태가 아니라면 넘어감
		if (!(*(*(UIItem.active))))
		{
			continue;
		}

		RenderingData::UIContextItem& UIRenderingData = UIRenderList.Acquire();
		UIRenderingData.active = true;
		UIRenderingData.Priority = *(UIItem.Priority);
		UIRenderingData.x = *(UIItem.x);
		UIRenderingData.y = *(UIItem.y);
		UIRenderingData.color = *(UIItem.color);
		UIRenderingData.msg = *(UIItem.msg);
		UIRenderingData.FontName = *(UIItem.FontName);
		UIRenderingData.FontScale = *(UIItem.FontScale);

	}
}

void Renderer::CreateLightRenderList()
{
	this->LightRenderList.Reset();

	FPLightRenderProxyList* LightRenderList = static_cast<FPLightRenderProxyList*>(FPGameInstance::Get().GetLightRenderList());
	auto& RenderList = LightRenderList->GetRenderList();

	for (const auto& LightItemPtr : RenderList)
	{
		const FPLightRenderProxy& LightItem = *LightItemPtr;

		//활성 상태가 아니라면 넘어감
		if (!*(LightItem.Active))
		{
			continue;
		}

		RenderingData::LightRenderItem& LightRenderingData = this->LightRenderList.Acquire();
		LightRenderingData.LightType = *(LightItem.LightType);
		LightRenderingData.Direction = *(LightItem.Direction);
		LightRenderingData.Range = *(LightItem.Range);
		LightRenderingData.Strength = *(LightItem.Strength);
		LightRenderingData.Diffuse = *(LightItem.Diffuse);
		LightRenderingData.Ambient = *(LightItem.Ambient);
		LightRenderingData.Specular = *(LightItem.Specular);
		LightRenderingData.Attenuation = *(LightItem.Attenuation);
		LightRenderingData.LightColor = *(LightItem.LightColor);

		LightRenderingData.Location = *(LightItem.Location);
		LightRenderingData.Rotation = *(LightItem.Rotation);
		LightRenderingData.Scale = *(LightItem.Scale);
	}


}

void Renderer::CreateSkyLightRenderList()
{
	FPSkyLightList.Reset();

	FPSkyLightRenderProxyList* SkyLightRenderList = static_cast<FPSkyLightRenderProxyList*>(FPGameInstance::Get().GetSkyLightRenderList());
	auto& RenderList = SkyLightRenderList->GetRenderList();

	for (const auto& SkyLightItemPtr : RenderList)
	{
		const FPSkyLightRenderProxy& SkyLightItem = *SkyLightItemPtr;

		//활성 상태가 아니라면 넘어감
		if (!*(SkyLightItem.Active))
		{
			continue;
		}

		RenderingData::FPSkyLightRenderItem& SkyLightRenderingData = FPSkyLightList.Acquire();
		SkyLightRenderingData.SkyLightDataItem.LightColor = *(SkyLightItem.LightColor);
		SkyLightRenderingData.SkyLightDataItem.LightIntensity = *(SkyLightItem.LightIntensity);
		SkyLightRenderingData.SphereMap = *(SkyLightItem.SphereMap);
		SkyLightRenderingData.IrradianceMap = *(SkyLightItem.IrradianceMap);
		SkyLightRenderingData.PrefilteredMap = *(SkyLightItem.PrefilteredMap);
	}
}

//Frame 공용 Lighting 데이터(Light 블록 + SkyLight)를 한 번 만든다. CreateLightRenderList / CreateSkyLightRenderList 가 끝난 뒤 Frame 당 1회 호출
//(예전에는 Mesh · Ocean · Decal RenderItem 마다 같은 내용을 만들어 PixelConstBuffer 에 복사했음)
void Renderer::UpdateGlobalLightingData()
{
	const int MaxLight = 64;
	const int LightLoopSize = (std::min)(MaxLight, static_cast<int>(LightRenderList.GetValidCount()));

	GlobalLightData = RenderingData::LightItem{};
	GlobalLightData.LightCnt = LightLoopSize;

	for (int LightIndex = 0; LightIndex < LightLoopSize; ++LightIndex)
	{
		const RenderingData::LightRenderItem& Source = LightRenderList[LightIndex];
		RenderingData::LightDataItem LightData;

		LightData.LightType = Source.LightType;
		LightData.LightPosition = Source.Location.Matrix.r[3];

		FPVector4 LightDir = { Source.Direction.x, Source.Direction.y, Source.Direction.z, 0.0f };
		LightData.Direction = -(LightDir.Normalize());		//Local 로 변환

		LightData.Range = Source.Range;
		LightData.Strength = Source.Strength;
		LightData.Diffuse = Source.Diffuse;
		LightData.Ambient = Source.Ambient;
		LightData.Specular = Source.Specular;
		LightData.Attenuation = Source.Attenuation;
		LightData.LightColor = Source.LightColor;

		GlobalLightData.Light[LightIndex] = LightData;
	}

	GlobalSkyLightData = RenderingData::FPSkyLightDataItem{};
	if (!FPSkyLightList.IsEmpty())
	{
		GlobalSkyLightData = FPSkyLightList[0].SkyLightDataItem;
	}
}

//Frame 공용 Light(b2) · SkyLight(b1) ConstantBuffer 를 Pixel Shader 에 바인딩. 데이터 갱신과 바인딩을 분리해, 다른 Pass 가 같은 Slot 을 썼더라도 필요한 Pass 에서 다시 호출하면 됨
void Renderer::BindGlobalLightingResources()
{
	Device.UpdatePixelShaderSubresource(2, reinterpret_cast<const uint8_t*>(&GlobalLightData), 0, sizeof(RenderingData::LightItem));
	Device.UpdatePixelShaderSubresource(1, reinterpret_cast<const uint8_t*>(&GlobalSkyLightData), 0, sizeof(RenderingData::FPSkyLightDataItem));
}

//Frame 공용 IBL Resource 바인딩 : EnvironmentMap(t127) · IrradianceMap(t126) · PrefilteredMap(t125) · BRDF LUT(t124) · IBL Sampler(s15) · BRDF LUT Sampler(s14)
//(Mesh Draw 마다 반복하던 Resource 탐색과 Binding 을 Pass 단위로 이동)
void Renderer::BindGlobalIBLResources(FPAssetManager* AssetManager)
{
	//SkyLight 환경맵 텍스처/샘플러 고정 바인딩 (EnvTex : t127, EnvSampler : s15)
	void* EnvTextureData = nullptr;
	if (!FPSkyLightList.IsEmpty() && AssetManager->HasTextureData(FPSkyLightList[0].SphereMap))
	{
		EnvTextureData = AssetManager->GetTextureData(FPSkyLightList[0].SphereMap).ShaderResourceView;
	}
	Device.PSSetShaderResources(127, 1, EnvTextureData);
	Device.PSSetSamplers(15, 1, AssetManager->GetSamplerStateData(FPDefaultAssetName::SamplerState_TriLinearSphereMap).SamplerStateData);

	//IBL IrradianceMap(t126) / PrefilteredMap(t125) : SphereMap으로부터 구워낸 결과, 없으면(아직 안 구움) null 바인딩
	void* IrradianceTextureData = nullptr;
	void* PrefilteredTextureData = nullptr;
	if (!FPSkyLightList.IsEmpty())
	{
		if (AssetManager->HasRenderTargetData(FPSkyLightList[0].IrradianceMap))
		{
			IrradianceTextureData = AssetManager->GetRenderTargetData(FPSkyLightList[0].IrradianceMap).ShaderResourceView;
		}
		if (AssetManager->HasMipChainRenderTargetData(FPSkyLightList[0].PrefilteredMap))
		{
			PrefilteredTextureData = AssetManager->GetMipChainRenderTargetData(FPSkyLightList[0].PrefilteredMap).ShaderResourceView;
		}
	}
	Device.PSSetShaderResources(126, 1, IrradianceTextureData);
	Device.PSSetShaderResources(125, 1, PrefilteredTextureData);

	//IBL BRDF_LUT(t124) : 엔진 초기화 시점에 한 번만 구워진 공용 자원
	void* BRDFLUTTextureData = nullptr;
	if (AssetManager->HasRenderTargetData(FPDefaultAssetName::RenderTarget_BRDFLUT))
	{
		BRDFLUTTextureData = AssetManager->GetRenderTargetData(FPDefaultAssetName::RenderTarget_BRDFLUT).ShaderResourceView;
	}
	Device.PSSetShaderResources(124, 1, BRDFLUTTextureData);
	Device.PSSetSamplers(14, 1, AssetManager->GetSamplerStateData(FPDefaultAssetName::SamplerState_TriLinearClamp).SamplerStateData);

}

void Renderer::CreateCascadeShadowRenderList()
{
	CascadeShadowList.Reset();

	FPCascadeShadowRenderProxyList* CascadeShadowRenderList = static_cast<FPCascadeShadowRenderProxyList*>(FPGameInstance::Get().GetCascadeShadowRenderList());
	auto& RenderList = CascadeShadowRenderList->GetRenderList();

	for (const auto& CascadeShadowItemPtr : RenderList)
	{
		const FPCascadeShadowRenderProxy& CascadeShadowItem = *CascadeShadowItemPtr;

		//그림자를 그리지 않는다면 넘어감
		if (!*(CascadeShadowItem.CastShadow))
		{
			continue;
		}

		RenderingData::FPCascadeShadowRenderItem& CascadeShadowRenderingData = CascadeShadowList.Acquire();
		CascadeShadowRenderingData.CastShadow = *(CascadeShadowItem.CastShadow);
		CascadeShadowRenderingData.Direction = *(CascadeShadowItem.Direction);
		CascadeShadowRenderingData.CascadeCount = *(CascadeShadowItem.CascadeCount);
		CascadeShadowRenderingData.ShadowResolution = *(CascadeShadowItem.ShadowResolution);
		CascadeShadowRenderingData.DynamicShadowDistance = *(CascadeShadowItem.DynamicShadowDistance);
		CascadeShadowRenderingData.CascadeSplitLambda = *(CascadeShadowItem.CascadeSplitLambda);
		CascadeShadowRenderingData.CascadeTransitionFraction = *(CascadeShadowItem.CascadeTransitionFraction);
		CascadeShadowRenderingData.ShadowDistanceFadeoutFraction = *(CascadeShadowItem.ShadowDistanceFadeoutFraction);
		CascadeShadowRenderingData.ShadowBias = *(CascadeShadowItem.ShadowBias);
		CascadeShadowRenderingData.ShadowSlopeBias = *(CascadeShadowItem.ShadowSlopeBias);
		CascadeShadowRenderingData.DistanceMargin = *(CascadeShadowItem.DistanceMargin);
		CascadeShadowRenderingData.CascadeShadowMapName = *(CascadeShadowItem.CascadeShadowMapName);
	}
}

//카메라 Near/Far, Light의 CascadeCount/DynamicShadowDistance/CascadeSplitLambda로 Cascade별 Near/Far 계산
//TODO: 각 카메라가 사용되기 전에 호출될 예정 (현재는 호출하지 않음)
void Renderer::CalculateCascadeNearFar(float CameraNear, float CameraFar, unsigned int CascadeCount, float DynamicShadowDistance, float CascadeSplitLambda, std::vector<RenderingData::FPCascadeNearFar>& OutList)
{
	OutList.clear();

	if (CascadeCount == 0)
	{
		return;
	}

	//DynamicShadowDistance로 그림자 적용 거리를 제한
	float EffectiveFar = (CameraFar < DynamicShadowDistance) ? CameraFar : DynamicShadowDistance;
	if (EffectiveFar <= CameraNear)
	{
		EffectiveFar = CameraNear + 0.01f;
	}

	float PrevFar = CameraNear;

	for (unsigned int i = 0; i < CascadeCount; i++)
	{
		float Ratio = static_cast<float>(i + 1) / static_cast<float>(CascadeCount);

		//Uniform Split
		float UniformSplit = CameraNear + (EffectiveFar - CameraNear) * Ratio;

		//Logarithmic Split
		float LogSplit = CameraNear * std::pow(EffectiveFar / CameraNear, Ratio);

		//CascadeSplitLambda로 Uniform/Log 보간
		float Split = (CascadeSplitLambda * LogSplit) + ((1.0f - CascadeSplitLambda) * UniformSplit);

		RenderingData::FPCascadeNearFar CascadeNearFarData;
		CascadeNearFarData.Near = PrevFar;
		CascadeNearFarData.Far = Split;

		OutList.push_back(CascadeNearFarData);

		PrevFar = Split;
	}
}

//매 카메라 사용 시(카메라별로) CalculateCascadeNearFar() 이후 호출되어야 함
void Renderer::CalculateFrustumCascade(const RenderingData::CameraItem& CamItem, const std::vector<RenderingData::FPCascadeNearFar>& CascadeNearFarList, FPReusableRenderList<RenderingData::FPCascadeFrustum>& OutList)
{
	OutList.Reset();

	//NDC 공간의 단위 큐브 8개 정점 (LH, Depth 0~1)
	static std::vector<FPVector3> NDCVertex =
	{
		FPVector3(-1.0f,  1.0f, 0.0f),
		FPVector3( 1.0f,  1.0f, 0.0f),
		FPVector3( 1.0f, -1.0f, 0.0f),
		FPVector3(-1.0f, -1.0f, 0.0f),
		FPVector3(-1.0f,  1.0f, 1.0f),
		FPVector3( 1.0f,  1.0f, 1.0f),
		FPVector3( 1.0f, -1.0f, 1.0f),
		FPVector3(-1.0f, -1.0f, 1.0f),
	};

	for (const RenderingData::FPCascadeNearFar& CascadeNearFar : CascadeNearFarList)
	{
		//카메라 Projection 설정을 바탕으로 Cascade Near/Far의 Projection 생성
		FPMatrix CascadeProjection;

		if (CamItem.ProjectionMode == Perspective)
		{
			CascadeProjection = MatrixPerspectiveFovLH(CamItem.Fov, CamItem.Aspect, CascadeNearFar.Near, CascadeNearFar.Far);
		}
		else
		{
			float HalfWidth = CamItem.OrthoWidth * 0.5f;
			float HalfHeight = HalfWidth / CamItem.Aspect;
			CascadeProjection = MatrixOrthographicOffCenterLH(-HalfWidth, HalfWidth, -HalfHeight, HalfHeight, CascadeNearFar.Near, CascadeNearFar.Far);
		}

		FPMatrix CascadeVP = CamItem.View * CascadeProjection;
		FPMatrix InvCascadeVP = MatrixInverse(CascadeVP);

		//NDC 정점을 월드 공간으로 변환해 Center(중심점) 계산
		FPVector3 Center;
		for (FPVector3& Vertex : NDCVertex)
		{
			Center = Center + TransformCoord(Vertex, InvCascadeVP);
		}
		Center = Center * (1.0f / static_cast<float>(NDCVertex.size()));

		RenderingData::FPCascadeFrustum& CascadeFrustum = OutList.Acquire();
		CascadeFrustum.NDCVertex = NDCVertex;
		CascadeFrustum.Center = Center;
		CascadeFrustum.InvCascadeVP = InvCascadeVP;
	}
}

//하나의 Cascade에 대한 Light View/Projection(LightVP) 계산. Bounding Sphere 기준 고정 크기 직교 투영, Near 확장과 Texel Snapping으로 CSM을 안정화
FPMatrix Renderer::CalculateCascadeLightViewProj(const RenderingData::FPCascadeNearFar& CascadeNearFar, const RenderingData::FPCascadeFrustum& CascadeFrustum, const RenderingData::FPCascadeShadowRenderItem& CascadeShadowItem, float& OutLightDepthRange, FPVector3& OutLightPosition)
{
	FPVector3 Center = CascadeFrustum.Center;

	//1. 중심과 Frustum 정점(월드 공간) 중 가장 긴 거리를 Bounding Sphere 반지름으로 계산, + DistanceMargin
	float Radius = 0.0f;
	for (const FPVector3& NDCCorner : CascadeFrustum.NDCVertex)
	{
		FPVector3 WorldCorner = TransformCoord(NDCCorner, CascadeFrustum.InvCascadeVP);
		float Dist = (WorldCorner - Center).Length();
		Radius = max(Radius, Dist);
	}

	float Distance = Radius + CascadeShadowItem.DistanceMargin;

	FPVector3 LightDirection = CascadeShadowItem.Direction.Normalize();
	FPVector3 UpVector = (std::abs(Dot(LightDirection, FPVector3(0.0f, 1.0f, 0.0f))) > 0.99f) ? FPVector3(0.0f, 0.0f, 1.0f) : FPVector3(0.0f, 1.0f, 0.0f);

	FPVector3 LightPosition = Center - (LightDirection * Distance);
	OutLightPosition = LightPosition;

	FPMatrix LightView = MatrixLookToLH(LightPosition, LightDirection, UpVector);

	//2. X/Y/Z 모두 Bounding Sphere 반지름 기준 고정 직교 투영 범위로 LightProj 계산, Z축 Near 확장
	float Near = 0.0f;
	float Far = Distance + Radius;

	FPMatrix LightProj = MatrixOrthographicOffCenterLH(-Radius, Radius, -Radius, Radius, Near, Far);

	OutLightDepthRange = Far - Near;

	//Texel Snapping : Light View 공간에서 Center를 Shadow Map 텍셀 간격에 맞춰 스냅
	if (CascadeShadowItem.ShadowResolution > 0 && Radius > 0.0f)
	{
		float WorldUnitsPerTexel = (Radius * 2.0f) / static_cast<float>(CascadeShadowItem.ShadowResolution);

		FPVector3 CenterInLightView = TransformCoord(Center, LightView);

		float SnappedX = std::floor(CenterInLightView.x / WorldUnitsPerTexel) * WorldUnitsPerTexel;
		float SnappedY = std::floor(CenterInLightView.y / WorldUnitsPerTexel) * WorldUnitsPerTexel;

		float OffsetX = SnappedX - CenterInLightView.x;
		float OffsetY = SnappedY - CenterInLightView.y;

		LightView = LightView * MatrixTranslation(OffsetX, OffsetY, 0.0f);
	}

	//3. LightVP 반환
	FPMatrix LightVP = LightView * LightProj;

	return LightVP;
}

//Cascade Shadow Map(DepthStencilArray)에 Light 하나당 1회, 모든 Cascade Slice를 Layered Rendering으로 한 번에 Depth-only 렌더링
//(Cascade별 LightViewProj 선택은 DefaultShadowGeometryShader.gsh의 GS Instancing이 담당)
void Renderer::CascadeShadowMapRenderPass(const RenderingData::FPCascadeShadowRenderItem& CascadeShadowItem, const RenderingData::FPShadowCascadeConstBuffer& ShadowCascadeCB, const FPVector3& RepresentativeLightPosition)
{
	if (!Device.IsDeviceReady()) return;		//Device 가 소실되면 이 Pass 를 건너뜀

	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	//해당 Shadow Map 리소스가 없으면 스킵
	if (!AssetManager->HasDepthStencilArrayData(CascadeShadowItem.CascadeShadowMapName)) return;

	FPDepthStencilArrayData& ShadowMapData = AssetManager->GetDepthStencilArrayData(CascadeShadowItem.CascadeShadowMapName);

	//전체 Cascade Slice를 포함하는 DSV를 Bind (Color RT 없음)
	//이 Shadow Map이 이전 Draw에서 PS t123(CascadeShadowMap)로 바인딩돼 있을 수 있어, DSV로 Set하기 전에 먼저 해제 (Depth 리소스의 읽기/쓰기 동시 바인딩 방지)
	Device.PSSetShaderResources(123, 1, nullptr);

	Device.OMSetRenderTargets(0, nullptr, ShadowMapData.ArrayDepthStencilView);
	Device.SetViewPort(0.0f, 0.0f, (float)CascadeShadowItem.ShadowResolution, (float)CascadeShadowItem.ShadowResolution, 0.0f, 1.0f);
	Device.IASetPrimitiveTopology(Topology::TRIANGLELIST);

	//Shadow Draw 자체는 View/Projection을 쓰지 않음 (Cascade별 LightViewProj는 GS에서 적용)
	//SortMeshIndexForShadow의 거리 정렬(Early-Z 최적화용)에만 쓰이므로, 대표 위치(가장 가까운 Cascade 기준)만 전달
	RenderingData::CameraItem ShadowCamItem;
	ShadowCamItem.Location = MatrtixTranslation(RepresentativeLightPosition);

	CascadeShadowMapMeshRenderPass(ShadowCamItem, ShadowCascadeCB, AssetManager);
}

//일단 Opaque/Masked/Translucent 구분 없이 bCastShadow인 Mesh 전부 Depth만 기록 (PixelShader 비활성화)
//CascadeCount에 맞는 Geometry Shader Variant 하나로 모든 Cascade Slice를 한 Draw Call에 기록 (Mesh당 Cascade 수만큼 반복 Draw하지 않음)
void Renderer::CascadeShadowMapMeshRenderPass(const RenderingData::CameraItem& ShadowCamItem, const RenderingData::FPShadowCascadeConstBuffer& ShadowCascadeCB, FPAssetManager* AssetManager)
{
	if (!Device.IsDeviceReady()) return;		//Device 가 소실되면 이 Pass 를 건너뜀

	Device.SetCurrentRenderPass(FPRenderPassName::CascadeShadowMapMeshRenderPass);

	//상수 버퍼 14개씩 Set (이전 RenderPass에서 사용하던 값이 그대로 남아있을 수 있으므로 매번 재설정. Pixel Shader는 사용하지 않아 제외)
	for (int i = 0; i < 14; ++i)
	{
		Device.VSSetConstantBuffers(i, 1);
		Device.GSSetConstantBuffers(i, 1);
	}

	//Asset Name은 고정 규칙(Prefix + CascadeCount)으로 결정됨 (DefaultShadowCascadeGS1~8)
	std::string ShadowGeometryShaderName = FPDefaultAssetName::GeometryShader_ShadowCascadePrefix + std::to_string(ShadowCascadeCB.CascadeCount);

	for (const FPReusableRenderList<RenderingData::MeshRenderItem>* RenderList : { &OpaqueRenderList, &MaskedRenderList, &TranslucentRenderList })
	{
		//Shadow : 광원 기준 가시성(bCastShadow) 및 렌더링 상태
		SortMeshIndexForShadow(*RenderList, ShadowCamItem, ShadowIndexScratch);

		//같은 Mesh(NodeName · TwoSided) 를 한 Group 으로 모아 GPU Instancing 으로 그림 (Group 순서는 광원 기준 가장 가까운 항목 순서 = Early-Z 유지)
		//Shadow Pass 는 Material / Texture 를 쓰지 않으므로 NodeName 과 TwoSided 만 비교
		ResetBatchGroups(ShadowIndexScratch.size());
		const size_t TableMask = BatchGroupTableScratch.size() - 1;

		for (size_t Index : ShadowIndexScratch)
		{
			const RenderingData::MeshRenderItem& Item = (*RenderList)[Index];
			const size_t Hash = std::hash<std::string>()(Item.NodeName) ^ (Item.TwoSided ? 0x9E3779B9u : 0u);

			size_t Slot = Hash & TableMask;
			MeshBatchGroup* Found = nullptr;
			while (BatchGroupTableScratch[Slot] != 0)
			{
				MeshBatchGroup& Group = BatchGroupScratch[BatchGroupTableScratch[Slot] - 1];
				const RenderingData::MeshRenderItem& First = (*RenderList)[Group.Items[0]];
				if (Group.Hash == Hash && First.TwoSided == Item.TwoSided && First.NodeName == Item.NodeName)
				{
					Found = &Group;
					break;
				}
				Slot = (Slot + 1) & TableMask;
			}

			if (Found == nullptr)
			{
				Found = &BatchGroupScratch.Acquire();
				Found->Items.clear();
				Found->Hash = Hash;
				BatchGroupTableScratch[Slot] = BatchGroupScratch.GetValidCount();
			}
			Found->Items.push_back(Index);
		}

		for (const MeshBatchGroup& Group : BatchGroupScratch)
		{
			for (size_t Start = 0; Start < Group.Items.size(); Start += MaxMeshInstanceCount)
			{
				const size_t Count = (std::min)(MaxMeshInstanceCount, Group.Items.size() - Start);
				DrawShadowMeshBatch(*RenderList, Group.Items.data() + Start, Count, ShadowGeometryShaderName, ShadowCascadeCB, AssetManager);
			}
		}
	}
}

//Group 목록과 Hash 조회표를 비움 (조회표 크기 : 항목 수의 2배 이상인 2의 거듭제곱)
void Renderer::ResetBatchGroups(size_t ItemCount)
{
	size_t TableSize = 16;
	while (TableSize < ItemCount * 2) TableSize *= 2;

	BatchGroupTableScratch.assign(TableSize, 0);
	BatchGroupScratch.Reset();
}

//RenderList 전체 항목의 Index 배열(0 ~ Count-1)
static void MakeMeshIndexRange(size_t Count, std::vector<size_t>& OutIndices)
{
	OutIndices.resize(Count);
	for (size_t i = 0; i < Count; ++i) OutIndices[i] = i;
}

//HiddenActors 소유 Mesh 를 제외한 Index 배열 (Planar Reflection / Scene Capture 에서 숨길 Actor 처리). Indices 와 OutIndices 는 서로 다른 Buffer 여야 함
static void FilterMeshIndexByHiddenActors(const FPReusableRenderList<RenderingData::MeshRenderItem>& RenderList, const std::vector<size_t>& Indices, const std::vector<std::string>& HiddenActors, std::vector<size_t>& OutIndices)
{
	assert(&Indices != &OutIndices);

	OutIndices.clear();
	for (size_t Index : Indices)
	{
		if (!RenderList[Index].bVisibleInCaptures) continue;
		if (std::find(HiddenActors.begin(), HiddenActors.end(), RenderList[Index].ActorName) != HiddenActors.end()) continue;
		OutIndices.push_back(Index);
	}
}

//Cascade Shadow Map 전용 Draw 함수 (Layered Rendering)
//일반 Mesh Draw(DrawMeshRenderItem)와 달리 View/Projection 연산이 없고(LightViewProj는 Geometry Shader에서 Cascade별로 적용),
//Position Vertex Buffer만 사용하며, Material/Light/IBL/CascadeShadowMap SRV 등은 전혀 Binding하지 않는다 (Pixel Shader 자체가 없음)
void Renderer::DrawShadowMeshRenderItem(const RenderingData::MeshRenderItem& RenderItem, const std::string& ShadowGeometryShaderName, const RenderingData::FPShadowCascadeConstBuffer& ShadowCascadeItem, FPAssetManager* AssetManager, const std::vector<DirectX::XMMATRIX>* InstanceWorlds)
{
	//World Matrix 는 항상 StructuredBuffer(ShadowWorldBuffer, t120)로 전달하고 항상 DrawIndexedInstanced 로 그림 : InstanceWorlds 가 있으면 같은 Mesh 의 Instance 들을 한 번에,
	//nullptr 이면 이 Mesh 하나(Instance 1개)의 World Matrix 만 담아 그림
	const bool bInstanced = (InstanceWorlds != nullptr && !InstanceWorlds->empty());

	//렌더링 모드 전환 (TwoSided 여부에 따른 Cull만 반영. Shadow Pass는 Color Target이 없어 Blend가 필요 없음)
	SetRasterizerState(AssetManager, true, !(RenderItem.TwoSided), false);

	FPDepthStencilStateData& DepthStencilStateData = AssetManager->GetDepthStencilStateData(ZEnable ? FPDefaultAssetName::DepthStencilState_DepthOn : FPDefaultAssetName::DepthStencilState_DepthOff);
	Device.OMSetDepthStencilState(DepthStencilStateData.DepthStencilData, 0);

	//Shadow 전용 Vertex/Geometry Shader Bind (Pixel Shader는 사용하지 않음)
	std::tuple<void*, void*, void*> ShadowVertexShaderData = AssetManager->GetVertexShader(FPDefaultAssetName::VertexShader_DefaultShadow);
	Device.IASetInputLayout(std::get<2>(ShadowVertexShaderData));
	Device.VSSetShader(std::get<0>(ShadowVertexShaderData));

	std::pair<void*, void*> ShadowGeometryShaderData = AssetManager->GetGeometryShader(ShadowGeometryShaderName);
	Device.GSSetShader(ShadowGeometryShaderData.first);

	Device.PSSetShader(nullptr);

	//World Matrix : VS t120 (ShadowWorldBuffer). 일반 Draw 는 이 Mesh 하나의 World Matrix 만 담은 1개짜리 Buffer 를 씀
	DirectX::XMMATRIX SingleWorld = ((RenderItem.Scale) * (RenderItem.Rotation) * (RenderItem.Location)).Matrix;
	const void* WorldData = bInstanced ? (const void*)InstanceWorlds->data() : (const void*)&SingleWorld;
	const unsigned int WorldCount = bInstanced ? (unsigned int)InstanceWorlds->size() : 1u;
	AssetManager->MakeStructuredBuffer(FPDefaultAssetName::StructuredBuffer_ShadowWorld, (void*)WorldData, (unsigned int)sizeof(DirectX::XMMATRIX), WorldCount);
	Device.VSSetShaderResources(FPShaderSlot::SB_MeshMVP, 1, AssetManager->GetStructuredBufferData(FPDefaultAssetName::StructuredBuffer_ShadowWorld).ShaderResourceView);

	//Cascade(LightViewProj 배열) : GS b0 (Binding 자체는 CascadeShadowMapMeshRenderPass 진입 시 이미 Set됨, 여기서는 내용만 갱신)
	Device.UpdateGeometryShaderConstantBuffer(0, reinterpret_cast<const uint8_t*>(&ShadowCascadeItem), 0, sizeof(RenderingData::FPShadowCascadeConstBuffer));

	//일반 Mesh와 달리 Position Vertex Buffer만 사용 (Normal/Color/UV/Tangent는 Bind하지 않음)
	FPVertexBufferData PositionVB = AssetManager->GetPositionVertexBuffer(RenderItem.NodeName);
	FPIndexBufferData IndexB = AssetManager->GetIndexBuffer(RenderItem.NodeName);

	Device.IASetVertexBuffers(0, 1, PositionVB.VertexBuffer, &(PositionVB.Stride), &(PositionVB.Offset));
	Device.IASetIndexBuffers(IndexB.IndexBuffer, IndexB.Offset);

	//StructuredBuffer 는 용량을 재사용하고 내용만 갱신하며, Instancing Draw 에는 실제 Instance 수를 전달
	Device.DrawIndexedInstanced(IndexB.Index_Cnt, WorldCount, 0, 0, 0);

	//이후 Draw 에 남지 않도록 해제
	Device.VSSetShaderResources(FPShaderSlot::SB_MeshMVP, 1, nullptr);
}

//RenderItem의 Bounding Sphere 중심과 CamItem의 월드 위치 사이의 거리 계산
float Renderer::CalculateDistanceFromCamera(const RenderingData::MeshRenderItem& RenderItem, const RenderingData::CameraItem& CamItem)
{
	FPMatrix WorldMatrix = (RenderItem.Scale) * (RenderItem.Rotation) * (RenderItem.Location);
	FPVector3 WorldBoundsOrigin = TransformCoord(RenderItem.Bounds.Origin, WorldMatrix);

	DirectX::XMVECTOR CamPositionVec = CamItem.Location.Matrix.r[3];
	FPVector3 CamPosition = CamPositionVec;

	return (WorldBoundsOrigin - CamPosition).Length();
}

//PreDepth(Front to Back) / Translucent(Back to Front) : Indices 항목만 CamItem 기준 깊이로 정렬한 Index 배열
//Frustum Culling 을 통과한 Index 만 넘기면 제외된 Mesh 의 거리 계산은 하지 않음 (Culling 이 꺼져 있으면 RenderList 전체를 넘겨 기존과 같은 정렬)
void Renderer::SortMeshIndexByDepth(const FPReusableRenderList<RenderingData::MeshRenderItem>& RenderList, const std::vector<size_t>& Indices, const RenderingData::CameraItem& CamItem, bool bFrontToBack, std::vector<size_t>& OutIndices)
{
	OutIndices = Indices;

	//거리는 항목당 한 번만 계산해 두고 비교에 사용 (Comparator 안에서 매번 계산하면 O(N log N) 번 행렬 연산이 반복됨)
	DistanceScratch.assign(RenderList.GetValidCount(), 0.0f);
	for (size_t Index : OutIndices) DistanceScratch[Index] = CalculateDistanceFromCamera(RenderList[Index], CamItem);

	std::sort(OutIndices.begin(), OutIndices.end(), [this, bFrontToBack](size_t Left, size_t Right)
	{
		return bFrontToBack ? (DistanceScratch[Left] < DistanceScratch[Right]) : (DistanceScratch[Left] > DistanceScratch[Right]);
	});
}

//CamItem 의 Culling 설정으로 Culling Frustum 을 계산 (View · Projection · 설정이 모두 정해진 뒤에 호출). Culling 이 꺼져 있으면 유효하지 않은 Frustum 을 저장해 검사를 생략하게 함
void Renderer::UpdateCameraFrustum(RenderingData::CameraItem& CamItem)
{
	++FrustumCullingStats.ViewCount;

	if (!CamItem.FrustumCullingSettings.bEnabled)
	{
		CamItem.Frustum = FPFrustum();
		return;
	}

	CamItem.Frustum = CalculateFrustum(CamItem.View, CamItem.Projection, CamItem.FrustumCullingSettings.PaddingRatio, CamItem.FrustumCullingSettings.DepthPadding);
}

//Frustum 안에 있는 (또는 Culling 대상이 아닌) 항목의 Index 를 RenderList 순서대로 반환. Batching · 깊이 정렬 · MVP / Instance 데이터 수집은 이 Index 만 대상으로 하므로 제외된 Mesh 는 어떤 연산도 하지 않음
void Renderer::MakeVisibleMeshIndices(const FPReusableRenderList<RenderingData::MeshRenderItem>& RenderList, const RenderingData::CameraItem& CamItem, std::vector<size_t>& OutIndices)
{
	const size_t ItemCount = RenderList.GetValidCount();

	OutIndices.clear();
	OutIndices.reserve(ItemCount);

	FrustumCullingStats.TotalMeshCount += (unsigned int)ItemCount;

	//Culling 이 꺼져 있거나 Frustum 이 유효하지 않으면 전체 (잘못된 Frustum 으로 Mesh 가 사라지지 않게)
	if (!CamItem.FrustumCullingSettings.bEnabled || !CamItem.Frustum.bValid)
	{
		for (size_t i = 0; i < ItemCount; ++i) OutIndices.push_back(i);

		FrustumCullingStats.ExcludedMeshCount += (unsigned int)ItemCount;
		FrustumCullingStats.VisibleMeshCount += (unsigned int)OutIndices.size();
		return;
	}

	for (size_t i = 0; i < ItemCount; ++i)
	{
		const RenderingData::MeshRenderItem& Item = RenderList[i];

		//SkyBox · Culling 제외 Mesh 는 검사 없이 그림
		if (!Item.bFrustumCullable)
		{
			OutIndices.push_back(i);
			++FrustumCullingStats.ExcludedMeshCount;
			continue;
		}

		++FrustumCullingStats.TestedMeshCount;
		if (!IsBoundsVisible(Item.WorldBounds, CamItem.Frustum))
		{
			++FrustumCullingStats.CulledMeshCount;
			continue;
		}

		OutIndices.push_back(i);
	}

	FrustumCullingStats.VisibleMeshCount += (unsigned int)OutIndices.size();
}

void Renderer::MakeVisibleMeshLists(const RenderingData::CameraItem& CamItem, RenderingData::FPVisibleMeshLists& OutLists)
{
	MakeVisibleMeshIndices(OpaqueRenderList, CamItem, OutLists.OpaqueIndices);
	MakeVisibleMeshIndices(MaskedRenderList, CamItem, OutLists.MaskedIndices);
	MakeVisibleMeshIndices(TranslucentRenderList, CamItem, OutLists.TranslucentIndices);
	MakeVisibleMeshIndices(PlanarReflectionOpaqueRenderList, CamItem, OutLists.PlanarOpaqueIndices);
	MakeVisibleMeshIndices(PlanarReflectionMaskedRenderList, CamItem, OutLists.PlanarMaskedIndices);
	MakeVisibleMeshIndices(PlanarReflectionmTranslucentRenderList, CamItem, OutLists.PlanarTranslucentIndices);
}

//CameraList 의 각 View 마다 Visible Mesh 목록을 한 번만 만들어 둠 (Depth PrePass · CustomDepthStencil · MeshRenderPass 가 같은 결과를 재사용)
//CameraList · 원본 RenderList 가 만들어진 뒤 Frame 당 1회만 호출. 목록은 해당 Frame 에서만 유효
void Renderer::CreateCameraVisibleMeshLists()
{
	CameraVisibleMeshLists.Reset();
	FrustumCullingStats = RenderingData::FPFrustumCullingStats();

	//Main Camera View 의 Frustum 은 CreateCamList 에서 이미 계산했으므로 통계의 View 수에 직접 더함 (통계 초기화 이전에 센 값은 사라지기 때문)
	FrustumCullingStats.ViewCount = (unsigned int)CameraList.GetValidCount();

	for (const RenderingData::CameraItem& CamItem : CameraList)
	{
		//View 별 목록도 재사용 슬롯의 내부 Vector 에 직접 기록
		MakeVisibleMeshLists(CamItem, CameraVisibleMeshLists.Acquire());
	}
}

const std::vector<size_t>& Renderer::GetVisibleMeshIndices(const RenderingData::CameraItem& CamItem, EVisibleMeshList ListType)
{
	//CameraList 에 있는 View 면 미리 만든 결과 재사용
	for (size_t i = 0; i < CameraList.GetValidCount() && i < CameraVisibleMeshLists.GetValidCount(); ++i)
	{
		if (&CameraList[i] != &CamItem) continue;

		const RenderingData::FPVisibleMeshLists& Lists = CameraVisibleMeshLists[i];
		switch (ListType)
		{
			case EVisibleMeshList::Opaque:				return Lists.OpaqueIndices;
			case EVisibleMeshList::Masked:				return Lists.MaskedIndices;
			case EVisibleMeshList::Translucent:			return Lists.TranslucentIndices;
			case EVisibleMeshList::PlanarOpaque:		return Lists.PlanarOpaqueIndices;
			case EVisibleMeshList::PlanarMasked:		return Lists.PlanarMaskedIndices;
			case EVisibleMeshList::PlanarTranslucent:	return Lists.PlanarTranslucentIndices;
		}
	}

	//CameraList 에 없는 View (ReflectedCamera · Capture Camera 등) 는 바로 계산
	switch (ListType)
	{
		case EVisibleMeshList::Opaque:				MakeVisibleMeshIndices(OpaqueRenderList, CamItem, VisibleIndexScratch); break;
		case EVisibleMeshList::Masked:				MakeVisibleMeshIndices(MaskedRenderList, CamItem, VisibleIndexScratch); break;
		case EVisibleMeshList::Translucent:			MakeVisibleMeshIndices(TranslucentRenderList, CamItem, VisibleIndexScratch); break;
		case EVisibleMeshList::PlanarOpaque:		MakeVisibleMeshIndices(PlanarReflectionOpaqueRenderList, CamItem, VisibleIndexScratch); break;
		case EVisibleMeshList::PlanarMasked:		MakeVisibleMeshIndices(PlanarReflectionMaskedRenderList, CamItem, VisibleIndexScratch); break;
		case EVisibleMeshList::PlanarTranslucent:	MakeVisibleMeshIndices(PlanarReflectionmTranslucentRenderList, CamItem, VisibleIndexScratch); break;
	}
	return VisibleIndexScratch;
}

//Shadow : 광원 위치를 Cam으로 하여 가시성(bCastShadow)인 항목만 남기고 깊이(Bounding Sphere 중심)로 정렬한 Index 배열
void Renderer::SortMeshIndexForShadow(const FPReusableRenderList<RenderingData::MeshRenderItem>& RenderList, const RenderingData::CameraItem& CamItem, std::vector<size_t>& OutIndices)
{
	OutIndices.clear();

	for (size_t i = 0; i < RenderList.GetValidCount(); ++i)
	{
		if (RenderList[i].bCastShadow) OutIndices.push_back(i);
	}

	DistanceScratch.assign(RenderList.GetValidCount(), 0.0f);
	for (size_t Index : OutIndices) DistanceScratch[Index] = CalculateDistanceFromCamera(RenderList[Index], CamItem);

	std::sort(OutIndices.begin(), OutIndices.end(), [this](size_t Left, size_t Right)
	{
		return DistanceScratch[Left] < DistanceScratch[Right];
	});
}

//UI : 지정된 Priority로 정렬한 Index 배열
void Renderer::SortUIIndexByPriority(const FPReusableRenderList<RenderingData::UIContextItem>& RenderList, std::vector<size_t>& OutIndices)
{
	OutIndices.resize(RenderList.GetValidCount());
	for (size_t i = 0; i < OutIndices.size(); ++i) OutIndices[i] = i;

	std::sort(OutIndices.begin(), OutIndices.end(), [&RenderList](size_t Left, size_t Right)
	{
		return RenderList[Left].Priority < RenderList[Right].Priority;
	});
}

//카메라(또는 그에 대응하는 시점) 사용 시 Cascade별 LightVP를 계산해 CascadeShadowMapRenderPass()로 ShadowMap만 그리고, 계산된 CascadeShadowConstBuffer를 Light별로 반환
void Renderer::UpdateCascadeShadowMaps(const RenderingData::CameraItem& CamItem, std::vector<RenderingData::CascadeShadowConstBuffer>& OutList)
{
	OutList.clear();

	for (RenderingData::FPCascadeShadowRenderItem& CascadeShadowItem : CascadeShadowList)
	{
		CalculateCascadeNearFar(CamItem.Zn, CamItem.Zf, CascadeShadowItem.CascadeCount, CascadeShadowItem.DynamicShadowDistance, CascadeShadowItem.CascadeSplitLambda, CascadeNearFarScratch);
		CalculateFrustumCascade(CamItem, CascadeNearFarScratch, CascadeFrustumScratch);

		RenderingData::CascadeShadowConstBuffer CascadeShadowCB{};
		CascadeShadowCB.CascadeCount = static_cast<unsigned int>(CascadeFrustumScratch.GetValidCount());

		CascadeShadowCB.DynamicShadowDistance = CascadeShadowItem.DynamicShadowDistance;
		CascadeShadowCB.CascadeTransitionFraction = CascadeShadowItem.CascadeTransitionFraction;
		CascadeShadowCB.ShadowDistanceFadeoutFraction = CascadeShadowItem.ShadowDistanceFadeoutFraction;
		CascadeShadowCB.ShadowBias = CascadeShadowItem.ShadowBias;
		CascadeShadowCB.ShadowSlopeBias = CascadeShadowItem.ShadowSlopeBias;
		CascadeShadowCB.CastShadow = CascadeShadowItem.CastShadow ? 1u : 0u;
		//Slope-Scaled Bias 계산용으로 빛 방향을 View Space로 변환해 저장 (DirLight의 mul(mView, Direction)과 동일한 변환)
		CascadeShadowCB.LightDirectionView = FPVector4(DirectX::XMVector3TransformNormal(
			DirectX::XMVectorSet(CascadeShadowItem.Direction.x, CascadeShadowItem.Direction.y, CascadeShadowItem.Direction.z, 0.0f),
			CamItem.View.Matrix));


		//Layered Rendering용 GS Const Buffer : Cascade별 LightViewProj 전체를 먼저 모아둔 뒤 Light당 1회만 Draw
		RenderingData::FPShadowCascadeConstBuffer ShadowCascadeCB{};
		ShadowCascadeCB.CascadeCount = CascadeShadowCB.CascadeCount;
		FPVector3 NearestCascadeLightPosition;

		for (size_t CascadeIndex = 0; CascadeIndex < CascadeFrustumScratch.GetValidCount() && CascadeIndex < RenderingData::Cascade_MAX; ++CascadeIndex)
		{
			float LightDepthRange = 0.0f;
			FPVector3 LightPosition;
			FPMatrix LightVP = CalculateCascadeLightViewProj(CascadeNearFarScratch[CascadeIndex], CascadeFrustumScratch[CascadeIndex], CascadeShadowItem, LightDepthRange, LightPosition);

			if (CascadeIndex == 0) NearestCascadeLightPosition = LightPosition;

			ShadowCascadeCB.LightViewProj[CascadeIndex] = LightVP;

			CascadeShadowCB.mLightViewProj[CascadeIndex] = LightVP;
			CascadeShadowCB.CascadeNear[CascadeIndex].x = CascadeNearFarScratch[CascadeIndex].Near;
			CascadeShadowCB.CascadeFar[CascadeIndex].x = CascadeNearFarScratch[CascadeIndex].Far;
			CascadeShadowCB.CascadeDepthRange[CascadeIndex].x = LightDepthRange;
		}

		//Cascade가 하나도 없으면(CascadeCount == 0) ShadowMap을 그릴 필요가 없음 (기존 Per-Cascade Loop가 비어 그려지지 않던 것과 동일)
		if (!CascadeFrustumScratch.IsEmpty())
		{
			CascadeShadowMapRenderPass(CascadeShadowItem, ShadowCascadeCB, NearestCascadeLightPosition);
		}

		OutList.push_back(CascadeShadowCB);
	}

	//Geometry Shader는 Cascade Shadow Map Rendering 전용. 이 함수가 끝나면 곧바로 Opaque/Masked/Translucent 등
	//일반 Mesh RenderPass가 이어지므로, 거기서도 계속 GS가 Bind된 채로 남아(VS 출력 구조가 ShadowVSOutput과 전혀 다름에도
	//GS에 그대로 흘러들어가) 렌더링이 깨지지 않도록 여기서 반드시 해제
	//(DepthStencilArray 내용 자체의 Clear는 아직 이 Shadow Map을 샘플링해야 할 메인 Pass가 남아있어 ClearCascadeShadowMaps에서 별도로, 더 나중에 수행)
	Device.ResetGeometryShader();
}



//해당 CamItem에 대한 RenderPass가 모두 끝난 뒤 호출. 사용이 끝난 CSM(DepthStencilArray)을 전부 Clear
void Renderer::ClearCascadeShadowMaps()
{
	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	for (RenderingData::FPCascadeShadowRenderItem& CascadeShadowItem : CascadeShadowList)
	{
		if (AssetManager->HasDepthStencilArrayData(CascadeShadowItem.CascadeShadowMapName))
		{
			FPDepthStencilArrayData& ShadowMapData = AssetManager->GetDepthStencilArrayData(CascadeShadowItem.CascadeShadowMapName);
			FPDepthStencilArrayInfo& ShadowMapInfo = AssetManager->GetDepthStencilArrayInfoData(CascadeShadowItem.CascadeShadowMapName);

			//전체 Cascade Slice를 포함하는 ArrayDepthStencilView로 한 번에 Clear (기존엔 Cascade별 DSV를 각각 Clear)
			Device.ClearDepthStencilView(ShadowMapData.ArrayDepthStencilView, ShadowMapInfo.ClearDepth, (UINT8)ShadowMapInfo.ClearStencil);
		}
	}
}

void Renderer::CreateNormalRenderList()
{
	//비어 있지 않다면 비우기
	this->NormalRenderList.Reset();

	//Gizmo Render List
	FPMeshNormalRenderProxyList* NormalRenderList = static_cast<FPMeshNormalRenderProxyList*>(FPGameInstance::Get().GetNormalRenderList());
	auto& RenderList = NormalRenderList->GetRenderList();

	for (const auto& RenderItemDataPtr : RenderList)
	{
		const NormalRenderProxy& RenderItemData = *RenderItemDataPtr;

		//활성화된 객체가 아니라면 넘어감
		if (!(*(RenderItemData.Active)))
		{
			continue;
		}

		//모델링 행렬 계산 : 슬롯을 받기 전에 먼저 검사
		const FPMatrix Location = *(RenderItemData.Location);
		const FPMatrix Rotation = *(RenderItemData.Rotation);
		const FPMatrix Scale = *(RenderItemData.Scale);
		FPMatrix WorldMatrix = ((Scale) * (Rotation) * (Location));

		const DirectX::XMMATRIX World = WorldMatrix.Matrix;
		//역행렬이 존재하는지 확인
		float Determinant = DirectX::XMVectorGetX(DirectX::XMMatrixDeterminant(World));

		if (!std::isfinite(Determinant) || std::abs(Determinant) < 1e-8f)
		{
			// 이 Mesh의 Normal Debug 렌더링 생략
			continue;
		}

		RenderingData::NormalRenderItem& NormalRenderData = this->NormalRenderList.Acquire();
		NormalRenderData.MeshPath = *(RenderItemData.MeshPath);
		NormalRenderData.Location = Location;
		NormalRenderData.Rotation = Rotation;
		NormalRenderData.Scale = Scale;
		NormalRenderData.NormalLength = *(RenderItemData.NormalLength);
		NormalRenderData.VertexShaderPath = *(RenderItemData.VertexShaderPath);
		NormalRenderData.PixelShaderPath = *(RenderItemData.PixelShaderPath);

		//AddConstantBuffer 는 뒤에 덧붙이므로 재사용 슬롯의 이전 내용을 먼저 비움
		NormalRenderData.VertexConstBuffer.Buffer.clear();
		NormalRenderData.VertexConstBuffer.ConstantBuffers.clear();
		NormalRenderData.PixelConstBuffer.Buffer.clear();
		NormalRenderData.PixelConstBuffer.ConstantBuffers.clear();

		RenderingData::NormalDebugItem NormalItem;
		NormalItem.NormalLength = NormalRenderData.NormalLength;
		NormalItem.NormalMatrix = DirectX::XMMatrixTranspose(DirectX::XMMatrixInverse(nullptr, World));

		//VB 설정
		FPConstantBufferRenderDataUtil::AddConstantBuffer(NormalRenderData.VertexConstBuffer, 2, NormalItem);

		//뒷면 노말 : 다음 슬롯을 받으면 앞의 참조가 무효가 될 수 있으므로 Index 로 다시 가져옴
		const size_t FrontIndex = this->NormalRenderList.GetValidCount() - 1;
		RenderingData::NormalRenderItem& BackRenderData = this->NormalRenderList.Acquire();
		BackRenderData = this->NormalRenderList[FrontIndex];

		NormalItem.NormalSign = -1.0f;
		FPConstantBufferRenderDataUtil::UpdateConstantBuffer(BackRenderData.VertexConstBuffer, 0, NormalItem);
	}
}

void Renderer::CreateSceneCaptureList()
{
	this->SceneCaptureList.Reset();

	//Camera List
	FPSceneCaptureRenderProxyList* SceneCaptureList = static_cast<FPSceneCaptureRenderProxyList*>(FPGameInstance::Get().GetSceneCaptureList());
	auto& SceneCapList = SceneCaptureList->GetRenderList();

	for (const auto& SceneCaptureItemPtr : SceneCapList)
	{
		SceneCaptureProxy& SceneCaptureItem = *SceneCaptureItemPtr;

		//CaptureComponent가 활성 상태가 아니라면 넘어감
		if (!(*(SceneCaptureItem.Active))) continue;

		bool CaptureEveryFrame = *(SceneCaptureItem.CaptureEveryFrame);
		bool CaptureThisFrame = *(SceneCaptureItem.CaptureThisFrame);

		//CaptureScene을 호출 한 경우 혹은 매 프레임이 Capture인 경우
		if (CaptureThisFrame)
		{
			//SceneCaptureList에 항목을 만들어 서 추가
			RenderingData::SceneCaptureItem& RenderSceneCaptureItem = this->SceneCaptureList.Acquire();

			RenderSceneCaptureItem.Location = *(SceneCaptureItem.Location);
			RenderSceneCaptureItem.Rotation = *(SceneCaptureItem.Rotation);
			RenderSceneCaptureItem.Scale = *(SceneCaptureItem.Scale);

			RenderSceneCaptureItem.View = *(SceneCaptureItem.View);
			RenderSceneCaptureItem.Projection = *(SceneCaptureItem.Projection);

			RenderSceneCaptureItem.RenderTarget = *(SceneCaptureItem.RenderTarget);
			RenderSceneCaptureItem.DepthStencil = *(SceneCaptureItem.DepthStencil);

			//Hidden Actor 명단을 그대로 복사
			RenderSceneCaptureItem.HiddenActors = *(SceneCaptureItem.HiddenActors);

			RenderSceneCaptureItem.Fov = *(SceneCaptureItem.Fov);
			RenderSceneCaptureItem.Aspect = *(SceneCaptureItem.Aspect);
			RenderSceneCaptureItem.Zn = *(SceneCaptureItem.Zn);
			RenderSceneCaptureItem.Zf = *(SceneCaptureItem.Zf);
			RenderSceneCaptureItem.ProjectionMode = *(SceneCaptureItem.ProjectionMode);
			RenderSceneCaptureItem.OrthoWidth = *(SceneCaptureItem.OrthoWidth);

			RenderSceneCaptureItem.FrustumCullingSettings = (SceneCaptureItem.FrustumCullingSettings != nullptr) ? *(SceneCaptureItem.FrustumCullingSettings) : FPFrustumCullingSettings();
		}

		//CaptureEveryFrame을 따라감  (true면 계속 true, False면 호출시만 Capture 될꺼임)
		*(SceneCaptureItem.CaptureThisFrame) = CaptureEveryFrame;
	}
}

void Renderer::CreatePlanarReflectionList()
{
	this->PlanarReflectionList.Reset();

	FPPlanarReflectionRenderProxyList* PlanarReflectionRenderList = static_cast<FPPlanarReflectionRenderProxyList*>(FPGameInstance::Get().GetPlanarReflectionList());
	auto& PlanarReflectionItemList = PlanarReflectionRenderList->GetRenderList();

	for (const auto& PlanarReflectionItemPtr : PlanarReflectionItemList)
	{
		PlanarReflectionProxy& PlanarReflectionItem = *PlanarReflectionItemPtr;

		if (!(*(PlanarReflectionItem.Active))) continue;

		bool CaptureEveryFrame = *(PlanarReflectionItem.CaptureEveryFrame);
		bool CaptureThisFrame = *(PlanarReflectionItem.CaptureThisFrame);

		if (CaptureThisFrame)
		{
			RenderingData::PlanarReflectionItem& RenderPlanarReflectionItem = this->PlanarReflectionList.Acquire();

			RenderPlanarReflectionItem.Location = *(PlanarReflectionItem.Location);
			RenderPlanarReflectionItem.Rotation = *(PlanarReflectionItem.Rotation);
			RenderPlanarReflectionItem.Scale = *(PlanarReflectionItem.Scale);

			RenderPlanarReflectionItem.RenderTarget = *(PlanarReflectionItem.RenderTarget);
			RenderPlanarReflectionItem.DepthStencil = *(PlanarReflectionItem.DepthStencil);

			RenderPlanarReflectionItem.HiddenActors = *(PlanarReflectionItem.HiddenActors);

			RenderPlanarReflectionItem.Plane = *(PlanarReflectionItem.Plane);
			RenderPlanarReflectionItem.ReflectionMatrix = *(PlanarReflectionItem.ReflectionMatrix);
			RenderPlanarReflectionItem.ReflectionWeight = *(PlanarReflectionItem.ReflectionWeight);
			RenderPlanarReflectionItem.FresnelBias = *(PlanarReflectionItem.FresnelBias);

			RenderPlanarReflectionItem.FrustumCullingSettings = (PlanarReflectionItem.FrustumCullingSettings != nullptr) ? *(PlanarReflectionItem.FrustumCullingSettings) : FPFrustumCullingSettings();
			RenderPlanarReflectionItem.bOverrideSourceCullingSettings = (PlanarReflectionItem.bOverrideSourceCullingSettings != nullptr) && *(PlanarReflectionItem.bOverrideSourceCullingSettings);
		}

		*(PlanarReflectionItem.CaptureThisFrame) = CaptureEveryFrame;
	}
}

void Renderer::PlanarReflectionRenderPass(const RenderingData::CameraItem& CamItem)
{
	if (!Device.IsDeviceReady()) return;		//Device 가 소실되면 이 Pass 를 건너뜀

	if (PlanarReflectionList.IsEmpty()) return;

	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	bool bAnyDrawn = false;
	UsedDepthStencilScratch.clear();

	for (const RenderingData::PlanarReflectionItem& PlanarReflectionItem : PlanarReflectionList)
	{
		if (!AssetManager->HasRenderTargetData(PlanarReflectionItem.RenderTarget)) continue;
		if (!AssetManager->HastDepthStencilData(PlanarReflectionItem.DepthStencil)) continue;

		FPRenderTargetTexture2DInfo& RTInfo = AssetManager->GetRenderTargetTexture2DInfoData(PlanarReflectionItem.RenderTarget);
		FPRenderTargetData& RTData = AssetManager->GetRenderTargetData(PlanarReflectionItem.RenderTarget);
		FPDepthStencilData& DSData = AssetManager->GetDepthStencilData(PlanarReflectionItem.DepthStencil);

		//카메라가 아닌 장면(Scene)을 반사: ReflectedView = ReflectionMatrix * CamItem.View
		RenderingData::CameraItem ReflectedCamera;
		ReflectedCamera.Location = CamItem.Location;
		ReflectedCamera.Rotation = CamItem.Rotation;
		ReflectedCamera.Scale = CamItem.Scale;
		ReflectedCamera.View = PlanarReflectionItem.ReflectionMatrix * CamItem.View;

		//Proj 재계산
		DirectX::XMFLOAT4X4 ProjFloat;
		DirectX::XMStoreFloat4x4(&ProjFloat, CamItem.Projection.Matrix);
		float RTAspect = (float)RTInfo.SizeX / (float)RTInfo.SizeY;
		ProjFloat._11 = ProjFloat._22 / RTAspect;
		ReflectedCamera.Projection = FPMatrix(DirectX::XMLoadFloat4x4(&ProjFloat));
		ReflectedCamera.Fov = CamItem.Fov;
		ReflectedCamera.Aspect = RTAspect;
		ReflectedCamera.Zn = CamItem.Zn;
		ReflectedCamera.Zf = CamItem.Zf;
		ReflectedCamera.ProjectionMode = CamItem.ProjectionMode;
		ReflectedCamera.OrthoWidth = CamItem.OrthoWidth;

		//Frustum Culling 설정 : 기본은 반사를 그리는 원본 View(Camera · SceneCapture)의 설정 상속, Planar Reflection Component 가 따로 정했으면 그 설정
		ReflectedCamera.FrustumCullingSettings = PlanarReflectionItem.bOverrideSourceCullingSettings ? PlanarReflectionItem.FrustumCullingSettings : CamItem.FrustumCullingSettings;

		//반사 View · Projection(RenderTarget Aspect 반영)이 모두 정해진 뒤, 실제 반사 렌더링에 쓰는 ViewProjection 으로 Frustum 계산 (원본 Camera 의 Frustum 을 복사하지 않음)
		UpdateCameraFrustum(ReflectedCamera);

		std::vector<RenderingData::CascadeShadowConstBuffer>& ShadowList = ReflectionShadowListScratch;
		UpdateCascadeShadowMaps(ReflectedCamera, ShadowList);

		//ShadowList가 비어 있어도(그림자를 가진 Light가 하나도 없어도) Opaque/Masked/Translucent/Decal이 정상적으로
		//그려지도록 기본(Shadow 없음) 경로를 보장함 (MeshRenderPass와 동일한 방식)
		if (ShadowList.empty())
		{
			ShadowList.push_back(RenderingData::CascadeShadowConstBuffer());
		}

		//이 RenderTarget의 ReflectionMatrix/Plane을 캐싱 (샘플링하는 forward-reflection Material이 이름으로 조회)
		PlanarReflectionCache[PlanarReflectionItem.RenderTarget] = { PlanarReflectionItem.ReflectionMatrix, PlanarReflectionItem.Plane, PlanarReflectionItem.ReflectionWeight, PlanarReflectionItem.FresnelBias };

		Device.OMSetRenderTargets(1, RTData.RenderTargetView, DSData.DepthStencilView);
		Device.ClearRenderTargetView(RTData.RenderTargetView, (float*)&RTInfo.ClearColor);

		for (int i = 0; i < 14; ++i)
		{
			Device.VSSetConstantBuffers(i, 1);
			Device.PSSetConstantBuffers(i, 1);
		}

		Device.IASetPrimitiveTopology(Topology::TRIANGLELIST);
		Device.SetViewPort(0.0f, 0.0f, (float)RTInfo.SizeX, (float)RTInfo.SizeY, 0.0f, 1.0f);

		//이 Pass의 모든 Draw에서 거울 평면 반대쪽은 클리핑
		RenderingData::ClipPlanarReflectionConstBuffer ClipCB;
		ClipCB.GlobalClipPlane = PlanarReflectionItem.Plane;
		ClipCB.ClipPlaneEnabled = 1;
		Device.UpdateVertexShaderSubresource(13, reinterpret_cast<const uint8_t*>(&ClipCB), 0, sizeof(RenderingData::ClipPlanarReflectionConstBuffer));

		if (!Device.IsDeviceReady()) break;		//도중에 소실되면 남은 단계를 건너뜀
		Device.SetCurrentRenderPass(FPRenderPassName::PlanarReflectionRenderPass);
		{
			MeshDrawParams SkyParams;
			SkyParams.DepthStencilState = FPDefaultAssetName::DepthStencilState_DepthWriteOff;
			SkyParams.bClipPlaneEnabled = true;
			SkyParams.ClipPlane = PlanarReflectionItem.Plane;
			MakeMeshIndexRange(SkyBoxRenderList.GetValidCount(), VisibleIndexScratch);
			FilterMeshIndexByHiddenActors(SkyBoxRenderList, VisibleIndexScratch, PlanarReflectionItem.HiddenActors, FilteredIndexScratch);
			DrawMeshRenderItemBatches(SkyBoxRenderList, FilteredIndexScratch, EMeshBatchMode::Consecutive, ReflectedCamera, AssetManager, SkyParams);
		}

		//ReflectedCamera 기준 Opaque/Masked : Front to Back, Translucent : Back to Front
		//HiddenActors 소유 Mesh 는 제외. Opaque 는 같은 Key 를 한 Group 으로 모아 GPU Instancing(Group 은 ReflectedCamera 기준 Front to Back), Masked/Translucent 는 정렬 순서에서 연속된 같은 Key 만 GPU Instancing
		//HiddenActors · 반사 Frustum Culling 은 Batching · 깊이 정렬 이전에 처리 (제외된 Mesh 는 거리 계산도 하지 않음)
		std::vector<size_t>& OpaqueSortedIndex = ReflectionOpaqueIndexScratch;
		MakeVisibleMeshIndices(OpaqueRenderList, ReflectedCamera, VisibleIndexScratch);
		FilterMeshIndexByHiddenActors(OpaqueRenderList, VisibleIndexScratch, PlanarReflectionItem.HiddenActors, OpaqueSortedIndex);

		std::vector<size_t>& MaskedSortedIndex = ReflectionMaskedIndexScratch;
		MakeVisibleMeshIndices(MaskedRenderList, ReflectedCamera, VisibleIndexScratch);
		FilterMeshIndexByHiddenActors(MaskedRenderList, VisibleIndexScratch, PlanarReflectionItem.HiddenActors, FilteredIndexScratch);
		SortMeshIndexByDepth(MaskedRenderList, FilteredIndexScratch, ReflectedCamera, true, MaskedSortedIndex);

		std::vector<size_t>& TranslucentSortedIndex = ReflectionTranslucentIndexScratch;
		MakeVisibleMeshIndices(TranslucentRenderList, ReflectedCamera, VisibleIndexScratch);
		FilterMeshIndexByHiddenActors(TranslucentRenderList, VisibleIndexScratch, PlanarReflectionItem.HiddenActors, FilteredIndexScratch);
		SortMeshIndexByDepth(TranslucentRenderList, FilteredIndexScratch, ReflectedCamera, false, TranslucentSortedIndex);

		//Reflection View 는 Winding 이 뒤집히므로 bFlipCull, Clip Plane 활성
		MeshDrawParams ReflectionParams;
		ReflectionParams.bFlipCull = true;
		ReflectionParams.bClipPlaneEnabled = true;
		ReflectionParams.ClipPlane = PlanarReflectionItem.Plane;

		//Opaque/Masked : Shadow List 개수만큼 Pass를 반복 수행 (Cascade Shadow를 지는 Light 수만큼 Mesh를 다시 그림)
		for (size_t ShadowIndex = 0; ShadowIndex < ShadowList.size(); ++ShadowIndex)
		{
			const RenderingData::CascadeShadowConstBuffer& ShadowItem = ShadowList[ShadowIndex];

			ReflectionParams.DepthStencilState = FPDefaultAssetName::DepthStencilState_DepthOn;
			ReflectionParams.ShadowItem = &ShadowItem;
			ReflectionParams.ShadowIndex = (unsigned int)ShadowIndex;

			DrawMeshRenderItemBatches(OpaqueRenderList, OpaqueSortedIndex, EMeshBatchMode::Grouped, ReflectedCamera, AssetManager, ReflectionParams);
			DrawMeshRenderItemBatches(MaskedRenderList, MaskedSortedIndex, EMeshBatchMode::Consecutive, ReflectedCamera, AssetManager, ReflectionParams);
		}

		//Decal : 이 Reflection View당 1회만, Masked 이후 Translucent 이전에 Reflection Scene Color에 합성
		//반사로 Winding이 뒤집히므로 bFlipCull=true. Owner Actor가 HiddenActors에 있으면 제외
		DecalRenderPass(ReflectedCamera, AssetManager, RTData, DSData, 0.0f, 0.0f, (float)RTInfo.SizeX, (float)RTInfo.SizeY, true, ShadowList[0], 0, &(PlanarReflectionItem.HiddenActors));

		//Translucent : Shadow List 개수만큼 Pass를 반복 수행, Decal이 합성된 이후에 그려짐
		if (!Device.IsDeviceReady()) break;		//도중에 소실되면 남은 단계를 건너뜀
		Device.SetCurrentRenderPass(FPRenderPassName::PlanarReflectionRenderPass);
		for (size_t ShadowIndex = 0; ShadowIndex < ShadowList.size(); ++ShadowIndex)
		{
			const RenderingData::CascadeShadowConstBuffer& ShadowItem = ShadowList[ShadowIndex];

			ReflectionParams.DepthStencilState = FPDefaultAssetName::DepthStencilState_DepthWriteOff;
			ReflectionParams.ShadowItem = &ShadowItem;
			ReflectionParams.ShadowIndex = (unsigned int)ShadowIndex;

			DrawMeshRenderItemBatches(TranslucentRenderList, TranslucentSortedIndex, EMeshBatchMode::Consecutive, ReflectedCamera, AssetManager, ReflectionParams);
		}

		Device.ResolveRenderTarget(RTInfo.RenderTragetFormat, RTData.Texture, RTData.ResolveTexture);

		ClearCascadeShadowMaps();

		bAnyDrawn = true;
		const std::string& UsedDepthStencil = PlanarReflectionItem.DepthStencil;
		if (std::none_of(UsedDepthStencilScratch.begin(), UsedDepthStencilScratch.end(), [&UsedDepthStencil](const std::string* Name) { return *Name == UsedDepthStencil; }))
		{
			UsedDepthStencilScratch.push_back(&UsedDepthStencil);
		}
	}

	if (!bAnyDrawn) return;

	//이후 Pass에 영향이 없도록 Clip Plane을 다시 비활성화
	RenderingData::ClipPlanarReflectionConstBuffer DisabledClipCB;
	Device.UpdateVertexShaderSubresource(13, reinterpret_cast<const uint8_t*>(&DisabledClipCB), 0, sizeof(RenderingData::ClipPlanarReflectionConstBuffer));

	//이 Pass가 사용한 Depth/Stencil은 다음 사용 전에 깨끗이 지워둠 (다음 카메라/다음 프레임 캡처에 이전 깊이가 남지 않도록)
	for (const std::string* DepthStencilNamePtr : UsedDepthStencilScratch)
	{
		const std::string& DepthStencilName = *DepthStencilNamePtr;
		FPDepthStencilData& UsedDSData = AssetManager->GetDepthStencilData(DepthStencilName);
		FPDepthStencilInfo& UsedDSInfo = AssetManager->HasDepthStencilInfoData(DepthStencilName) ? AssetManager->GetDepthStencilInfoData(DepthStencilName) : AssetManager->GetBuiltInDepthStencilInfoData(DepthStencilName);
		Device.ClearDepthStencilView(UsedDSData.DepthStencilView, UsedDSInfo.ClearDepth, (UINT8)UsedDSInfo.ClearStencil);
	}

	Device.OMSetBlendState(AssetManager->GetBlendStateData(FPDefaultAssetName::BlendState_Default).BlendStateData);
}

HRESULT Renderer::InitializeRenderer(HWND hwnd)
{
	//Device 객체 생성만으로는 Ready 가 아님 : 필수 Resource 를 만든 뒤 ForestPearlEngine 이 Ready 로 바꿈
	Device.SetDeviceState(EGPUDeviceState::RecreatingDevice);

	HRESULT hr = CreateDeviceResources(hwnd);
	if (FAILED(hr)) Device.SetDeviceState(EGPUDeviceState::Failed);

	return hr;
}

//Device 의존 객체 생성 : 최초 초기화(InitializeRenderer)와 Device 복구(RecreateDeviceResources)가 같은 순서를 공유
//단계가 하나라도 실패하면 즉시 돌려줘서, Device 복구 중에는 호출한 쪽이 다음 프레임에 재시도할 수 있게 함
HRESULT Renderer::CreateDeviceResources(HWND hwnd)
{
	HRESULT hr = S_OK;

	hr = Device.SetDisplayMode(hwnd);
	if (FAILED(hr)) { std::cout << "Failed To SetDisplayMode\n"; return hr; }

	hr = Device.CreateFactory();
	if (FAILED(hr)) { std::cout << "Failed To Create DXGI Factory\n"; return hr; }

	hr = Device.CreateHighSpecDevice();
	if (FAILED(hr)) { std::cout << "Failed To Create DXDevice\n"; return hr; }

	hr = Device.CreateSwapChain(hwnd);
	if (FAILED(hr)) { std::cout << "스왑체인 생성 실패\n"; return hr; }

	hr = Device.CreateBackBufferRenderTarget();
	if (FAILED(hr)) { std::cout << "백버퍼 - 렌더타겟 설정 실패\n"; return hr; }

	Device.GetDeviceInfo();

	//Device · SwapChain 생성 완료 : 이제부터는 Resource 생성 단계
	Device.SetDeviceState(EGPUDeviceState::RecreatingResources);

	//Device 복구로 재호출되어도 이전 SpriteBatch가 누수되지 않도록 먼저 해제
	//SpriteFont 는 여기서 만들지 않음 : FPAssetManager 가 Font Asset 으로 만들고 (PreLoad 의 DefaultFont 포함) Device 복구 때도 다시 만듦
	FontRelease();
	FontBatch = Device.CreateSpriteBatch();
	if (FontBatch == nullptr) { std::cout << "SpriteBatch 생성 실패\n"; return E_FAIL; }

	shaderFactory = &ShaderFactory::GetShaderFactory();


	//9232B의 ConstBuffer 생성
	hr = Device.CreateVertexShaderConstBuffer(9232);
	if (FAILED(hr)) { std::cout << "Vertex Shader 상수 버퍼 생성 실패\n"; return hr; }
	hr = Device.CreatePixelShaderConstBuffer(9232);
	if (FAILED(hr)) { std::cout << "Pixel Shader 상수 버퍼 생성 실패\n"; return hr; }

	//Cascade Shadow Map Layered Rendering 전용 Geometry Shader ConstBuffer 생성 (FPShadowCascadeConstBuffer : 528B)
	hr = Device.CreateGeometryShaderConstBuffer(9232);
	if (FAILED(hr)) { std::cout << "Geometry Shader 상수 버퍼 생성 실패\n"; return hr; }

	return hr;
}

//Device 소유 객체 해제 (SpriteBatch는 Device의 Context를 붙잡고 있으므로 Device보다 먼저 해제)
//Asset은 해제하지 않음 : FPAssetManager::ReleaseAllAssetData가 별도로 담당
void Renderer::ReleaseDeviceResources()
{
	FontRelease();
	Device.ReleaseDeviceResources();
}

//Device 소유 객체 재생성 : 상태 전환(Ready)은 Resource 재생성과 검증까지 끝낸 호출한 쪽이 수행
HRESULT Renderer::RecreateDeviceResources(HWND hwnd)
{
	return CreateDeviceResources(hwnd);
}

//Device 복구 뒤에 GPU 결과물에 의존하는 Cache 를 무효화
void Renderer::InvalidateRenderCaches()
{
	//Scene Capture : 매 Frame Capture 가 아니어도 한 번은 다시 Capture
	auto* SceneCaptureProxyList = static_cast<FPSceneCaptureRenderProxyList*>(FPGameInstance::Get().GetSceneCaptureList());
	for (const auto& Proxy : SceneCaptureProxyList->GetRenderList())
	{
		if (Proxy->CaptureThisFrame != nullptr) *(Proxy->CaptureThisFrame) = true;
	}

	//Planar Reflection : Plane · Transform · ReflectionWeight 는 Component 에 남아 있으므로 Capture 결과와 Camera Cache 만 버림
	auto* PlanarProxyList = static_cast<FPPlanarReflectionRenderProxyList*>(FPGameInstance::Get().GetPlanarReflectionList());
	for (const auto& Proxy : PlanarProxyList->GetRenderList())
	{
		if (Proxy->CaptureThisFrame != nullptr) *(Proxy->CaptureThisFrame) = true;
	}

	PlanarReflectionCache.clear();
	InvalidateRenderLists();
	SceneRenderTarget = FPDefaultAssetName::RenderTarget_MeshRenderPass;
}

//SpriteBatch 출력 실패 처리
void Renderer::HandleSpriteBatchFailure(const char* FunctionName)
{
	std::cout << "[Renderer] SpriteBatch 출력 실패 : " << FunctionName << "\n";

	if (Device.GetDXDevice() != nullptr) Device.CheckDeviceResult(Device.GetDXDevice()->GetDeviceRemovedReason(), FunctionName);

	//실패한 SpriteBatch 는 Begin 상태로 남을 수 있으므로 다시 만듦
	FontRelease();
	if (Device.CanUseDevice()) FontBatch = Device.CreateSpriteBatch();
}

void Renderer::SceneCaptureRenderPass()
{
	if (!Device.IsDeviceReady()) return;		//Device 가 소실되면 이 Pass 를 건너뜀

	//BackBuffer RenderTarget / DepthStencil Default Set
	FPDepthStencilData& BackBufferDepthStencilData = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager())->GetDepthStencilData(FPDefaultAssetName::DepthStencil_BackBuffer);
	Device.OMSetBackBufferRenderTargets(1, BackBufferDepthStencilData.DepthStencilView);

	//Constant Buffer Slot 14 Set
	for (int i = 0; i < 14; ++i)
	{
		Device.VSSetConstantBuffers(i, 1);
		Device.PSSetConstantBuffers(i, 1);
	}

	if (SceneCaptureList.IsEmpty()) return;

	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	//Primitive Topology Set
	Device.IASetPrimitiveTopology(Topology::TRIANGLELIST);

	for (const RenderingData::SceneCaptureItem& CaptureItem : SceneCaptureList)
	{
		//이 SceneCaptureItem의 시점(View/Projection)을 CameraItem으로 변환해 Planar Reflection RT를 먼저 갱신
		RenderingData::CameraItem CaptureCamItem;
		CaptureCamItem.Location = CaptureItem.Location;
		CaptureCamItem.Rotation = CaptureItem.Rotation;
		CaptureCamItem.Scale = CaptureItem.Scale;
		CaptureCamItem.View = CaptureItem.View;
		CaptureCamItem.Projection = CaptureItem.Projection;
		CaptureCamItem.Fov = CaptureItem.Fov;
		CaptureCamItem.Aspect = CaptureItem.Aspect;
		CaptureCamItem.Zn = CaptureItem.Zn;
		CaptureCamItem.Zf = CaptureItem.Zf;
		CaptureCamItem.ProjectionMode = CaptureItem.ProjectionMode;
		CaptureCamItem.OrthoWidth = CaptureItem.OrthoWidth;

		//Frustum Culling : Capture Camera 의 설정 · View · Projection 으로 독립적인 Frustum 계산 (Main Camera 의 Visible 목록을 재사용하지 않음).
		//Planar Reflection 이 이 CaptureCamItem 의 설정을 상속하므로 PlanarReflectionRenderPass 호출 이전에 계산
		CaptureCamItem.FrustumCullingSettings = CaptureItem.FrustumCullingSettings;
		UpdateCameraFrustum(CaptureCamItem);

		PlanarReflectionRenderPass(CaptureCamItem);

		//Cascade Shadow Map 계산 및 Cascade별 RenderPass 호출
		UpdateCascadeShadowMaps(CaptureCamItem, CaptureShadowListScratch);

		//PlanarReflectionRenderPass가 바꾼 상태를 이 Capture용으로 복원
		for (int i = 0; i < 14; ++i)
		{
			Device.VSSetConstantBuffers(i, 1);
			Device.PSSetConstantBuffers(i, 1);
		}
		Device.IASetPrimitiveTopology(Topology::TRIANGLELIST);

		if (!AssetManager->HasRenderTargetData(CaptureItem.RenderTarget))
		{
			std::cout << "SceneCapture RenderTarget not loaded: " << CaptureItem.RenderTarget << "\n";
			continue;
		}

		if (!AssetManager->HastDepthStencilData(CaptureItem.DepthStencil))
		{
			std::cout << "SceneCapture DepthStencil not loaded: " << CaptureItem.DepthStencil << "\n";
			continue;
		}

		FPRenderTargetTexture2DInfo& CaptureRTInfo = AssetManager->GetRenderTargetTexture2DInfoData(CaptureItem.RenderTarget);
		FPRenderTargetData& CaptureRTData = AssetManager->GetRenderTargetData(CaptureItem.RenderTarget);
		FPDepthStencilData& CaptureDSData = AssetManager->GetDepthStencilData(CaptureItem.DepthStencil);

		//Capture RenderTarget as the output target
		Device.OMSetRenderTargets(1, CaptureRTData.RenderTargetView, CaptureDSData.DepthStencilView);
		Device.ClearRenderTargetView(CaptureRTData.RenderTargetView, (float*)&CaptureRTInfo.ClearColor);

		Device.SetViewPort(0.0f, 0.0f, (float)CaptureRTInfo.SizeX, (float)CaptureRTInfo.SizeY, 0.0f, 1.0f);

		if (!Device.IsDeviceReady()) break;		//도중에 소실되면 남은 단계를 건너뜀
		Device.SetCurrentRenderPass(FPRenderPassName::SceneCaptureRenderPass);
		{
			MeshDrawParams SkyParams;
			SkyParams.DepthStencilState = FPDefaultAssetName::DepthStencilState_DepthWriteOff;
			SkyParams.bFillSolid = bFill;
			MakeMeshIndexRange(SkyBoxRenderList.GetValidCount(), VisibleIndexScratch);
			FilterMeshIndexByHiddenActors(SkyBoxRenderList, VisibleIndexScratch, CaptureItem.HiddenActors, FilteredIndexScratch);
			DrawMeshRenderItemBatches(SkyBoxRenderList, FilteredIndexScratch, EMeshBatchMode::Consecutive, CaptureCamItem, AssetManager, SkyParams);
		}

		PlanarReflectionOpaqueSceneCaptureRenderPass(CaptureItem, CaptureCamItem, AssetManager);
		//SceneCapture Opaque : Front to Back
		if (!Device.IsDeviceReady()) break;		//도중에 소실되면 남은 단계를 건너뜀
		Device.SetCurrentRenderPass(FPRenderPassName::SceneCaptureRenderPass);
		{
			{
				//Opaque : 같은 Key 는 GPU Instancing (Capture Camera 기준 MVP), Capture 에서 숨길 Actor 제외
				MeshDrawParams Params;
				Params.DepthStencilState = FPDefaultAssetName::DepthStencilState_DepthOn;
				Params.bFillSolid = bFill;
				MakeVisibleMeshIndices(OpaqueRenderList, CaptureCamItem, VisibleIndexScratch);
				FilterMeshIndexByHiddenActors(OpaqueRenderList, VisibleIndexScratch, CaptureItem.HiddenActors, FilteredIndexScratch);
				DrawMeshRenderItemBatches(OpaqueRenderList, FilteredIndexScratch, EMeshBatchMode::Grouped, CaptureCamItem, AssetManager, Params);
			}
		}

		PlanarReflectionMaskedSceneCaptureRenderPass(CaptureItem, CaptureCamItem, AssetManager);
		//SceneCapture Masked : Front to Back
		if (!Device.IsDeviceReady()) break;		//도중에 소실되면 남은 단계를 건너뜀
		Device.SetCurrentRenderPass(FPRenderPassName::SceneCaptureRenderPass);
		{
			MakeVisibleMeshIndices(MaskedRenderList, CaptureCamItem, VisibleIndexScratch);
			FilterMeshIndexByHiddenActors(MaskedRenderList, VisibleIndexScratch, CaptureItem.HiddenActors, FilteredIndexScratch);
			SortMeshIndexByDepth(MaskedRenderList, FilteredIndexScratch, CaptureCamItem, true, SortedIndexScratch);
			{
				MeshDrawParams Params;
				Params.DepthStencilState = FPDefaultAssetName::DepthStencilState_DepthOn;
				Params.bFillSolid = bFill;
				DrawMeshRenderItemBatches(MaskedRenderList, SortedIndexScratch, EMeshBatchMode::Consecutive, CaptureCamItem, AssetManager, Params);
			}
		}

		PlanarReflectionmTranslucentSceneCaptureRenderPass(CaptureItem, CaptureCamItem, AssetManager);
		//SceneCapture Translucent : Back to Front
		if (!Device.IsDeviceReady()) break;		//도중에 소실되면 남은 단계를 건너뜀
		Device.SetCurrentRenderPass(FPRenderPassName::SceneCaptureRenderPass);
		{
			MakeVisibleMeshIndices(TranslucentRenderList, CaptureCamItem, VisibleIndexScratch);
			FilterMeshIndexByHiddenActors(TranslucentRenderList, VisibleIndexScratch, CaptureItem.HiddenActors, FilteredIndexScratch);
			SortMeshIndexByDepth(TranslucentRenderList, FilteredIndexScratch, CaptureCamItem, false, SortedIndexScratch);
			{
				MeshDrawParams Params;
				Params.DepthStencilState = FPDefaultAssetName::DepthStencilState_DepthWriteOff;
				Params.bFillSolid = bFill;
				DrawMeshRenderItemBatches(TranslucentRenderList, SortedIndexScratch, EMeshBatchMode::Consecutive, CaptureCamItem, AssetManager, Params);
			}
		}

		//Ocean은 기존 Mesh들이 모두 그려진 뒤 1회만 수행 (PlanarReflectionRenderPass에서는 호출하지 않음)
		OceanRenderPass(CaptureCamItem, AssetManager, RenderingData::CascadeShadowConstBuffer(), (unsigned int)-1);

		//모두 그렸다면 Resolve <- 반드시..MSAA Texture를 일반 Texture로 변환
		Device.ResolveRenderTarget(CaptureRTInfo.RenderTragetFormat, CaptureRTData.Texture, CaptureRTData.ResolveTexture);

		ClearCascadeShadowMaps();
	}

	Device.OMSetBlendState(AssetManager->GetBlendStateData(FPDefaultAssetName::BlendState_Default).BlendStateData);
}

void Renderer::CalculateViewPortSize(float Width, float Height, float& OutTopLeftX, float& OutTopLeftY, float& OutWidth, float& OutHeight)
{
	FPGameProjectSetting* GameProjectSetting = static_cast<FPGameProjectSetting*>(FPGameInstance::Get().GetGameProjectSetting());
	float Aspect = GameProjectSetting->GetDisplayAspect();

	float WindowAspect = Width / Height;

	if (WindowAspect > Aspect)
	{
		OutHeight = Height;
		OutWidth = OutHeight * Aspect;
	}
	else
	{
		OutWidth = Width;
		OutHeight = OutWidth / Aspect;
	}

	OutTopLeftX = (Width - OutWidth) * 0.5f;
	OutTopLeftY = (Height - OutHeight) * 0.5f;
}

//MVPConstBuffer(World/View/Proj 및 파생 행렬) 계산 전용 함수 : DrawMeshRenderItem이 하던 계산(Scale*Rotation*Location)과 동일함
RenderingData::MVPConstBuffer Renderer::ComputeMVPConstBuffer(const FPMatrix& Location, const FPMatrix& Rotation, const FPMatrix& Scale, const RenderingData::CameraItem& CamItem)
{
	return ComputeMVPConstBuffer((Scale) * (Rotation) * (Location), CamItem);
}

//World Matrix 를 바로 받아 MVPConstBuffer 를 계산 (Scale * Rotation * Location 을 이미 합친 경우)
RenderingData::MVPConstBuffer Renderer::ComputeMVPConstBuffer(const FPMatrix& WorldMatrix, const RenderingData::CameraItem& CamItem)
{
	RenderingData::MVPConstBuffer MVPCB;

	MVPCB.WorldMatrix = WorldMatrix.Matrix;
	MVPCB.InverseWorldMatrix = DirectX::XMMatrixInverse(nullptr, MVPCB.WorldMatrix);
	MVPCB.TranseposeWorldMatrix = DirectX::XMMatrixTranspose(MVPCB.WorldMatrix);
	MVPCB.InverseTranseposeWorldMatrix = DirectX::XMMatrixTranspose(MVPCB.InverseWorldMatrix);

	MVPCB.ViewMatrix = (CamItem.View).Matrix;
	MVPCB.InverseViewMatrix = DirectX::XMMatrixInverse(nullptr, MVPCB.ViewMatrix);
	MVPCB.TranseposeViewMatrix = DirectX::XMMatrixTranspose(MVPCB.ViewMatrix);
	MVPCB.InverseTranseposeViewMatrix = DirectX::XMMatrixTranspose(MVPCB.InverseViewMatrix);

	MVPCB.ProjMatrix = (CamItem.Projection).Matrix;
	MVPCB.InverseProjMatrix = DirectX::XMMatrixInverse(nullptr, MVPCB.ProjMatrix);
	MVPCB.TranseposeProjMatrix = DirectX::XMMatrixTranspose(MVPCB.ProjMatrix);
	MVPCB.InverseTranseposeProjMatrix = DirectX::XMMatrixTranspose(MVPCB.InverseProjMatrix);

	MVPCB.WVMatrix = MVPCB.WorldMatrix * MVPCB.ViewMatrix;
	MVPCB.InverseWVMatrix = DirectX::XMMatrixInverse(nullptr, MVPCB.WVMatrix);
	MVPCB.TranseposeWVMatrix = DirectX::XMMatrixTranspose(MVPCB.WVMatrix);
	MVPCB.InverseTranseposeWVMatrix = DirectX::XMMatrixTranspose(MVPCB.InverseWVMatrix);

	MVPCB.WVPMatrix = MVPCB.WorldMatrix * MVPCB.ViewMatrix * MVPCB.ProjMatrix;
	MVPCB.InverseWVPMatrix = DirectX::XMMatrixInverse(nullptr, MVPCB.WVPMatrix);
	MVPCB.TranseposeWVPMatrix = DirectX::XMMatrixTranspose(MVPCB.WVPMatrix);
	MVPCB.InverseTranseposeWVPMatrix = DirectX::XMMatrixTranspose(MVPCB.InverseWVPMatrix);

	return MVPCB;
}

//DrawMeshRenderItem과 동일한 구조이나, RenderItem 하나를 InstanceCount만큼 GPU Instancing Draw한다
//Instance별 데이터(MVPConstBuffer, Axis/Size/Color 등)는 호출하는 쪽이 만들어 넘긴 StructuredBuffer들에서 Shader가 SV_InstanceID로 읽는다
//VSInstanceBufferSRVs/PSInstanceBufferSRVs에 담긴 StructuredBuffer마다 (ShaderResourceView, Slot)을 각각 VS/PS에 따로 바인딩한다
void Renderer::DrawIndexedInstancedMeshRenderItem(const RenderingData::MeshRenderItem& RenderItem, const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager, const std::vector<RenderingData::StructuredBufferBindingInfo>& VSInstanceBufferSRVs, const std::vector<RenderingData::StructuredBufferBindingInfo>& PSInstanceBufferSRVs, UINT InstanceCount, const std::string& DepthStencilState, UINT StencilRef, bool bDisablePixelShader, bool bFlipCull, bool bClipPlaneEnabled, const FPVector4& ClipPlane, const FPMatrix& ReflectionViewProj, float ReflectionWeight, float FresnelBias, const RenderingData::CascadeShadowConstBuffer& ShadowItem, unsigned int ShadowIndex, bool bFillSolid)
{
	if (InstanceCount == 0) return;

	//렌더링 모드 전환
	SetRasterizerState(AssetManager, bFillSolid, !(RenderItem.TwoSided), bFlipCull);

	//Material이 지정한 DepthStencilState/BlendState 적용 (ZEnable이 꺼져 있으면 디버그용으로 깊이 테스트 끔)
	FPDepthStencilStateData& DepthStencilStateData = AssetManager->GetDepthStencilStateData(ZEnable ? DepthStencilState : FPDefaultAssetName::DepthStencilState_DepthOff);
	Device.OMSetDepthStencilState(DepthStencilStateData.DepthStencilData, StencilRef);

	FPBlendStateData& BlendStateData = AssetManager->GetBlendStateData(RenderItem.BlendState);
	Device.OMSetBlendState(BlendStateData.BlendStateData);

	std::tuple<void*, void*, void*> VertexShaderData = AssetManager->GetVertexShader(RenderItem.VertexShaderPath);

	//입력 레이아웃 설정
	Device.IASetInputLayout(std::get<2>(VertexShaderData));

	//Shader 설정
	Device.VSSetShader(std::get<0>(VertexShaderData));
	if (bDisablePixelShader)
	{
		Device.PSSetShader(nullptr);
	}
	else
	{
		std::pair<void*, void*> PixelShaderData = AssetManager->GetPixelShader(RenderItem.PixelShaderPath);
		Device.PSSetShader(std::get<0>(PixelShaderData));
	}

	//Shader ConstBuffer 갱신

	//vertex
	for (FPConstantBufferInfo ConstantBufferInfo : RenderItem.VertexConstBuffer.ConstantBuffers)
	{
		unsigned int Slot = ConstantBufferInfo.Slot;
		size_t Offset = ConstantBufferInfo.Offset;
		size_t Size = ConstantBufferInfo.Size;

		Device.UpdateVertexShaderSubresource(Slot, RenderItem.VertexConstBuffer.Buffer.data(), static_cast<UINT>(Offset), static_cast<UINT>(Size));
	}

	//Pixel
	for (FPConstantBufferInfo ConstantBufferInfo : RenderItem.PixelConstBuffer.ConstantBuffers)
	{
		unsigned int Slot = ConstantBufferInfo.Slot;
		size_t Offset = ConstantBufferInfo.Offset;
		size_t Size = ConstantBufferInfo.Size;

		Device.UpdatePixelShaderSubresource(Slot, RenderItem.PixelConstBuffer.Buffer.data(), static_cast<UINT>(Offset), static_cast<UINT>(Size));
	}

	//Texture 셋팅
	const std::vector<FPReflectionResourceInfo>& Resources = RenderItem.Resources;

	for (const FPReflectionResourceInfo& TextureItem : Resources)
	{
		//IBL 전용 Slot(t124 ~ t127)은 BindGlobalIBLResources 가 Frame 공용 Resource 로 바인딩하므로 Material 이 덮어쓰지 않음
		if (TextureItem.Slot >= FPShaderSlot::SRV_BRDFLUT && TextureItem.Slot <= FPShaderSlot::SRV_EnvironmentMap && TextureItem.AssetName.empty()) continue;

		void* TextureData = nullptr;
		//Texture 가져옴
		if (TextureItem.TextureType == Texture2D) { TextureData = AssetManager->GetTextureData(TextureItem.AssetName).ShaderResourceView; }
		if (TextureItem.TextureType == Texture2DArray) { TextureData = AssetManager->GetTextureArrayData(TextureItem.AssetName).TextureArraySRV; }
		if (TextureItem.TextureType == RenderTargetTexture2D) { TextureData = AssetManager->GetRenderTargetData(TextureItem.AssetName).ShaderResourceView; }
		if (TextureItem.TextureType == DepthStencilTexture2D) { TextureData = AssetManager->GetDepthStencilData(TextureItem.AssetName).ShaderResourceView; }
		if (TextureItem.TextureType == StencilTexture2D) { TextureData = AssetManager->GetDepthStencilData(TextureItem.AssetName).StencilShaderResourceView; }
		if (TextureItem.TextureType == CubeMap) { TextureData = AssetManager->GetTextureData(TextureItem.AssetName).ShaderResourceView; }

		Device.PSSetShaderResources(TextureItem.Slot, 1, TextureData);
	}
	//Texture 셋팅 End.

	//Sampler 셋팅
	const std::vector<FPReflectionSamplerInfo>& Samplers = RenderItem.Samplers;

	for (const FPReflectionSamplerInfo& SamplerItem : Samplers)
	{
		//IBL 전용 Sampler(s14, s15)도 Frame 공용으로 바인딩됨
		if (SamplerItem.Slot == FPShaderSlot::SAMPLER_BRDFLUT || SamplerItem.Slot == FPShaderSlot::SAMPLER_IBL) continue;

		Device.PSSetSamplers(SamplerItem.Slot, 1, AssetManager->GetSamplerStateData(SamplerItem.SamplerType).SamplerStateData);
	}
	//Sampler 셋팅 End.

	//CSM 상수버퍼/그림자맵/샘플러 Set (b13, CascadeShadowMap : t123, ShadowSampler : s13)
	void* CSMTextureData = nullptr;
	if (ShadowIndex < CascadeShadowList.GetValidCount() && AssetManager->HasDepthStencilArrayData(CascadeShadowList[ShadowIndex].CascadeShadowMapName))
	{
		CSMTextureData = AssetManager->GetDepthStencilArrayData(CascadeShadowList[ShadowIndex].CascadeShadowMapName).ShaderResourceView;
	}
	else if (AssetManager->HasDepthStencilArrayData(FPDefaultAssetName::DepthStencilArray_DefaultShadowMap))
	{
		//ShadowMap이 없거나 Shadow를 그리는 오브젝트가 없어 ShadowMap이 생성되지 않은 경우, t123에 Null SRV가 바인딩되지 않도록 Engine DefaultShadowMap으로 대체
		CSMTextureData = AssetManager->GetDepthStencilArrayData(FPDefaultAssetName::DepthStencilArray_DefaultShadowMap).ShaderResourceView;
	}
	Device.UpdatePixelShaderSubresource(13, reinterpret_cast<const uint8_t*>(&ShadowItem), 0, sizeof(RenderingData::CascadeShadowConstBuffer));
	Device.PSSetShaderResources(123, 1, CSMTextureData);
	Device.PSSetSamplers(13, 1, AssetManager->GetSamplerStateData(FPDefaultAssetName::SamplerState_ShadowComparison).SamplerStateData);

	//Instance 데이터 StructuredBuffer 바인딩 : VS·PS 각각 넘겨받은 목록만큼 자기 Slot에 따로 바인딩
	//(Material Texture는 이 Slot들과 겹치지 않도록 각 Shader에서 register를 피해 선언해 둬야 함)
	for (const RenderingData::StructuredBufferBindingInfo& Binding : VSInstanceBufferSRVs)
	{
		Device.VSSetShaderResources(Binding.Slot, 1, Binding.ShaderResourceView);
	}
	for (const RenderingData::StructuredBufferBindingInfo& Binding : PSInstanceBufferSRVs)
	{
		Device.PSSetShaderResources(Binding.Slot, 1, Binding.ShaderResourceView);
	}

	FPVertexBufferData PositionVB = AssetManager->GetPositionVertexBuffer(RenderItem.NodeName);
	FPVertexBufferData NormalVB = AssetManager->GetNormalVertexBuffer(RenderItem.NodeName);
	FPVertexBufferData ColorVB = AssetManager->GetColorVertexBuffer(RenderItem.NodeName);
	FPVertexBufferData UVVB = AssetManager->GetUVVertexBuffer(RenderItem.NodeName);
	FPIndexBufferData IndexB = AssetManager->GetIndexBuffer(RenderItem.NodeName);
	FPVertexBufferData TangentVB = AssetManager->GetTangentVertexBuffer(RenderItem.NodeName);

	//Mesh에서 가져오는 정보
	//MVPCB(World/View/Proj)는 Instance마다 달라서 공용 Object 상수버퍼(b0)로 올리지 않고, Instance 데이터
	//StructuredBuffer(FXInstanceItem.MVPCB - Position을 Location 삼아 계산됨, EffectRenderPass 참고)로 대신 전달된다
	RenderingData::ClipPlanarReflectionConstBuffer ClipCB;
	ClipCB.GlobalClipPlane = ClipPlane;
	ClipCB.ClipPlaneEnabled = bClipPlaneEnabled ? 1 : 0;
	ClipCB.ReflectionViewProj = ReflectionViewProj;
	ClipCB.ReflectionWeight = ReflectionWeight;
	ClipCB.FresnelBias = FresnelBias;
	Device.UpdateVertexShaderSubresource(13, reinterpret_cast<const uint8_t*>(&ClipCB), 0, sizeof(RenderingData::ClipPlanarReflectionConstBuffer));
	Device.UpdatePixelShaderSubresource(12, reinterpret_cast<const uint8_t*>(&ClipCB), 0, sizeof(RenderingData::ClipPlanarReflectionConstBuffer));

	Device.IASetVertexBuffers(0, 1, PositionVB.VertexBuffer, &(PositionVB.Stride), &(PositionVB.Offset));
	Device.IASetVertexBuffers(1, 1, NormalVB.VertexBuffer, &(NormalVB.Stride), &(NormalVB.Offset));
	Device.IASetVertexBuffers(2, 1, ColorVB.VertexBuffer, &(ColorVB.Stride), &(ColorVB.Offset));
	Device.IASetVertexBuffers(3, 1, UVVB.VertexBuffer, &(UVVB.Stride), &(UVVB.Offset));
	Device.IASetVertexBuffers(4, 1, TangentVB.VertexBuffer, &(TangentVB.Stride), &(TangentVB.Offset));
	Device.IASetIndexBuffers(IndexB.IndexBuffer, IndexB.Offset);

	Device.DrawIndexedInstanced(IndexB.Index_Cnt, InstanceCount, 0, 0, 0);									//Draw Call
}

////////////////////////////////////////////////////////////////////////////////////////////////////
// 일반 Mesh GPU Instancing
//
// 일반 Mesh 는 Instance 가 1개여도 항상 DrawIndexedInstanced 로 그린다 (UseInstancing 같은 Flag 나 Shader Variant 없음).
// Instance 별 데이터(MVP · Engine Material · 사용자 정의 StructuredBuffer)는 SV_InstanceID 로 읽는 StructuredBuffer 로 전달한다.
////////////////////////////////////////////////////////////////////////////////////////////////////

//Mesh Shader(VS · PS)가 GPU Instancing 을 지원하는지(= 변환이 끝났는지) 판정. Shader 이름별로 한 번만 판정하고 실패는 한 번만 Log 로 남김
//- VS : MeshMVPBuffer(t120) 를 읽어야 함
//- PS : Object ConstantBuffer(b0)를 읽으면 안 됨 (VS 는 StructuredBuffer 만 채우므로 b0 의 MVP 는 갱신되지 않음)
bool Renderer::IsInstancedMeshShader(const RenderingData::MeshRenderItem& RenderItem, bool bDepthOnly, FPAssetManager* AssetManager)
{
	auto CheckVS = [this, AssetManager](const std::string& ShaderName) -> bool
	{
		auto Iter = InstancedVertexShaderCache.find(ShaderName);
		if (Iter != InstancedVertexShaderCache.end()) return Iter->second;

		bool bResult = false;
		if (AssetManager->HasVertexShaderData(ShaderName))
		{
			const FPShaderResourceLayout& Layout = AssetManager->GetVertexShaderData(ShaderName).ResourceLayout;
			bResult = Layout.bReflected && Layout.UsesMeshMVP();
		}

		if (!bResult) std::cout << "[Mesh Instancing] GPU Instancing 을 지원하지 않는 Vertex Shader(MeshMVPBuffer 미사용) : " << ShaderName << " - 이 Shader 를 쓰는 Mesh 는 그려지지 않음\n";
		InstancedVertexShaderCache[ShaderName] = bResult;
		return bResult;
	};

	auto CheckPS = [this, AssetManager](const std::string& ShaderName) -> bool
	{
		auto Iter = InstancedPixelShaderCache.find(ShaderName);
		if (Iter != InstancedPixelShaderCache.end()) return Iter->second;

		bool bResult = false;
		if (AssetManager->HasPixelShaderData(ShaderName))
		{
			const FPShaderResourceLayout& Layout = AssetManager->GetPixelShaderData(ShaderName).ResourceLayout;
			bResult = Layout.bReflected;
			for (const std::pair<std::string, unsigned int>& ConstantBuffer : Layout.ConstantBuffers)
			{
				//사용자 정의 ConstantBuffer 는 지원하지 않음 (Engine 공용 ConstantBuffer 슬롯 이외의 b0 ~ b11 사용 검출)
				if (ConstantBuffer.second == 0 || ConstantBuffer.second == 3 || (ConstantBuffer.second >= 4 && ConstantBuffer.second <= 11))
				{
					std::cout << "[Mesh Instancing] Pixel Shader 가 Engine 이 관리하지 않는 ConstantBuffer 를 사용함(StructuredBuffer 로 변환 필요) : " << ShaderName << "." << ConstantBuffer.first << " (b" << ConstantBuffer.second << ")\n";
					bResult = false;
				}
			}
		}

		if (!bResult) std::cout << "[Mesh Instancing] GPU Instancing 으로 변환되지 않은 Pixel Shader : " << ShaderName << " - 이 Shader 를 쓰는 Mesh 는 그려지지 않음\n";
		InstancedPixelShaderCache[ShaderName] = bResult;
		return bResult;
	};

	if (!CheckVS(RenderItem.VertexShaderPath)) return false;
	if (!bDepthOnly && !CheckPS(RenderItem.PixelShaderPath)) return false;
	return true;
}

//같은 Batch(한 번의 Instancing Draw)로 묶을 수 있는지에 대한 비교 기준 : RenderingData::MeshBatchingKey 의 항목과 같음
//(Mesh / Shader / 상태값 / Texture · Sampler). Instance 별로 달라도 되는 값(Transform, Engine Material, 사용자 정의 StructuredBuffer 값)은 제외한다.
//매 프레임 항목마다 Key 객체를 복사하지 않도록 항목끼리 제자리에서 비교한다.
namespace
{
	bool IsSameConstBuffer(const FPConstantBufferRenderData& A, const FPConstantBufferRenderData& B)
	{
		if (A.ConstantBuffers.size() != B.ConstantBuffers.size()) return false;
		for (size_t i = 0; i < A.ConstantBuffers.size(); ++i)
		{
			const FPConstantBufferInfo& EntryA = A.ConstantBuffers[i];
			const FPConstantBufferInfo& EntryB = B.ConstantBuffers[i];
			if (EntryA.Slot != EntryB.Slot || EntryA.Size != EntryB.Size) return false;
			if (EntryA.Offset + EntryA.Size > A.Buffer.size() || EntryB.Offset + EntryB.Size > B.Buffer.size()) return false;
			if (memcmp(A.Buffer.data() + EntryA.Offset, B.Buffer.data() + EntryB.Offset, EntryA.Size) != 0) return false;
		}
		return true;
	}

	bool IsSameMeshBatch(const RenderingData::MeshRenderItem& A, const RenderingData::MeshRenderItem& B, bool bDepthOnly)
	{
		if (A.NodeName != B.NodeName || A.VertexShaderPath != B.VertexShaderPath) return false;
		if (A.Detail != B.Detail || A.TwoSided != B.TwoSided || A.bIsSky != B.bIsSky || A.bUsePlanarForwardReflections != B.bUsePlanarForwardReflections) return false;
		if (A.bCustomDepthStencil != B.bCustomDepthStencil || A.StencilRefValue != B.StencilRefValue) return false;
		if (!IsSameConstBuffer(A.VertexConstBuffer, B.VertexConstBuffer)) return false;

		//Depth 만 그리는 Pass 는 Pixel Shader 를 쓰지 않으므로 PS · BlendState · Texture · Sampler · PS 상수 버퍼는 비교하지 않음
		if (bDepthOnly) return true;

		if (A.PixelShaderPath != B.PixelShaderPath || A.BlendState != B.BlendState) return false;
		if (!(A.Resources == B.Resources) || !(A.Samplers == B.Samplers)) return false;
		return IsSameConstBuffer(A.PixelConstBuffer, B.PixelConstBuffer);
	}

	//Group 조회용 Hash : IsSameMeshBatch 가 같다고 판단하는 항목은 반드시 같은 값이어야 함 (다르다고 판단되는 항목끼리 Hash 가 같아도 정확성에는 영향 없음)
	size_t HashMeshBatch(const RenderingData::MeshRenderItem& Item, bool bDepthOnly)
	{
		auto Combine = [](size_t& Seed, size_t Value) { Seed ^= Value + 0x9e3779b97f4a7c15ull + (Seed << 6) + (Seed >> 2); };

		size_t Hash = std::hash<std::string>()(Item.NodeName);
		Combine(Hash, std::hash<std::string>()(Item.VertexShaderPath));
		Combine(Hash, (size_t)Item.StencilRefValue * 2 + (Item.bCustomDepthStencil ? 1 : 0));
		Combine(Hash, (size_t)Item.TwoSided);

		if (!bDepthOnly)
		{
			Combine(Hash, std::hash<std::string>()(Item.PixelShaderPath));
			Combine(Hash, std::hash<std::string>()(Item.BlendState));
			for (const FPReflectionResourceInfo& Resource : Item.Resources) Combine(Hash, std::hash<std::string>()(Resource.AssetName));
			for (const FPReflectionSamplerInfo& Sampler : Item.Samplers) Combine(Hash, std::hash<std::string>()(Sampler.SamplerType));
		}

		return Hash;
	}
}

//Batch 안의 항목들이 가진 Instance StructuredBuffer 를 같은 Instance 순서로 모아 GPU Buffer 를 만들고 Binding 목록에 추가
void Renderer::GatherInstanceBuffers(size_t Count, const std::function<const std::vector<FPInstanceBufferData>&(size_t)>& GetBuffers, bool bDepthOnly, const std::string& NamePrefix, FPAssetManager* AssetManager, std::vector<RenderingData::StructuredBufferBindingInfo>& OutVSBuffers, std::vector<RenderingData::StructuredBufferBindingInfo>& OutPSBuffers, std::vector<std::pair<FPShaderType, unsigned int>>& OutBoundSlots)
{
	if (Count == 0) return;

	const std::vector<FPInstanceBufferData>& FirstBuffers = GetBuffers(0);

	for (size_t BufferIndex = 0; BufferIndex < FirstBuffers.size(); ++BufferIndex)
	{
		const FPStructuredBufferLayout& Layout = *FirstBuffers[BufferIndex].Layout;

		//Depth 만 그릴 때는 Pixel Shader 용 Buffer(Material 등)를 만들지 않음. VS 가 사용자 정의 Buffer 를 쓰면 반드시 함께 전달
		if (bDepthOnly && Layout.ShaderType == FPShaderType::PS) continue;

		const size_t Stride = Layout.StructureByteStride;
		if (Stride == 0) continue;

		if (BufferIndex >= MeshInstanceBufferScratch.size()) MeshInstanceBufferScratch.resize(BufferIndex + 1);
		std::vector<uint8_t>& Scratch = MeshInstanceBufferScratch[BufferIndex];
		Scratch.assign(Stride * Count, 0);

		for (size_t i = 0; i < Count; ++i)
		{
			const std::vector<FPInstanceBufferData>& Buffers = GetBuffers(i);
			if (BufferIndex >= Buffers.size() || Buffers[BufferIndex].Layout != FirstBuffers[BufferIndex].Layout || Buffers[BufferIndex].Data.size() != Stride)
			{
				std::cout << "[Mesh Instancing] Instance StructuredBuffer 데이터가 Layout 과 일치하지 않음 : " << Layout.Name << " - 해당 Instance 는 0 으로 채워짐\n";
				continue;
			}
			memcpy(Scratch.data() + i * Stride, Buffers[BufferIndex].Data.data(), Stride);
		}

		//Stage 와 이름이 같은 Buffer 는 같은 GPU Buffer 를 용량만 확인하며 재사용 (Stage 가 다르면 별개)
		std::string& GPUBufferName = GPUBufferNameScratch;
		GPUBufferName = NamePrefix;
		GPUBufferName += (Layout.ShaderType == FPShaderType::VS ? "|VS|" : "|PS|");
		GPUBufferName += Layout.Name;
		AssetManager->MakeStructuredBuffer(GPUBufferName, (void*)Scratch.data(), (unsigned int)Stride, (unsigned int)Count);

		RenderingData::StructuredBufferBindingInfo Binding = { AssetManager->GetStructuredBufferData(GPUBufferName).ShaderResourceView, Layout.Slot };
		if (Layout.ShaderType == FPShaderType::VS) OutVSBuffers.push_back(Binding);
		else OutPSBuffers.push_back(Binding);
		OutBoundSlots.push_back({ Layout.ShaderType, Layout.Slot });
	}
}

//같은 MeshBatchingKey 인 항목 묶음을 한 번의 DrawIndexedInstanced 로 그린다 (항목이 1개여도 동일)
void Renderer::DrawMeshBatch(const FPReusableRenderList<RenderingData::MeshRenderItem>& RenderList, const size_t* Items, size_t Count, const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager, const MeshDrawParams& Params)
{
	if (Count == 0) return;

	//Culling 통계 : Frustum Culling 이후 실제 Batch · GPU Instance 수
	++FrustumCullingStats.MeshBatchCount;
	FrustumCullingStats.MeshInstanceCount += (unsigned int)Count;

	const RenderingData::MeshRenderItem& FirstItem = RenderList[Items[0]];

	//Instance 별 MVP (이 Pass 의 CamItem 기준 : Planar Reflection 은 ReflectedCamera, Scene Capture 는 Capture Camera)
	MeshInstanceMVPScratch.resize(Count);
	for (size_t i = 0; i < Count; ++i)
	{
		const RenderingData::MeshRenderItem& Item = RenderList[Items[i]];
		MeshInstanceMVPScratch[i] = ComputeMVPConstBuffer(Item.Location, Item.Rotation, Item.Scale, CamItem);
	}
	AssetManager->MakeStructuredBuffer(FPDefaultAssetName::StructuredBuffer_MeshMVP, (void*)MeshInstanceMVPScratch.data(), (unsigned int)sizeof(RenderingData::MVPConstBuffer), (unsigned int)Count);

	std::vector<RenderingData::StructuredBufferBindingInfo>& VSBuffers = BatchVSBufferScratch;
	std::vector<RenderingData::StructuredBufferBindingInfo>& PSBuffers = BatchPSBufferScratch;
	VSBuffers.clear();
	PSBuffers.clear();
	void* MVPSRV = AssetManager->GetStructuredBufferData(FPDefaultAssetName::StructuredBuffer_MeshMVP).ShaderResourceView;
	VSBuffers.push_back({ MVPSRV, FPShaderSlot::SB_MeshMVP });
	if (!Params.bDisablePixelShader) PSBuffers.push_back({ MVPSRV, FPShaderSlot::SB_MeshMVP });

	//Engine Material(PBR / PixelLight)과 사용자 정의 StructuredBuffer : Batch 안의 항목들을 같은 Instance 순서로 모아 올림
	//같은 MeshBatchingKey(= 같은 VS · PS) 이므로 모든 항목이 같은 Layout 목록을 가지고 있음
	std::vector<std::pair<FPShaderType, unsigned int>>& BoundSlots = BatchBoundSlotScratch;
	BoundSlots.clear();
	BoundSlots.push_back({ FPShaderType::VS, FPShaderSlot::SB_MeshMVP });
	if (!Params.bDisablePixelShader) BoundSlots.push_back({ FPShaderType::PS, FPShaderSlot::SB_MeshMVP });

	GatherInstanceBuffers(Count, [&RenderList, Items](size_t i) -> const std::vector<FPInstanceBufferData>& { return RenderList[Items[i]].InstanceBuffers; }, Params.bDisablePixelShader, "MeshInstance", AssetManager, VSBuffers, PSBuffers, BoundSlots);

	const bool bItemStencil = Params.bPerItemStencil && FirstItem.bCustomDepthStencil;
	const std::string& DepthStencilState = bItemStencil ? FPDefaultAssetName::DepthStencilState_DepthOnStencilOn : Params.DepthStencilState;
	const UINT StencilRef = bItemStencil ? (UINT)FirstItem.StencilRefValue : Params.StencilRef;

	//Planar Reflection 용 Matrix / Weight : 같은 Key 의 항목은 같은 Resources(= 같은 Reflection RenderTarget) 이므로 대표 항목 값을 공유
	FPMatrix ReflectionViewProj;
	float ReflectionWeight = 0.0f;
	float FresnelBias = 0.0f;
	if (Params.bComputePlanarReflection)
	{
		ReflectionViewProj = ComputePlanarReflectionViewProj(FirstItem.Resources, CamItem, AssetManager, ReflectionWeight, FresnelBias);
	}

	static const RenderingData::CascadeShadowConstBuffer DefaultShadowItem = RenderingData::CascadeShadowConstBuffer();
	const RenderingData::CascadeShadowConstBuffer& ShadowItem = (Params.ShadowItem != nullptr) ? *Params.ShadowItem : DefaultShadowItem;

	DrawIndexedInstancedMeshRenderItem(FirstItem, CamItem, AssetManager, VSBuffers, PSBuffers, (UINT)Count, DepthStencilState, StencilRef, Params.bDisablePixelShader, Params.bFlipCull, Params.bClipPlaneEnabled, Params.ClipPlane, ReflectionViewProj, ReflectionWeight, FresnelBias, ShadowItem, Params.ShadowIndex, Params.bFillSolid);

	//이번 Batch 가 바인딩한 Instance StructuredBuffer 만 해제 (다른 RenderPass 가 쓰는 Resource 는 건드리지 않음)
	for (const std::pair<FPShaderType, unsigned int>& Slot : BoundSlots)
	{
		if (Slot.first == FPShaderType::VS) Device.VSSetShaderResources(Slot.second, 1, nullptr);
		else Device.PSSetShaderResources(Slot.second, 1, nullptr);
	}
}

//RenderList 의 Indices 항목을 Mode 방식으로 Batching 해서 그린다
void Renderer::DrawMeshRenderItemBatches(const FPReusableRenderList<RenderingData::MeshRenderItem>& RenderList, const std::vector<size_t>& Indices, EMeshBatchMode Mode, const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager, const MeshDrawParams& Params)
{
	if (Indices.empty()) return;

	const bool bDepthOnly = Params.bDisablePixelShader;

	//Pixel Shader 를 쓰는 Pass 는 Frame 공용 Lighting / IBL Resource 를 한 번 바인딩 (Batch 마다 반복하지 않음)
	if (!bDepthOnly)
	{
		BindGlobalLightingResources();
		BindGlobalIBLResources(AssetManager);
	}

	if (Mode == EMeshBatchMode::Consecutive)
	{
		//호출한 쪽이 정렬한 순서를 유지하며, 같은 Key 가 연속된 구간만 한 Batch 로 묶음 (중간에 다른 Key 가 끼면 Batch 를 끊음)
		std::vector<size_t>& Run = BatchRunScratch;
		Run.clear();

		for (size_t Index : Indices)
		{
			const RenderingData::MeshRenderItem& Item = RenderList[Index];

			//변환되지 않은 Shader 는 오류를 기록하고 건너뜀 (이전 ConstantBuffer 방식으로 잘못 그리지 않음). 앞뒤 Batch 는 이어 붙이지 않고 끊음
			if (!IsInstancedMeshShader(Item, bDepthOnly, AssetManager))
			{
				DrawMeshBatch(RenderList, Run.data(), Run.size(), CamItem, AssetManager, Params);
				Run.clear();
				continue;
			}

			if (!Run.empty() && Run.size() < MaxMeshInstanceCount && IsSameMeshBatch(RenderList[Run[0]], Item, bDepthOnly))
			{
				Run.push_back(Index);
				continue;
			}

			DrawMeshBatch(RenderList, Run.data(), Run.size(), CamItem, AssetManager, Params);
			Run.clear();
			Run.push_back(Index);
		}

		DrawMeshBatch(RenderList, Run.data(), Run.size(), CamItem, AssetManager, Params);
		return;
	}

	//Grouped : 같은 Key 의 항목을 떨어져 있어도 한 Group 으로 모으고, Group 에서 카메라와 가장 가까운 항목 거리로 Group 을 Front to Back 정렬
	ResetBatchGroups(Indices.size());
	const size_t TableMask = BatchGroupTableScratch.size() - 1;

	for (size_t Index : Indices)
	{
		const RenderingData::MeshRenderItem& Item = RenderList[Index];
		if (!IsInstancedMeshShader(Item, bDepthOnly, AssetManager)) continue;

		const float Depth = CalculateDistanceFromCamera(Item, CamItem);
		const size_t Hash = HashMeshBatch(Item, bDepthOnly);

		//Group 조회 : 같은 Hash 라도 실제 Rendering 조건(IsSameMeshBatch)이 같아야 같은 Group
		size_t Slot = Hash & TableMask;
		MeshBatchGroup* Found = nullptr;
		while (BatchGroupTableScratch[Slot] != 0)
		{
			MeshBatchGroup& Group = BatchGroupScratch[BatchGroupTableScratch[Slot] - 1];
			if (Group.Hash == Hash && IsSameMeshBatch(RenderList[Group.Items[0]], Item, bDepthOnly))
			{
				Found = &Group;
				break;
			}
			Slot = (Slot + 1) & TableMask;
		}

		if (Found == nullptr)
		{
			Found = &BatchGroupScratch.Acquire();
			Found->Items.clear();
			Found->Hash = Hash;
			Found->MinDepth = Depth;
			BatchGroupTableScratch[Slot] = BatchGroupScratch.GetValidCount();
		}

		Found->Items.push_back(Index);
		if (Depth < Found->MinDepth) Found->MinDepth = Depth;
	}

	//Group 객체는 옮기지 않고 순서만 정렬 (거리가 같으면 만들어진 순서 유지 : stable_sort 의 임시 할당을 피함)
	BatchGroupOrderScratch.resize(BatchGroupScratch.GetValidCount());
	for (size_t i = 0; i < BatchGroupOrderScratch.size(); ++i) BatchGroupOrderScratch[i] = i;

	std::sort(BatchGroupOrderScratch.begin(), BatchGroupOrderScratch.end(), [this](size_t Left, size_t Right)
	{
		const float LeftDepth = BatchGroupScratch[Left].MinDepth;
		const float RightDepth = BatchGroupScratch[Right].MinDepth;
		if (LeftDepth != RightDepth) return LeftDepth < RightDepth;
		return Left < Right;
	});

	for (size_t GroupIndex : BatchGroupOrderScratch)
	{
		//Instance 최대 개수를 넘는 Group 은 여러 Batch 로 나눠 그림
		const MeshBatchGroup& Group = BatchGroupScratch[GroupIndex];
		for (size_t Start = 0; Start < Group.Items.size(); Start += MaxMeshInstanceCount)
		{
			const size_t Count = (std::min)(MaxMeshInstanceCount, Group.Items.size() - Start);
			DrawMeshBatch(RenderList, Group.Items.data() + Start, Count, CamItem, AssetManager, Params);
		}
	}
}

//Shadow : 같은 Mesh(ShadowBatchingKey) 를 Instance 별 World Matrix StructuredBuffer(ShadowWorldBuffer) 로 한 번에 그림 (항목이 1개여도 동일)
void Renderer::DrawShadowMeshBatch(const FPReusableRenderList<RenderingData::MeshRenderItem>& RenderList, const size_t* Items, size_t Count, const std::string& ShadowGeometryShaderName, const RenderingData::FPShadowCascadeConstBuffer& ShadowCascadeItem, FPAssetManager* AssetManager)
{
	if (Count == 0) return;

	ShadowInstanceWorldScratch.resize(Count);
	for (size_t i = 0; i < Count; ++i)
	{
		const RenderingData::MeshRenderItem& Item = RenderList[Items[i]];
		ShadowInstanceWorldScratch[i] = ((Item.Scale) * (Item.Rotation) * (Item.Location)).Matrix;
	}

	DrawShadowMeshRenderItem(RenderList[Items[0]], ShadowGeometryShaderName, ShadowCascadeItem, AssetManager, &ShadowInstanceWorldScratch);
}

//FPEffectRenderList로부터 이번 프레임에 제출된 Effect(빌보드) 렌더링 데이터를 그린다.
//EffectSystem의 내부 시뮬레이션 상태에는 접근하지 않고, 값 복사된 FPEffectRenderData만 사용한다.
//View 기준(Back to Front)으로 정렬한 뒤, 같은 Mesh/Material(MeshBatchingKey)이 연속으로 나오는 구간을 Instance Batching한다.
void Renderer::EffectRenderPass(const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager)
{
	if (!Device.IsDeviceReady()) return;		//Device 가 소실되면 이 Pass 를 건너뜀

	Device.SetCurrentRenderPass(FPRenderPassName::EffectRenderPass);

	FPEffectRenderList* EffectRenderList = static_cast<FPEffectRenderList*>(FPGameInstance::Get().GetEffectRenderList());
	const FPReusableRenderList<FPEffectRenderData>& EffectList = EffectRenderList->GetRenderList();

	if (EffectList.IsEmpty()) return;

	//Effect Billboard는 모두 같은 Quad Mesh(Plane_StaticMesh)를 공유한다 (판의 Vertex 위치는 Shader에서 재구성)
	//AssetManager 가 Loading 때 미리 만들어 둔 것을 가져다 씀 (여기서 만들거나 해제하지 않음)
	FPStaticMesh* QuadMesh = AssetManager->GetRendererSharedStaticMesh(FPDefaultAssetName::StaticMesh_Plane);
	if (QuadMesh == nullptr) return;
	const std::string& QuadNodeName = *(QuadMesh->GetNodeName());
	const std::string& QuadMeshPath = *(QuadMesh->GetMeshPath());

	DirectX::XMVECTOR CamPos = CamItem.Location.Matrix.r[3];

	//한 Batch(=StructuredBuffer 하나)에 담을 수 있는 Instance 최대 개수. 다 차면 같은 조건이라도 바로 Draw하고 새 Batch를 시작한다
	const size_t MaxEffectInstanceCount = 100;

	//투명 Billboard : 뒤에서 앞 순서로 그리도록 카메라 기준 거리로 정렬 (Back to Front)
	std::vector<size_t>& SortedIndex = EffectSortedIndexScratch;
	SortedIndex.resize(EffectList.GetValidCount());
	for (size_t i = 0; i < SortedIndex.size(); ++i) SortedIndex[i] = i;

	std::sort(SortedIndex.begin(), SortedIndex.end(),
		[&](size_t Left, size_t Right)
		{
			DirectX::XMVECTOR LeftPos = DirectX::XMVectorSet(EffectList[Left].Position.x, EffectList[Left].Position.y, EffectList[Left].Position.z, 1.0f);
			DirectX::XMVECTOR RightPos = DirectX::XMVectorSet(EffectList[Right].Position.x, EffectList[Right].Position.y, EffectList[Right].Position.z, 1.0f);

			float LeftDistSq = DirectX::XMVectorGetX(DirectX::XMVector3LengthSq(DirectX::XMVectorSubtract(LeftPos, CamPos)));
			float RightDistSq = DirectX::XMVectorGetX(DirectX::XMVector3LengthSq(DirectX::XMVectorSubtract(RightPos, CamPos)));

			return LeftDistSq > RightDistSq;
		});

	//Batch 대표 항목(Mesh/Material 관련 값). Instance 데이터가 비어 있으면 아직 Batch 가 없는 상태
	if (EffectBatchItemScratch == nullptr) EffectBatchItemScratch = std::make_unique<RenderingData::MeshRenderItem>();
	RenderingData::MeshRenderItem& BatchRenderItem = *EffectBatchItemScratch;

	std::vector<RenderingData::MVPConstBuffer>& MVPCBs = EffectMVPScratch;
	std::vector<RenderingData::FXInstanceItem>& Instances = EffectInstanceScratch;
	MVPCBs.clear();
	Instances.clear();

	auto FlushBatch = [&]()
	{
		if (Instances.empty()) return;

		AssetManager->MakeStructuredBuffer(FPDefaultAssetName::StructuredBuffer_FXEffectMVPCB, (void*)MVPCBs.data(), sizeof(RenderingData::MVPConstBuffer), static_cast<unsigned int>(MVPCBs.size()));
		FPStructuredBufferData& MVPCBBufferData = AssetManager->GetStructuredBufferData(FPDefaultAssetName::StructuredBuffer_FXEffectMVPCB);

		AssetManager->MakeStructuredBuffer(FPDefaultAssetName::StructuredBuffer_FXEffectInstance, (void*)Instances.data(), sizeof(RenderingData::FXInstanceItem), static_cast<unsigned int>(Instances.size()));
		FPStructuredBufferData& InstanceBufferData = AssetManager->GetStructuredBufferData(FPDefaultAssetName::StructuredBuffer_FXEffectInstance);

		//MVPConstBuffer 배열(Slot 0)과 FXInstanceItem 배열(Slot 10)을 VS/PS에 각각 따로 넘김 (지금은 둘 다 VS·PS 모두 필요해 같은 목록을 줌)
		BatchVSBufferScratch.clear();
		BatchVSBufferScratch.push_back({ MVPCBBufferData.ShaderResourceView, 0 });
		BatchVSBufferScratch.push_back({ InstanceBufferData.ShaderResourceView, 10 });
		BatchPSBufferScratch = BatchVSBufferScratch;

		DrawIndexedInstancedMeshRenderItem(BatchRenderItem, CamItem, AssetManager, BatchVSBufferScratch, BatchPSBufferScratch, static_cast<UINT>(Instances.size()), FPDefaultAssetName::DepthStencilState_DepthWriteOff);

		MVPCBs.clear();
		Instances.clear();
	};

	//View 기준 정렬 순서를 유지한 채, 같은 Mesh/Material 내용이 연속으로 나오는 동안만 한 Batch로 누적
	for (size_t Index : SortedIndex)
	{
		const FPEffectRenderData& Data = EffectList[Index];
		if (Data.Material == nullptr) continue;

		//Mesh(Quad 고정)와 Material 내부 요소(Shader / BlendState / Detail / Texture 등)가 전부 같은지로 Batch 구분
		//Material 포인터만 비교하면 내용이 같은 서로 다른 Material 인스턴스가 Batching 되지 못하므로 내용으로 비교하며, 비교용 Key 객체는 복사해 만들지 않음
		const std::string& VertexShaderPath = *(Data.Material->GetVertexShader());
		const std::string& PixelShaderPath = *(Data.Material->GetPixelShader());
		const std::string& BlendState = *(Data.Material->GetBlendState());
		const FPMaterialDetail Detail = *(Data.Material->GetDetail());
		const bool bTwoSided = *(Data.Material->GetTwoSided());
		const bool bIsSky = *(Data.Material->GetIsSky());
		const bool bUsePlanar = *(Data.Material->GetUsePlanarForwardReflections());
		const auto& Resources = Data.Material->GetReflectionData()->Resources;
		const auto& Samplers = Data.Material->GetReflectionData()->Samplers;

		const bool bSameBatch = !Instances.empty()
			&& Instances.size() < MaxEffectInstanceCount
			&& BatchRenderItem.VertexShaderPath == VertexShaderPath
			&& BatchRenderItem.PixelShaderPath == PixelShaderPath
			&& BatchRenderItem.BlendState == BlendState
			&& BatchRenderItem.Detail == Detail
			&& BatchRenderItem.TwoSided == bTwoSided
			&& BatchRenderItem.bIsSky == bIsSky
			&& BatchRenderItem.bUsePlanarForwardReflections == bUsePlanar
			&& BatchRenderItem.Resources == Resources
			&& BatchRenderItem.Samplers == Samplers;

		if (!bSameBatch)
		{
			//그때까지 쌓인 Batch 를 그리고 대표 항목을 다시 구성 (객체를 새로 만들지 않고 갱신)
			FlushBatch();

			BatchRenderItem.MeshPath = QuadMeshPath;
			BatchRenderItem.NodeName = QuadNodeName;

			BatchRenderItem.TwoSided = bTwoSided;
			BatchRenderItem.BlendState = BlendState;
			BatchRenderItem.Detail = Detail;
			BatchRenderItem.bIsSky = bIsSky;
			BatchRenderItem.bUsePlanarForwardReflections = bUsePlanar;
			BatchRenderItem.StencilRefValue = 0;
			BatchRenderItem.bCustomDepthStencil = false;
			BatchRenderItem.bCastShadow = false;

			//Instance별 World는 별개의 StructuredBuffer 로 전달되므로 의미는 없지만, MeshRenderItem의 기본값 규약상 Identity로 둔다
			BatchRenderItem.Location = FPMatrix();
			BatchRenderItem.Rotation = FPMatrix();
			BatchRenderItem.Scale = FPMatrix();

			BatchRenderItem.VertexShaderPath = VertexShaderPath;
			BatchRenderItem.PixelShaderPath = PixelShaderPath;

			BatchRenderItem.Resources = Resources;
			BatchRenderItem.Samplers = Samplers;

			BatchRenderItem.VertexConstBuffer = *(Data.Material->GetVertexConstantBufferRenderData());
			BatchRenderItem.PixelConstBuffer = *(Data.Material->GetPixelConstantBufferRenderData());
		}

		//이번 Effect 항목을 Instance 데이터로 변환해 현재 Batch에 쌓는다
		//Position을 Location으로 삼아 DrawMeshRenderItem과 동일한 방식(Scale*Rotation*Location)으로 Instance별 MVPCB를 계산
		MVPCBs.push_back(ComputeMVPConstBuffer(MatrtixTranslation(Data.Position), FPMatrix(), FPMatrix(), CamItem));

		RenderingData::FXInstanceItem Instance;
		Instance.Axis = Data.Axis;
		Instance.Size = Data.Size;
		Instance.Color = Data.Color;
		Instances.push_back(Instance);
	}

	//정렬이 끝난 뒤 마지막으로 쌓인 Batch는 반드시 Draw
	FlushBatch();
}

void Renderer::PreDepthStencilRenderPass()
{
	if (!Device.IsDeviceReady()) return;		//Device 가 소실되면 이 Pass 를 건너뜀

	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	//MeshRenderPass와 같은 Letterbox ViewPort를 사용해 Pre-Pass 깊이가 색상 Pass와 일치하도록 함
	FPRenderTargetTexture2DInfo& RTInfo = AssetManager->GetBuiltInRenderTargetTexture2DInfoData(FPDefaultAssetName::RenderTarget_MeshRenderPass);
	float ViewPortTopLeftX, ViewPortTopLeftY, ViewPortWidth, ViewPortHeight;
	CalculateViewPortSize((float)RTInfo.SizeX, (float)RTInfo.SizeY, ViewPortTopLeftX, ViewPortTopLeftY, ViewPortWidth, ViewPortHeight);
	Device.SetViewPort(ViewPortTopLeftX, ViewPortTopLeftY, ViewPortWidth, ViewPortHeight, 0.0f, 1.0f);

	//Topology / 상수 버퍼 슬롯은 이전 프레임의 마지막 Pass가 설정한 값을 보장할 수 없으므로 직접 설정
	Device.IASetPrimitiveTopology(Topology::TRIANGLELIST);
	for (int i = 0; i < 14; ++i)
	{
		Device.VSSetConstantBuffers(i, 1);
		Device.PSSetConstantBuffers(i, 1);
	}

	for (RenderingData::CameraItem& CamItem : CameraList)
	{
		PreDepthStencilPass(CamItem, AssetManager);
		CustomDepthStencilPass(CamItem, AssetManager);
	}
}

void Renderer::PreDepthStencilPass(const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager)
{
	if (!Device.IsDeviceReady()) return;		//Device 가 소실되면 이 Pass 를 건너뜀

	Device.SetCurrentRenderPass(FPRenderPassName::PreDepthStencilPass);

	FPDepthStencilData& CustomDepthStencilData = AssetManager->GetDepthStencilData(FPDefaultAssetName::DepthStencil_BackBuffer);
	Device.OMSetRenderTargets(0, nullptr, CustomDepthStencilData.DepthStencilView);

	//PreDepth : 같은 Mesh/Shader 는 GPU Instancing 으로 묶어 그리고, Group 은 가장 가까운 항목 기준 Front to Back (Pixel Shader 미사용)
	MeshDrawParams Params;
	Params.DepthStencilState = FPDefaultAssetName::DepthStencilState_DepthOn;
	Params.bDisablePixelShader = true;
	DrawMeshRenderItemBatches(OpaqueRenderList, GetVisibleMeshIndices(CamItem, EVisibleMeshList::Opaque), EMeshBatchMode::Grouped, CamItem, AssetManager, Params);

	/* Masked에 대한 처리는 나중에
	for (const RenderingData::MeshRenderItem& RenderItem : MaskedRenderList)
	{
		if (!RenderItem.bCustomDepthStencil) continue;
		DrawMeshRenderItem(RenderItem, CamItem, AssetManager, FPDefaultAssetName::DepthStencilState_DepthOnStencilOn, (UINT)RenderItem.StencilRefValue, true);
	}
	*/
}

void Renderer::CustomDepthStencilPass(const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager)
{
	if (!Device.IsDeviceReady()) return;		//Device 가 소실되면 이 Pass 를 건너뜀

	Device.SetCurrentRenderPass(FPRenderPassName::CustomDepthStencilPass);

	FPDepthStencilData& CustomDepthStencilData = AssetManager->GetDepthStencilData(FPDefaultAssetName::DepthStencil_Custom);
	Device.OMSetRenderTargets(0, nullptr, CustomDepthStencilData.DepthStencilView);

	//bCustomDepthStencil 항목만 (StencilRefValue 는 Key 에 포함되므로 같은 값끼리만 한 Batch 로 묶임). Frustum Culling 을 통과한 Opaque 중에서만 고름 (Depth PrePass 와 같은 가시성 결과)
	std::vector<size_t>& CustomIndices = FilteredIndexScratch;
	CustomIndices.clear();
	for (size_t i : GetVisibleMeshIndices(CamItem, EVisibleMeshList::Opaque))
	{
		const RenderingData::MeshRenderItem& RenderItem = OpaqueRenderList[i];
		if (!RenderItem.bCustomDepthStencil || RenderItem.StencilRefValue == 1) continue;
		CustomIndices.push_back(i);
	}

	MeshDrawParams Params;
	Params.DepthStencilState = FPDefaultAssetName::DepthStencilState_DepthOnStencilOn;
	Params.bPerItemStencil = true;
	Params.bDisablePixelShader = true;
	DrawMeshRenderItemBatches(OpaqueRenderList, CustomIndices, EMeshBatchMode::Grouped, CamItem, AssetManager, Params);

	/* Masked / Translucent에 대한 처리는 나중에
	for (const RenderingData::MeshRenderItem& RenderItem : MaskedRenderList)
	{
		if (!RenderItem.bCustomDepthStencil) continue;
		DrawMeshRenderItem(RenderItem, CamItem, AssetManager, FPDefaultAssetName::DepthStencilState_DepthOnStencilOn, (UINT)RenderItem.StencilRefValue, true);
	}
	*/
}

void Renderer::SkyBoxRenderPass(const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager)
{
	if (!Device.IsDeviceReady()) return;		//Device 가 소실되면 이 Pass 를 건너뜀

	Device.SetCurrentRenderPass(FPRenderPassName::SkyBoxRenderPass);

	MeshDrawParams Params;
	Params.DepthStencilState = FPDefaultAssetName::DepthStencilState_DepthWriteOff;
	MakeMeshIndexRange(SkyBoxRenderList.GetValidCount(), VisibleIndexScratch);
	DrawMeshRenderItemBatches(SkyBoxRenderList, VisibleIndexScratch, EMeshBatchMode::Consecutive, CamItem, AssetManager, Params);
}

void Renderer::OpaqueRenderPass(const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager, const RenderingData::CascadeShadowConstBuffer& ShadowItem, unsigned int ShadowIndex)
{
	if (!Device.IsDeviceReady()) return;		//Device 가 소실되면 이 Pass 를 건너뜀

	Device.SetCurrentRenderPass(FPRenderPassName::OpaqueRenderPass);

	//Opaque : 같은 Mesh/Material(MeshBatchingKey) 는 GPU Instancing 으로 묶어 그리고, Group 은 가장 가까운 항목 기준 Front to Back
	MeshDrawParams Params;
	Params.DepthStencilState = FPDefaultAssetName::DepthStencilState_DepthOn;
	Params.bPerItemStencil = true;			//bCustomDepthStencil 항목은 Stencil 상태 + StencilRefValue 사용
	Params.ShadowItem = &ShadowItem;
	Params.ShadowIndex = ShadowIndex;
	DrawMeshRenderItemBatches(OpaqueRenderList, GetVisibleMeshIndices(CamItem, EVisibleMeshList::Opaque), EMeshBatchMode::Grouped, CamItem, AssetManager, Params);
}

void Renderer::MaskedRenderPass(const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager, const RenderingData::CascadeShadowConstBuffer& ShadowItem, unsigned int ShadowIndex)
{
	if (!Device.IsDeviceReady()) return;		//Device 가 소실되면 이 Pass 를 건너뜀

	Device.SetCurrentRenderPass(FPRenderPassName::MaskedRenderPass);

	//Masked : Front to Back 로 정렬한 뒤, 같은 Key 가 연속으로 나오는 구간만 GPU Instancing 으로 묶음
	MeshDrawParams Params;
	Params.DepthStencilState = FPDefaultAssetName::DepthStencilState_DepthOn;
	Params.ShadowItem = &ShadowItem;
	Params.ShadowIndex = ShadowIndex;
	SortMeshIndexByDepth(MaskedRenderList, GetVisibleMeshIndices(CamItem, EVisibleMeshList::Masked), CamItem, true, SortedIndexScratch);
	DrawMeshRenderItemBatches(MaskedRenderList, SortedIndexScratch, EMeshBatchMode::Consecutive, CamItem, AssetManager, Params);
}

void Renderer::TranslucentRenderPass(const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager, const RenderingData::CascadeShadowConstBuffer& ShadowItem, unsigned int ShadowIndex)
{
	if (!Device.IsDeviceReady()) return;		//Device 가 소실되면 이 Pass 를 건너뜀

	Device.SetCurrentRenderPass(FPRenderPassName::TranslucentRenderPass);

	//Translucent : Back to Front 로 정렬한 뒤, 같은 Key 가 연속으로 나오는 구간만 GPU Instancing 으로 묶음 (Alpha Blending 순서 보존)
	MeshDrawParams Params;
	Params.DepthStencilState = FPDefaultAssetName::DepthStencilState_DepthWriteOff;
	Params.ShadowItem = &ShadowItem;
	Params.ShadowIndex = ShadowIndex;
	SortMeshIndexByDepth(TranslucentRenderList, GetVisibleMeshIndices(CamItem, EVisibleMeshList::Translucent), CamItem, false, SortedIndexScratch);
	DrawMeshRenderItemBatches(TranslucentRenderList, SortedIndexScratch, EMeshBatchMode::Consecutive, CamItem, AssetManager, Params);
}

//MSAA가 켜진 프로젝트에서는 BackBuffer DepthStencil의 SRV가 Texture2DMS가 되어, Texture2D로 Scene Depth를 읽는
//DefaultDecalPixelShader가 Depth를 올바르게 읽지 못한다(바닥 Mesh의 삼각형 경계를 따라 Decal이 잘려 보이거나
//카메라에 따라 흔들리는 원인). 그래서 Decal을 그리기 직전, Sample 0번 값만 뽑아 1-Sample Render Target(R32F)에
//옮겨 담아 두고 Decal은 그 결과만 읽게 한다. RenderTarget은 최초 1회만 생성하고 이후에는 재사용한다.
void Renderer::ResolveDecalSceneDepth()
{
	if (!Device.IsDeviceReady()) return;		//Device 가 소실되면 이 Pass 를 건너뜀

	//그릴 Decal이 하나도 없으면 Resolve할 필요가 없으므로 RT 생성/바인딩/Draw Call을 전혀 수행하지 않음
	if (DecalRenderList.IsEmpty()) { return; }

	Device.SetCurrentRenderPass(FPRenderPassName::ResolveDecalSceneDepth);

	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
	FPGameProjectSetting* GameProjectSetting = static_cast<FPGameProjectSetting*>(FPGameInstance::Get().GetGameProjectSetting());

	const std::string ResolveRTName = FPDefaultAssetName::RenderTarget_DecalSceneDepthResolve;
	unsigned int SizeX = (unsigned int)GameProjectSetting->GetDisplayWidth();
	unsigned int SizeY = (unsigned int)GameProjectSetting->GetDeisplayHeight();

	if (!AssetManager->HasRenderTargetData(ResolveRTName))
	{
		FPRenderTargetTexture2DInfo RTInfo;
		RTInfo.Name = ResolveRTName;
		RTInfo.SizeX = SizeX;
		RTInfo.SizeY = SizeY;
		RTInfo.RenderTragetFormat = FPRenderTargetFormat::R32F;
		//Decal Pixel Shader가 항상 1-Sample Texture2D로 읽을 수 있도록 프로젝트 MSAA 설정과 무관하게 고정
		RTInfo.MSAA = 1;
		RTInfo.MipMap = false;
		RTInfo.Owner = AssetOwner::Engine;

		AssetManager->MakeRenderTarget(RTInfo);
	}

	FPRenderTargetData& RTData = AssetManager->GetRenderTargetData(ResolveRTName);
	FPDepthStencilData& BackBufferDepthStencilData = AssetManager->GetDepthStencilData(FPDefaultAssetName::DepthStencil_BackBuffer);

	//Resolve 는 Geometry Shader 를 쓰지 않으므로 Cascade Shadow Pass 가 남긴 GS 를 해제
	Device.ResetGeometryShader();

	for (int i = 0; i < 14; ++i)
	{
		Device.VSSetConstantBuffers(i, 1);
		Device.PSSetConstantBuffers(i, 1);
	}

	//Scene Depth 를 SRV 로 읽기 전에 같은 Resource 의 DSV 바인딩을 해제 (RTV 는 Resolve 결과 RT 하나만)
	Device.OMSetRenderTargets(1, RTData.RenderTargetView, nullptr);

	SetRasterizerState(AssetManager, true, false);
	Device.OMSetBlendState(AssetManager->GetBlendStateData(FPDefaultAssetName::BlendState_Default).BlendStateData);
	Device.OMSetDepthStencilState(AssetManager->GetDepthStencilStateData(FPDefaultAssetName::DepthStencilState_DepthOff).DepthStencilData);

	Device.IASetPrimitiveTopology(Topology::TRIANGLESTRIP);
	Device.SetViewPort(0.0f, 0.0f, (float)SizeX, (float)SizeY, 0.0f, 1.0f);

	std::tuple<void*, void*, void*> VertexShaderData = AssetManager->GetVertexShader(FPDefaultAssetName::VertexShader_DefaultQuad2D);
	std::pair<void*, void*> PixelShaderData = AssetManager->GetPixelShader(FPDefaultAssetName::PixelShader_DecalSceneDepthResolve);

	Device.IASetInputLayout(std::get<2>(VertexShaderData));
	Device.VSSetShader(std::get<0>(VertexShaderData));
	Device.PSSetShader(std::get<0>(PixelShaderData));

	//Quad2D VS가 참조하는 Object 상수 버퍼(슬롯 0) : WVP는 쓰이지 않지만 VS가 참조하므로 채워서 올려줌
	RenderingData::MVPConstBuffer MVPCB;
	MakeQuad2DMVP(MVPCB, (float)SizeX, (float)SizeY);
	Device.UpdateVertexShaderSubresource(0, reinterpret_cast<const uint8_t*>(&MVPCB), 0, 1280);
	RenderingData::ClipPlanarReflectionConstBuffer ClipCB;
	Device.UpdateVertexShaderSubresource(13, reinterpret_cast<const uint8_t*>(&ClipCB), 0, sizeof(RenderingData::ClipPlanarReflectionConstBuffer));

	//원본 MSAA Depth-Stencil을 t0으로 바인딩 (Pixel Shader가 Texture2DMS로 직접 선언해 Sample 0번만 읽음)
	Device.PSSetShaderResources(0, 1, BackBufferDepthStencilData.ShaderResourceView);

	FPVertexBufferData PositionVB = AssetManager->GetPositionVertexBuffer(FPDefaultAssetName::Mesh_Quad2D);
	FPVertexBufferData NormalVB = AssetManager->GetNormalVertexBuffer(FPDefaultAssetName::Mesh_Quad2D);
	FPVertexBufferData ColorVB = AssetManager->GetColorVertexBuffer(FPDefaultAssetName::Mesh_Quad2D);
	FPVertexBufferData UVVB = AssetManager->GetUVVertexBuffer(FPDefaultAssetName::Mesh_Quad2D);
	FPIndexBufferData IndexB = AssetManager->GetIndexBuffer(FPDefaultAssetName::Mesh_Quad2D);
	FPVertexBufferData TangentVB = AssetManager->GetTangentVertexBuffer(FPDefaultAssetName::Mesh_Quad2D);

	Device.IASetVertexBuffers(0, 1, PositionVB.VertexBuffer, &(PositionVB.Stride), &(PositionVB.Offset));
	Device.IASetVertexBuffers(1, 1, NormalVB.VertexBuffer, &(NormalVB.Stride), &(NormalVB.Offset));
	Device.IASetVertexBuffers(2, 1, ColorVB.VertexBuffer, &(ColorVB.Stride), &(ColorVB.Offset));
	Device.IASetVertexBuffers(3, 1, UVVB.VertexBuffer, &(UVVB.Stride), &(UVVB.Offset));
	Device.IASetVertexBuffers(4, 1, TangentVB.VertexBuffer, &(TangentVB.Stride), &(TangentVB.Offset));
	Device.IASetIndexBuffers(IndexB.IndexBuffer, IndexB.Offset);

	Device.DrawIndexed(IndexB.Index_Cnt, 0, 0);

	//t0 해제 (다음 Draw에서 같은 Resource의 DSV가 다시 Bind될 수 있으므로 SRV를 남겨두지 않음)
	Device.PSSetShaderResources(0, 1, nullptr);

	FPRenderTargetFormat ResolveFormat = FPRenderTargetFormat::R32F;
	Device.ResolveRenderTarget(ResolveFormat, RTData.Texture, RTData.ResolveTexture);
}

void Renderer::DrawDecalBatch(const std::vector<const RenderingData::DecalRenderItem*>& Items, const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager, const FPRenderTargetData& SceneColor, const FPDepthStencilData& SceneDepth, float ViewportX, float ViewportY, float ViewportWidth, float ViewportHeight, bool bFlipCull, const RenderingData::CascadeShadowConstBuffer& ShadowItem, unsigned int ShadowIndex, bool bUseResolvedSceneDepth)
{
	const size_t Count = Items.size();
	if (Count == 0) return;

	//같은 Batch 의 Decal 은 같은 Shader · Texture · Sampler 를 쓰므로 첫 항목을 대표로 사용
	const RenderingData::DecalRenderItem& FirstItem = *Items[0];

	//Instance 별 MVP : 공용 Cube 를 Decal 의 World Matrix(Size · Scale · Rotation · Location 이 이미 합쳐진 값)로 배치. 이 Pass 의 CamItem 기준
	MeshInstanceMVPScratch.resize(Count);
	DecalInstanceScratch.resize(Count);
	for (size_t i = 0; i < Count; ++i)
	{
		const RenderingData::DecalRenderItem& Item = *Items[i];

		//World Matrix 는 이미 완성된 값이므로 Rotation · Scale 은 항등 행렬로 넘김 (World = Scale * Rotation * Location)
		MeshInstanceMVPScratch[i] = ComputeMVPConstBuffer(Item.WorldMatrix, MatrixIdentity(), MatrixIdentity(), CamItem);

		RenderingData::FPDecalInstanceData& DecalData = DecalInstanceScratch[i];
		DecalData.DecalColor = Item.DecalColor;
		DecalData.Opacity = Item.Opacity;
		DecalData.MinFacing = Item.MinFacing;
		DecalData.MaxFacing = Item.MaxFacing;
		DecalData.Padding = 0.0f;
	}
	AssetManager->MakeStructuredBuffer(FPDefaultAssetName::StructuredBuffer_MeshMVP, (void*)MeshInstanceMVPScratch.data(), (unsigned int)sizeof(RenderingData::MVPConstBuffer), (unsigned int)Count);
	AssetManager->MakeStructuredBuffer(FPDefaultAssetName::StructuredBuffer_DecalData, (void*)DecalInstanceScratch.data(), (unsigned int)sizeof(RenderingData::FPDecalInstanceData), (unsigned int)Count);

	std::vector<RenderingData::StructuredBufferBindingInfo>& VSBuffers = BatchVSBufferScratch;
	std::vector<RenderingData::StructuredBufferBindingInfo>& PSBuffers = BatchPSBufferScratch;
	VSBuffers.clear();
	PSBuffers.clear();
	void* MVPSRV = AssetManager->GetStructuredBufferData(FPDefaultAssetName::StructuredBuffer_MeshMVP).ShaderResourceView;
	VSBuffers.push_back({ MVPSRV, FPShaderSlot::SB_MeshMVP });
	PSBuffers.push_back({ MVPSRV, FPShaderSlot::SB_MeshMVP });
	PSBuffers.push_back({ AssetManager->GetStructuredBufferData(FPDefaultAssetName::StructuredBuffer_DecalData).ShaderResourceView, FPShaderSlot::SB_DecalData });

	std::vector<std::pair<FPShaderType, unsigned int>>& BoundSlots = BatchBoundSlotScratch;
	BoundSlots.clear();
	BoundSlots.push_back({ FPShaderType::VS, FPShaderSlot::SB_MeshMVP });
	BoundSlots.push_back({ FPShaderType::PS, FPShaderSlot::SB_MeshMVP });
	BoundSlots.push_back({ FPShaderType::PS, FPShaderSlot::SB_DecalData });

	//Material(PBR) 과 사용자 정의 StructuredBuffer
	GatherInstanceBuffers(Count, [&Items](size_t i) -> const std::vector<FPInstanceBufferData>& { return Items[i]->InstanceBuffers; }, false, "DecalInstance", AssetManager, VSBuffers, PSBuffers, BoundSlots);

	//Pass 공용 Viewport 정보 (PS b11)
	RenderingData::FPDecalViewConstBuffer DecalViewCB;
	DecalViewCB.Viewport = FPVector4(ViewportX, ViewportY, ViewportWidth, ViewportHeight);
	Device.UpdatePixelShaderSubresource(FPShaderSlot::CB_DecalView, reinterpret_cast<const uint8_t*>(&DecalViewCB), 0, sizeof(RenderingData::FPDecalViewConstBuffer));

	//Shader 설정
	std::tuple<void*, void*, void*> VertexShaderData = AssetManager->GetVertexShader(FirstItem.VertexShaderPath);
	std::pair<void*, void*> PixelShaderData = AssetManager->GetPixelShader(FirstItem.PixelShaderPath);

	Device.IASetInputLayout(std::get<2>(VertexShaderData));
	Device.VSSetShader(std::get<0>(VertexShaderData));
	Device.PSSetShader(std::get<0>(PixelShaderData));

	//Material Const Buffer 갱신 (Decal은 Parameters를 쓰지 않으므로 보통 비어 있음)
	for (FPConstantBufferInfo ConstantBufferInfo : FirstItem.VertexConstBuffer.ConstantBuffers)
	{
		Device.UpdateVertexShaderSubresource(ConstantBufferInfo.Slot, FirstItem.VertexConstBuffer.Buffer.data(), static_cast<UINT>(ConstantBufferInfo.Offset), static_cast<UINT>(ConstantBufferInfo.Size));
	}
	for (FPConstantBufferInfo ConstantBufferInfo : FirstItem.PixelConstBuffer.ConstantBuffers)
	{
		Device.UpdatePixelShaderSubresource(ConstantBufferInfo.Slot, FirstItem.PixelConstBuffer.Buffer.data(), static_cast<UINT>(ConstantBufferInfo.Offset), static_cast<UINT>(ConstantBufferInfo.Size));
	}

	//Material Texture/Sampler Binding (BaseColorTexture 등). IBL 전용 Slot 은 BindGlobalIBLResources 가 Frame 공용으로 바인딩하므로 건너뜀
	for (const FPReflectionResourceInfo& TextureItem : FirstItem.Resources)
	{
		if (TextureItem.Slot >= FPShaderSlot::SRV_BRDFLUT && TextureItem.Slot <= FPShaderSlot::SRV_EnvironmentMap && TextureItem.AssetName.empty()) continue;

		void* TextureData = nullptr;
		if (TextureItem.TextureType == Texture2D) { TextureData = AssetManager->GetTextureData(TextureItem.AssetName).ShaderResourceView; }
		if (TextureItem.TextureType == Texture2DArray) { TextureData = AssetManager->GetTextureArrayData(TextureItem.AssetName).TextureArraySRV; }
		if (TextureItem.TextureType == RenderTargetTexture2D) { TextureData = AssetManager->GetRenderTargetData(TextureItem.AssetName).ShaderResourceView; }
		if (TextureItem.TextureType == DepthStencilTexture2D) { TextureData = AssetManager->GetDepthStencilData(TextureItem.AssetName).ShaderResourceView; }
		if (TextureItem.TextureType == StencilTexture2D) { TextureData = AssetManager->GetDepthStencilData(TextureItem.AssetName).StencilShaderResourceView; }
		if (TextureItem.TextureType == CubeMap) { TextureData = AssetManager->GetTextureData(TextureItem.AssetName).ShaderResourceView; }

		Device.PSSetShaderResources(TextureItem.Slot, 1, TextureData);
	}

	for (const FPReflectionSamplerInfo& SamplerItem : FirstItem.Samplers)
	{
		if (SamplerItem.Slot == FPShaderSlot::SAMPLER_BRDFLUT || SamplerItem.Slot == FPShaderSlot::SAMPLER_IBL) continue;
		Device.PSSetSamplers(SamplerItem.Slot, 1, AssetManager->GetSamplerStateData(SamplerItem.SamplerType).SamplerStateData);
	}

	//Scene Depth(t122) Binding : DSV가 해제된 상태에서만 호출됨 (DecalRenderPass 참고)
	//bUseResolvedSceneDepth면 ResolveDecalSceneDepth가 만들어 둔 1-Sample(R32F) 사본을 사용 (MSAA 프로젝트 대응)
	void* SceneDepthSRV = SceneDepth.ShaderResourceView;
	if (bUseResolvedSceneDepth)
	{
		SceneDepthSRV = AssetManager->GetRenderTargetData(FPDefaultAssetName::RenderTarget_DecalSceneDepthResolve).ShaderResourceView;
	}
	Device.PSSetShaderResources(122, 1, SceneDepthSRV);

	//CSM 상수버퍼/그림자맵/샘플러 Set (b13-PS, CascadeShadowMap : t123, ShadowSampler : s13)
	void* CSMTextureData = nullptr;
	if (ShadowIndex < CascadeShadowList.GetValidCount() && AssetManager->HasDepthStencilArrayData(CascadeShadowList[ShadowIndex].CascadeShadowMapName))
	{
		CSMTextureData = AssetManager->GetDepthStencilArrayData(CascadeShadowList[ShadowIndex].CascadeShadowMapName).ShaderResourceView;
	}
	else if (AssetManager->HasDepthStencilArrayData(FPDefaultAssetName::DepthStencilArray_DefaultShadowMap))
	{
		//ShadowMap이 없거나 Shadow를 그리는 오브젝트가 없어 ShadowMap이 생성되지 않은 경우, t123에 Null SRV가 바인딩되지 않도록 Engine DefaultShadowMap으로 대체
		CSMTextureData = AssetManager->GetDepthStencilArrayData(FPDefaultAssetName::DepthStencilArray_DefaultShadowMap).ShaderResourceView;
	}
	Device.UpdatePixelShaderSubresource(13, reinterpret_cast<const uint8_t*>(&ShadowItem), 0, sizeof(RenderingData::CascadeShadowConstBuffer));
	Device.PSSetShaderResources(123, 1, CSMTextureData);
	Device.PSSetSamplers(13, 1, AssetManager->GetSamplerStateData(FPDefaultAssetName::SamplerState_ShadowComparison).SamplerStateData);

	//RasterizerState : CullMode FRONT 고정 (카메라가 Decal Volume 내부에 있어도 투영되도록 뒷면을 그림)
	//DepthClipEnable을 끈 전용 버전을 사용 : 카메라가 Decal Box에 가까워지거나 내부로 들어가면 Near Plane이
	//Box Mesh를 Clipping해 아무 Pixel도 그려지지 않는(Decal이 사라지는) 문제를 막기 위함
	std::string DecalRasterizerName = FPDefaultAssetName::RasterizerState_DecalCullFront;
	if (bFlipCull) DecalRasterizerName += FPDefaultAssetName::RasterizerState_FrontCounterClockwiseSuffix;
	FPRasterizerStateData& RasterizerStateData = AssetManager->GetRasterizerStateData(DecalRasterizerName);
	Device.RSSetState(RasterizerStateData.RasterizerStateData);

	//DepthStencilState : Depth Test/Write 모두 끔 (Decal은 실제 Geometry를 변경하지 않음)
	//Stencil Test 를 쓰는 Batch 는 ReadMask 별 State(EQUAL, WriteMask 0)와 StencilRef 를, 아니면 Stencil 을 끈 기존 State 를 바인딩함 (이전 Batch 의 Stencil 조건이 남지 않도록 매번 설정)
	if (FirstItem.bStencilTest)
	{
		FPDepthStencilStateData& StencilStateData = AssetManager->GetDecalStencilState(FirstItem.StencilReadMask);
		Device.OMSetDepthStencilState(StencilStateData.DepthStencilData, FirstItem.StencilRef);
	}
	else
	{
		FPDepthStencilStateData& DepthStencilStateData = AssetManager->GetDepthStencilStateData(FPDefaultAssetName::DepthStencilState_DepthOff);
		Device.OMSetDepthStencilState(DepthStencilStateData.DepthStencilData, 0);
	}

	//BlendState : Decal 전용 Straight Alpha 고정 (Material이 지정한 BlendState를 사용하지 않음)
	FPBlendStateData& BlendStateData = AssetManager->GetBlendStateData(FPDefaultAssetName::BlendState_DecalAlpha);
	Device.OMSetBlendState(BlendStateData.BlendStateData);

	//Instance StructuredBuffer Binding
	for (const RenderingData::StructuredBufferBindingInfo& Binding : VSBuffers) Device.VSSetShaderResources(Binding.Slot, 1, Binding.ShaderResourceView);
	for (const RenderingData::StructuredBufferBindingInfo& Binding : PSBuffers) Device.PSSetShaderResources(Binding.Slot, 1, Binding.ShaderResourceView);

	//공용 Cube Mesh (Position Buffer만 유효, 나머지는 비어 있어도 무방 - Pixel Shader가 Position만 사용)
	FPVertexBufferData PositionVB = AssetManager->GetPositionVertexBuffer(FPDefaultAssetName::Mesh_DecalCube);
	FPVertexBufferData NormalVB = AssetManager->GetNormalVertexBuffer(FPDefaultAssetName::Mesh_DecalCube);
	FPVertexBufferData ColorVB = AssetManager->GetColorVertexBuffer(FPDefaultAssetName::Mesh_DecalCube);
	FPVertexBufferData UVVB = AssetManager->GetUVVertexBuffer(FPDefaultAssetName::Mesh_DecalCube);
	FPVertexBufferData TangentVB = AssetManager->GetTangentVertexBuffer(FPDefaultAssetName::Mesh_DecalCube);
	FPIndexBufferData IndexB = AssetManager->GetIndexBuffer(FPDefaultAssetName::Mesh_DecalCube);

	Device.IASetVertexBuffers(0, 1, PositionVB.VertexBuffer, &(PositionVB.Stride), &(PositionVB.Offset));
	Device.IASetVertexBuffers(1, 1, NormalVB.VertexBuffer, &(NormalVB.Stride), &(NormalVB.Offset));
	Device.IASetVertexBuffers(2, 1, ColorVB.VertexBuffer, &(ColorVB.Stride), &(ColorVB.Offset));
	Device.IASetVertexBuffers(3, 1, UVVB.VertexBuffer, &(UVVB.Stride), &(UVVB.Offset));
	Device.IASetVertexBuffers(4, 1, TangentVB.VertexBuffer, &(TangentVB.Stride), &(TangentVB.Offset));
	Device.IASetIndexBuffers(IndexB.IndexBuffer, IndexB.Offset);

	//같은 Material 의 Decal 들을 한 번에 그림 (Instance 순서 = Alpha Blending 순서 = 기존 리스트 순서)
	Device.DrawIndexedInstanced(IndexB.Index_Cnt, (UINT)Count, 0, 0, 0);

	//Scene Depth SRV 해제 (바로 다음에 같은 Resource의 DSV가 다시 Bind되므로 SRV가 남아있으면 안 됨)
	Device.PSSetShaderResources(122, 1, nullptr);

	//이번 Batch 가 바인딩한 Instance StructuredBuffer 해제
	for (const std::pair<FPShaderType, unsigned int>& Slot : BoundSlots)
	{
		if (Slot.first == FPShaderType::VS) Device.VSSetShaderResources(Slot.second, 1, nullptr);
		else Device.PSSetShaderResources(Slot.second, 1, nullptr);
	}
}

void Renderer::DecalRenderPass(const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager, const FPRenderTargetData& SceneColor, const FPDepthStencilData& SceneDepth, float ViewportX, float ViewportY, float ViewportWidth, float ViewportHeight, bool bFlipCull, const RenderingData::CascadeShadowConstBuffer& ShadowItem, unsigned int ShadowIndex, const std::vector<std::string>* HiddenActors, bool bUseResolvedSceneDepth)
{
	if (!Device.IsDeviceReady()) return;		//Device 가 소실되면 이 Pass 를 건너뜀

	//유효한 Decal이 없으면 Resource Binding 및 Draw Call을 전혀 수행하지 않음
	if (DecalRenderList.IsEmpty()) { return; }

	Device.SetCurrentRenderPass(FPRenderPassName::DecalRenderPass);

	//Decal 은 Geometry Shader 를 쓰지 않으므로 Cascade Shadow Pass 가 남긴 GS 를 해제
	Device.ResetGeometryShader();

	//Decal 도 Frame 공용 Light / SkyLight 를 사용
	BindGlobalLightingResources();

	//1. 기존 Scene Color RTV 와 Scene DepthStencil 의 읽기 전용 DSV(Depth · Stencil 모두 ReadOnly)를 바인딩 : Hardware Stencil Test 가 원본 DepthStencil 의 Stencil 을 직접 읽음
	//   Decal 은 Scene Depth · Stencil 을 수정하지 않으며, Scene Depth 를 SRV 로 읽는 경우(MSAA 1 · Reflection View)에도 읽기 전용 DSV 라 같은 Resource 의 SRV 와 동시에 바인딩할 수 있음
	Device.OMSetRenderTargets(1, SceneColor.RenderTargetView, SceneDepth.ReadOnlyDepthStencilView);
	Device.SetViewPort(ViewportX, ViewportY, ViewportWidth, ViewportHeight, 0.0f, 1.0f);
	Device.IASetPrimitiveTopology(Topology::TRIANGLELIST);

	//Decal 도 Frame 공용 IBL Resource 를 사용 (Pass 에서 한 번만 바인딩)
	BindGlobalIBLResources(AssetManager);

	//리스트 순서(Alpha Blending 순서)를 유지한 채, 연속된 같은 Material(Shader · Texture · Sampler)의 Decal 을 한 Batch 로 묶어 GPU Instancing 으로 그림
	auto IsSameDecalBatch = [](const RenderingData::DecalRenderItem& A, const RenderingData::DecalRenderItem& B)
	{
		if (A.VertexShaderPath != B.VertexShaderPath || A.PixelShaderPath != B.PixelShaderPath || A.Resources != B.Resources || A.Samplers != B.Samplers) return false;
		//Stencil 조건(RenderState)도 같아야 한 번의 DrawIndexedInstanced 로 묶임 (Stencil Test 가 꺼져 있으면 ReadMask · Ref 는 비교하지 않음)
		if (A.bStencilTest != B.bStencilTest) return false;
		return !A.bStencilTest || (A.StencilReadMask == B.StencilReadMask && A.StencilRef == B.StencilRef);
	};

	std::vector<const RenderingData::DecalRenderItem*>& Run = DecalRunScratch;
	Run.clear();
	for (const RenderingData::DecalRenderItem& RenderItem : DecalRenderList)
	{
		//Reflection View에서는 HiddenActors에 포함된 Owner Actor의 Decal을 제외
		if (HiddenActors != nullptr && std::find(HiddenActors->begin(), HiddenActors->end(), RenderItem.ActorName) != HiddenActors->end())
		{
			continue;
		}

		//Scale이 0이거나 World Matrix가 유효하지 않으면(역행렬이 NaN/Inf) Draw하지 않음
		const DirectX::XMMATRIX InverseWorld = DirectX::XMMatrixInverse(nullptr, RenderItem.WorldMatrix.Matrix);
		if (DirectX::XMMatrixIsNaN(InverseWorld) || DirectX::XMMatrixIsInfinite(InverseWorld))
		{
			continue;
		}

		if (!Run.empty() && (Run.size() >= MaxMeshInstanceCount || !IsSameDecalBatch(*Run[0], RenderItem)))
		{
			DrawDecalBatch(Run, CamItem, AssetManager, SceneColor, SceneDepth, ViewportX, ViewportY, ViewportWidth, ViewportHeight, bFlipCull, ShadowItem, ShadowIndex, bUseResolvedSceneDepth);
			Run.clear();
		}
		Run.push_back(&RenderItem);
	}
	DrawDecalBatch(Run, CamItem, AssetManager, SceneColor, SceneDepth, ViewportX, ViewportY, ViewportWidth, ViewportHeight, bFlipCull, ShadowItem, ShadowIndex, bUseResolvedSceneDepth);

	//기존 Scene Color RTV와 DSV를 복원 (다음 RenderPass, 특히 Translucent가 Depth Test를 사용함)
	Device.OMSetRenderTargets(1, SceneColor.RenderTargetView, SceneDepth.DepthStencilView);

	//Decal 이 바꿔 둔 RenderState 가 다음 Pass(Translucent)에 남지 않도록 기본 상태로 되돌림 (RasterizerState · BlendState · DepthStencilState · StencilRef · Viewport · Topology)
	SetRasterizerState(AssetManager, true, true);
	Device.OMSetBlendState(AssetManager->GetBlendStateData(FPDefaultAssetName::BlendState_Default).BlendStateData);
	Device.OMSetDepthStencilState(AssetManager->GetDepthStencilStateData(FPDefaultAssetName::DepthStencilState_DepthOn).DepthStencilData, 0);
	Device.SetViewPort(ViewportX, ViewportY, ViewportWidth, ViewportHeight, 0.0f, 1.0f);
	Device.IASetPrimitiveTopology(Topology::TRIANGLELIST);
}

FPMatrix Renderer::ComputePlanarReflectionViewProj(const std::vector<FPReflectionResourceInfo>& Resources, const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager, float& OutReflectionWeight, float& OutFresnelBias)
{
	OutReflectionWeight = 0.0f;
	OutFresnelBias = 0.0f;

	//해당 이름으로 캐시된 ReflectionMatrix/Plane/ReflectionWeight가 있는, RenderTarget 타입으로 바인딩된 PS 텍스처를 탐색
	for (const FPReflectionResourceInfo& TextureItem : Resources)
	{
		if (TextureItem.TextureType != RenderTargetTexture2D) continue;

		auto CacheIt = PlanarReflectionCache.find(TextureItem.AssetName);
		if (CacheIt == PlanarReflectionCache.end()) continue;
		if (!AssetManager->HasRenderTargetData(TextureItem.AssetName)) continue;

		FPRenderTargetTexture2DInfo& RTInfo = AssetManager->GetRenderTargetTexture2DInfoData(TextureItem.AssetName);

		//이 RenderTarget이 캡처될 때 쓴 화면비와 같은 Projection을 재구성해서 만듦, 텍스처 샘플링 UV와 일치하도록 함
		DirectX::XMFLOAT4X4 ProjFloat;
		DirectX::XMStoreFloat4x4(&ProjFloat, CamItem.Projection.Matrix);
		float RTAspect = (float)RTInfo.SizeX / (float)RTInfo.SizeY;
		ProjFloat._11 = ProjFloat._22 / RTAspect;
		FPMatrix AspectCorrectedProj = FPMatrix(DirectX::XMLoadFloat4x4(&ProjFloat));

		OutReflectionWeight = CacheIt->second.ReflectionWeight;
		OutFresnelBias = CacheIt->second.FresnelBias;

		return CacheIt->second.ReflectionMatrix * CamItem.View * AspectCorrectedProj;
	}

	return FPMatrix();
}

void Renderer::PlanarReflectionOpaqueRenderPass(const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager, const RenderingData::CascadeShadowConstBuffer& ShadowItem, unsigned int ShadowIndex)
{
	if (!Device.IsDeviceReady()) return;		//Device 가 소실되면 이 Pass 를 건너뜀

	Device.SetCurrentRenderPass(FPRenderPassName::PlanarReflectionOpaqueRenderPass);

	//PlanarReflection Opaque : GPU Instancing Group, Group 은 Front to Back (Reflection Matrix / Weight 는 Batch 대표 항목의 Resources 로 계산)
	MeshDrawParams Params;
	Params.DepthStencilState = FPDefaultAssetName::DepthStencilState_DepthOn;
	Params.bPerItemStencil = true;
	Params.bComputePlanarReflection = true;
	Params.ShadowItem = &ShadowItem;
	Params.ShadowIndex = ShadowIndex;
	DrawMeshRenderItemBatches(PlanarReflectionOpaqueRenderList, GetVisibleMeshIndices(CamItem, EVisibleMeshList::PlanarOpaque), EMeshBatchMode::Grouped, CamItem, AssetManager, Params);
}

void Renderer::PlanarReflectionMaskedRenderPass(const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager, const RenderingData::CascadeShadowConstBuffer& ShadowItem, unsigned int ShadowIndex)
{
	if (!Device.IsDeviceReady()) return;		//Device 가 소실되면 이 Pass 를 건너뜀

	Device.SetCurrentRenderPass(FPRenderPassName::PlanarReflectionMaskedRenderPass);

	//PlanarReflection Masked : Front to Back, 연속된 같은 Key 만 GPU Instancing
	MeshDrawParams Params;
	Params.DepthStencilState = FPDefaultAssetName::DepthStencilState_DepthOn;
	Params.bComputePlanarReflection = true;
	Params.ShadowItem = &ShadowItem;
	Params.ShadowIndex = ShadowIndex;
	SortMeshIndexByDepth(PlanarReflectionMaskedRenderList, GetVisibleMeshIndices(CamItem, EVisibleMeshList::PlanarMasked), CamItem, true, SortedIndexScratch);
	DrawMeshRenderItemBatches(PlanarReflectionMaskedRenderList, SortedIndexScratch, EMeshBatchMode::Consecutive, CamItem, AssetManager, Params);
}

void Renderer::PlanarReflectionmTranslucentRenderPass(const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager, const RenderingData::CascadeShadowConstBuffer& ShadowItem, unsigned int ShadowIndex)
{
	if (!Device.IsDeviceReady()) return;		//Device 가 소실되면 이 Pass 를 건너뜀

	Device.SetCurrentRenderPass(FPRenderPassName::PlanarReflectionmTranslucentRenderPass);

	//PlanarReflection Translucent : Back to Front, 연속된 같은 Key 만 GPU Instancing
	MeshDrawParams Params;
	Params.DepthStencilState = FPDefaultAssetName::DepthStencilState_DepthWriteOff;
	Params.bComputePlanarReflection = true;
	Params.ShadowItem = &ShadowItem;
	Params.ShadowIndex = ShadowIndex;
	SortMeshIndexByDepth(PlanarReflectionmTranslucentRenderList, GetVisibleMeshIndices(CamItem, EVisibleMeshList::PlanarTranslucent), CamItem, false, SortedIndexScratch);
	DrawMeshRenderItemBatches(PlanarReflectionmTranslucentRenderList, SortedIndexScratch, EMeshBatchMode::Consecutive, CamItem, AssetManager, Params);
}

void Renderer::PlanarReflectionOpaqueSceneCaptureRenderPass(const RenderingData::SceneCaptureItem& CaptureItem, const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager)
{
	if (!Device.IsDeviceReady()) return;		//Device 가 소실되면 이 Pass 를 건너뜀

	Device.SetCurrentRenderPass(FPRenderPassName::PlanarReflectionOpaqueSceneCaptureRenderPass);

	//PlanarReflection Opaque(SceneCapture) : Front to Back, 연속된 같은 Key 만 GPU Instancing
	//Capture 에서 숨길 Actor · Capture Camera Frustum 밖 Mesh 를 먼저 제외한 뒤 정렬
	MakeVisibleMeshIndices(PlanarReflectionOpaqueRenderList, CamItem, VisibleIndexScratch);
	FilterMeshIndexByHiddenActors(PlanarReflectionOpaqueRenderList, VisibleIndexScratch, CaptureItem.HiddenActors, FilteredIndexScratch);
	SortMeshIndexByDepth(PlanarReflectionOpaqueRenderList, FilteredIndexScratch, CamItem, true, SortedIndexScratch);

	MeshDrawParams Params;
	Params.bFillSolid = bFill;		//Wireframe 디버그(Scene Capture 의 bFill)
	Params.DepthStencilState = FPDefaultAssetName::DepthStencilState_DepthOn;
	Params.bComputePlanarReflection = true;
	DrawMeshRenderItemBatches(PlanarReflectionOpaqueRenderList, SortedIndexScratch, EMeshBatchMode::Consecutive, CamItem, AssetManager, Params);
}

void Renderer::PlanarReflectionMaskedSceneCaptureRenderPass(const RenderingData::SceneCaptureItem& CaptureItem, const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager)
{
	if (!Device.IsDeviceReady()) return;		//Device 가 소실되면 이 Pass 를 건너뜀

	Device.SetCurrentRenderPass(FPRenderPassName::PlanarReflectionMaskedSceneCaptureRenderPass);

	//PlanarReflection Masked(SceneCapture) : Front to Back, 연속된 같은 Key 만 GPU Instancing
	//Capture 에서 숨길 Actor · Capture Camera Frustum 밖 Mesh 를 먼저 제외한 뒤 정렬
	MakeVisibleMeshIndices(PlanarReflectionMaskedRenderList, CamItem, VisibleIndexScratch);
	FilterMeshIndexByHiddenActors(PlanarReflectionMaskedRenderList, VisibleIndexScratch, CaptureItem.HiddenActors, FilteredIndexScratch);
	SortMeshIndexByDepth(PlanarReflectionMaskedRenderList, FilteredIndexScratch, CamItem, true, SortedIndexScratch);

	MeshDrawParams Params;
	Params.bFillSolid = bFill;		//Wireframe 디버그(Scene Capture 의 bFill)
	Params.DepthStencilState = FPDefaultAssetName::DepthStencilState_DepthOn;
	Params.bComputePlanarReflection = true;
	DrawMeshRenderItemBatches(PlanarReflectionMaskedRenderList, SortedIndexScratch, EMeshBatchMode::Consecutive, CamItem, AssetManager, Params);
}

void Renderer::PlanarReflectionmTranslucentSceneCaptureRenderPass(const RenderingData::SceneCaptureItem& CaptureItem, const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager)
{
	if (!Device.IsDeviceReady()) return;		//Device 가 소실되면 이 Pass 를 건너뜀

	Device.SetCurrentRenderPass(FPRenderPassName::PlanarReflectionmTranslucentSceneCaptureRenderPass);

	//PlanarReflection Translucent(SceneCapture) : Back to Front, 연속된 같은 Key 만 GPU Instancing
	//Capture 에서 숨길 Actor · Capture Camera Frustum 밖 Mesh 를 먼저 제외한 뒤 정렬
	MakeVisibleMeshIndices(PlanarReflectionmTranslucentRenderList, CamItem, VisibleIndexScratch);
	FilterMeshIndexByHiddenActors(PlanarReflectionmTranslucentRenderList, VisibleIndexScratch, CaptureItem.HiddenActors, FilteredIndexScratch);
	SortMeshIndexByDepth(PlanarReflectionmTranslucentRenderList, FilteredIndexScratch, CamItem, false, SortedIndexScratch);

	MeshDrawParams Params;
	Params.bFillSolid = bFill;		//Wireframe 디버그(Scene Capture 의 bFill)
	Params.DepthStencilState = FPDefaultAssetName::DepthStencilState_DepthWriteOff;
	Params.bComputePlanarReflection = true;
	DrawMeshRenderItemBatches(PlanarReflectionmTranslucentRenderList, SortedIndexScratch, EMeshBatchMode::Consecutive, CamItem, AssetManager, Params);
}

void Renderer::MeshRenderPass()
{
	if (!Device.IsDeviceReady()) return;		//Device 가 소실되면 이 Pass 를 건너뜀

	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
	std::string MeshRenderPassRT = FPDefaultAssetName::RenderTarget_MeshRenderPass;
	SceneRenderTarget = MeshRenderPassRT;		//이번 프레임의 장면 색상 RT (PostProcessRenderPass가 바꿀 수 있음)

	//BackBuffer RenderTarget / DepthStencil Default Set
	FPRenderTargetTexture2DInfo& RTInfo = AssetManager->GetBuiltInRenderTargetTexture2DInfoData(MeshRenderPassRT);
	FPRenderTargetData& RTData = AssetManager->GetRenderTargetData(MeshRenderPassRT);
	FPDepthStencilData& BackBufferDepthStencilData = AssetManager->GetDepthStencilData(FPDefaultAssetName::DepthStencil_BackBuffer);

	//MeshRenderPass RanderTarget Setting
	Device.OMSetRenderTargets(1, RTData.RenderTargetView, BackBufferDepthStencilData.DepthStencilView);
	Device.ClearRenderTargetView(RTData.RenderTargetView, (float*)&RTInfo.ClearColor);


	//상수 버퍼 14개씩 Set
	for (int i = 0; i < 14; ++i)
	{
		Device.VSSetConstantBuffers(i, 1);
		Device.PSSetConstantBuffers(i, 1);
	}

	//기하 위상 구조 설정
	Device.IASetPrimitiveTopology(Topology::TRIANGLELIST);

	//상수 버퍼 설정
	//Vertex Shader
	//MeshRenderPass에서 0번은 WVP, 1번은 ViewPort용 슬롯, 2번은 Light용 슬롯 임
	//PixelShader
	//MeshRenderPass에서 0번은 ViewPort용 슬롯


	float ViewPortTopLeftX, ViewPortTopLeftY, ViewPortWidth, ViewPortHeight;
	CalculateViewPortSize((float)RTInfo.SizeX, (float)RTInfo.SizeY, ViewPortTopLeftX, ViewPortTopLeftY, ViewPortWidth, ViewPortHeight);
	Device.SetViewPort(ViewPortTopLeftX, ViewPortTopLeftY, ViewPortWidth, ViewPortHeight, 0.0f, 1.0f);

	for (RenderingData::CameraItem& CamItem : CameraList)
	{

		//이 CamItem 시점 기준으로 Planar Reflection RT를 먼저 갱신 (MeshRenderPass의 RT/ViewPort 상태를 바꾸므로 이후 복원)
		PlanarReflectionRenderPass(CamItem);

		//Cascade Shadow Map 계산 및 Cascade별 RenderPass 호출
		std::vector<RenderingData::CascadeShadowConstBuffer>& ShadowList = MainShadowListScratch;
		UpdateCascadeShadowMaps(CamItem, ShadowList);

		//ShadowList가 비어 있어도(그림자를 가진 Light가 하나도 없어도) Opaque/Masked/Translucent/Decal이 정상적으로
		//그려지도록 기본(Shadow 없음) 경로를 보장함. CascadeShadowList(실제 등록된 Shadow Light)는 여전히 비어 있으므로
		//DrawMeshRenderItem의 ShadowIndex 조회는 안전하게 DefaultShadowMap 경로로 대체됨
		if (ShadowList.empty())
		{
			ShadowList.push_back(RenderingData::CascadeShadowConstBuffer());
		}

		Device.OMSetRenderTargets(1, RTData.RenderTargetView, BackBufferDepthStencilData.DepthStencilView);

		for (int i = 0; i < 14; ++i)
		{
			Device.VSSetConstantBuffers(i, 1);
			Device.PSSetConstantBuffers(i, 1);
		}

		Device.IASetPrimitiveTopology(Topology::TRIANGLELIST);
		Device.SetViewPort(ViewPortTopLeftX, ViewPortTopLeftY, ViewPortWidth, ViewPortHeight, 0.0f, 1.0f);

		SkyBoxRenderPass(CamItem, AssetManager);

		//Opaque/Masked : Shadow(그림자를 가진 Light)마다 1회씩 누적 (기존과 동일한 Multi-Pass 동작)
		for (size_t ShadowIndex = 0; ShadowIndex < ShadowList.size(); ++ShadowIndex)
		{
			const RenderingData::CascadeShadowConstBuffer& ShadowItem = ShadowList[ShadowIndex];

			PlanarReflectionOpaqueRenderPass(CamItem, AssetManager, ShadowItem, (unsigned int)ShadowIndex);
			OpaqueRenderPass(CamItem, AssetManager, ShadowItem, (unsigned int)ShadowIndex);

			PlanarReflectionMaskedRenderPass(CamItem, AssetManager, ShadowItem, (unsigned int)ShadowIndex);
			MaskedRenderPass(CamItem, AssetManager, ShadowItem, (unsigned int)ShadowIndex);
		}

		//Ocean : Opaque · Masked 가 끝난 뒤, Decal 이전에 그림 (Gerstner Wave 로 변형된 표면의 Depth 와 Water Stencil 을 Scene DepthStencil 에 남겨야 Decal 이 실제 수면에 투영됨)
		//Camera 당 1회, Shadow 는 첫 번째 항목 (별도 Depth PrePass 없음). Planar Reflection Capture 안에서는 Ocean 을 그리지 않음
		{
			RenderingData::CascadeShadowConstBuffer OceanShadowItem = ShadowList.empty() ? RenderingData::CascadeShadowConstBuffer() : ShadowList[0];
			OceanRenderPass(CamItem, AssetManager, OceanShadowItem, 0);
		}

		//Decal : View당 1회만, 수면 이후 Translucent 이전에 Scene Color에 합성
		//Decal은 View당 1회만 그려지므로, CSM Shadow는 첫 번째 Shadow 항목(Ocean과 동일한 방식)을 사용함
		//MSAA 프로젝트는 BackBuffer Depth가 Texture2DMS라 Decal이 그대로 읽으면 안 되므로, 먼저 1-Sample로 Resolve해 둠 (Stencil 은 Resolve 하지 않고 DecalRenderPass 의 Hardware Stencil Test 가 원본 DepthStencil 을 직접 사용)
		bool bDecalUseResolvedSceneDepth = static_cast<FPGameProjectSetting*>(FPGameInstance::Get().GetGameProjectSetting())->GetMSAA() > 1;
		if (bDecalUseResolvedSceneDepth)
		{
			ResolveDecalSceneDepth();
		}
		DecalRenderPass(CamItem, AssetManager, RTData, BackBufferDepthStencilData, ViewPortTopLeftX, ViewPortTopLeftY, ViewPortWidth, ViewPortHeight, false, ShadowList[0], 0, nullptr, bDecalUseResolvedSceneDepth);

		//ResolveDecalSceneDepth가 RT/Viewport/Topology를 Scene Color가 아닌 곳으로 바꿔 두는데, Decal이 하나도 없으면
		//DecalRenderPass가 맨 앞의 "return"으로 끝나 버려 복원하지 못한다. 그 상태로 Translucent/Effect를 그리면
		//화면에 보이지 않는 엉뚱한 RT에 그리게 되므로, Decal 유무와 무관하게 항상 Scene Color로 명시적으로 복원한다.
		Device.OMSetRenderTargets(1, RTData.RenderTargetView, BackBufferDepthStencilData.DepthStencilView);
		Device.SetViewPort(ViewPortTopLeftX, ViewPortTopLeftY, ViewPortWidth, ViewPortHeight, 0.0f, 1.0f);
		Device.IASetPrimitiveTopology(Topology::TRIANGLELIST);

		//Translucent : Shadow마다 1회씩 누적 (기존과 동일), Decal이 합성된 이후에 그려짐
		for (size_t ShadowIndex = 0; ShadowIndex < ShadowList.size(); ++ShadowIndex)
		{
			const RenderingData::CascadeShadowConstBuffer& ShadowItem = ShadowList[ShadowIndex];

			PlanarReflectionmTranslucentRenderPass(CamItem, AssetManager, ShadowItem, (unsigned int)ShadowIndex);
			TranslucentRenderPass(CamItem, AssetManager, ShadowItem, (unsigned int)ShadowIndex);
		}

		//Effect(빌보드) : 카메라당 1회만 수행 (Cascade/Shadow 당 중복 그리지 않음)
		EffectRenderPass(CamItem, AssetManager);

		Device.ResolveRenderTarget(RTInfo.RenderTragetFormat, RTData.Texture, RTData.ResolveTexture);

		ClearCascadeShadowMaps();
	}

	Quad2DRenderPass(MeshRenderPassRT);

	Device.OMSetBlendState(AssetManager->GetBlendStateData(FPDefaultAssetName::BlendState_Default).BlendStateData);

	//Frustum Culling 통계 Log (기본 꺼짐) : 약 60 Frame 마다 1회
	if (bLogFrustumCullingStats && ++FrustumCullingStatsLogFrame >= 60)
	{
		FrustumCullingStatsLogFrame = 0;
		std::cout << "[FrustumCulling] View " << FrustumCullingStats.ViewCount
			<< " | Total " << FrustumCullingStats.TotalMeshCount
			<< " Tested " << FrustumCullingStats.TestedMeshCount
			<< " Culled " << FrustumCullingStats.CulledMeshCount
			<< " Visible " << FrustumCullingStats.VisibleMeshCount
			<< " Excluded " << FrustumCullingStats.ExcludedMeshCount
			<< " | Batch " << FrustumCullingStats.MeshBatchCount
			<< " Instance " << FrustumCullingStats.MeshInstanceCount << "\n";

		//Ocean Tile 통계 : Main Camera View 와 SceneCapture View 를 구분 (Active 는 플레이어 기준 거리 상태, Culled 는 View 별 Frustum 결과)
		std::cout << "[OceanTile] Main : Tile " << OceanTileStatsMain.TileCount
			<< " Active " << OceanTileStatsMain.ActiveTileCount
			<< " FrustumCulled " << OceanTileStatsMain.FrustumCulledTileCount
			<< " Visible " << OceanTileStatsMain.VisibleTileCount
			<< " Draw " << OceanTileStatsMain.OceanDrawCallCount
			<< " Instance " << OceanTileStatsMain.OceanInstanceCount
			<< " Triangle " << OceanTileStatsMain.OceanTriangleCount
			<< " | Capture : FrustumCulled " << OceanTileStatsCapture.FrustumCulledTileCount
			<< " Visible " << OceanTileStatsCapture.VisibleTileCount
			<< " Draw " << OceanTileStatsCapture.OceanDrawCallCount << "\n";
	}
}


void Renderer::GizmoRenderPass()
{
	if (!Device.IsDeviceReady()) return;		//Device 가 소실되면 이 Pass 를 건너뜀

	//그릴 Gizmo가 하나도 없으면 이전 Pass가 이미 BackBuffer에 그려 둔 결과가 그대로 최종 화면이므로
	//RT 바인딩/상태 설정/Resolve를 전혀 수행하지 않음 (Quad2DRenderPass 재호출도 불필요)
	if (GizmoRenderList.IsEmpty()) { return; }

	Device.SetCurrentRenderPass(FPRenderPassName::GizmoRenderPass);

	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
	std::string RenderPassRT = SceneRenderTarget;		//Mesh RT, PostProcess가 적용됐다면 PostProcess RT

	//BackBuffer RenderTarget / DepthStencil Default Set
	FPRenderTargetTexture2DInfo& RTInfo = AssetManager->GetBuiltInRenderTargetTexture2DInfoData(RenderPassRT);
	FPRenderTargetData& RTData = AssetManager->GetRenderTargetData(RenderPassRT);
	FPDepthStencilData& BackBufferDepthStencilData = AssetManager->GetDepthStencilData(FPDefaultAssetName::DepthStencil_BackBuffer);

	//MeshRenderPass RanderTarget Setting
	Device.OMSetRenderTargets(1, RTData.RenderTargetView, BackBufferDepthStencilData.DepthStencilView);

	//상수 버퍼 14개씩 Set
	for (int i = 0; i < 14; ++i)
	{
		Device.VSSetConstantBuffers(i, 1);
		Device.PSSetConstantBuffers(i, 1);
	}

	//Depth Dtencill 상태 설정
	FPDepthStencilStateData& DepthStencilStateData = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager())->GetDepthStencilStateData(ZEnable ? FPDefaultAssetName::DepthStencilState_DepthOn : FPDefaultAssetName::DepthStencilState_DepthOff);
	Device.OMSetDepthStencilState(DepthStencilStateData.DepthStencilData);

	//렌더링 모드 전환
	SetRasterizerState(AssetManager, bFill, bCull);

	//기하 위상 구조 설정
	Device.IASetPrimitiveTopology(Topology::LINELIST);

	//상수 버퍼 설정
	//Vertex Shader
	//MeshRenderPass에서 0번은 WVP, 1번은 ViewPort용 슬롯 임
	//Slot is the absolute register number (b#) in all passes: b0 Object, b1 ViewPort, b2 Light / NormalDebug

	//PixelShader
	//MeshRenderPass에서 0번은 ViewPort용 슬롯


	RenderingData::MVPConstBuffer MVPCB;

	float ViewPortTopLeftX, ViewPortTopLeftY, ViewPortWidth, ViewPortHeight;
	CalculateViewPortSize((float)RTInfo.SizeX, (float)RTInfo.SizeY, ViewPortTopLeftX, ViewPortTopLeftY, ViewPortWidth, ViewPortHeight);
	Device.SetViewPort(ViewPortTopLeftX, ViewPortTopLeftY, ViewPortWidth, ViewPortHeight, 0.0f, 1.0f);

	for (RenderingData::CameraItem& CamItem : CameraList)
	{
		for (const RenderingData::GizmoRenderItem& RenderItem : GizmoRenderList)
		{
			std::tuple<void*, void*, void*> VertexShaderData = AssetManager->GetVertexShader(RenderItem.VertexShaderPath);
			std::pair<void*, void*> PixelShaderData = AssetManager->GetPixelShader(RenderItem.PixelShaderPath);

			//입력 레이아웃 설정
			Device.IASetInputLayout(std::get<2>(VertexShaderData));

			//Shader 설정
			Device.VSSetShader(std::get<0>(VertexShaderData));
			Device.PSSetShader(std::get<0>(PixelShaderData));

			//Shader ConstBuffer 갱신

			//vertex
			for (FPConstantBufferInfo ConstantBufferInfo : RenderItem.VertexConstBuffer.ConstantBuffers)
			{
				unsigned int Slot = ConstantBufferInfo.Slot;
				size_t Offset = ConstantBufferInfo.Offset;
				size_t Size = ConstantBufferInfo.Size;

				Device.UpdateVertexShaderSubresource(Slot, RenderItem.VertexConstBuffer.Buffer.data(), static_cast<UINT>(Offset), static_cast<UINT>(Size));
			}

			//Pixel
			for (FPConstantBufferInfo ConstantBufferInfo : RenderItem.PixelConstBuffer.ConstantBuffers)
			{
				unsigned int Slot = ConstantBufferInfo.Slot;
				size_t Offset = ConstantBufferInfo.Offset;
				size_t Size = ConstantBufferInfo.Size;

				Device.UpdatePixelShaderSubresource(Slot, RenderItem.PixelConstBuffer.Buffer.data(), static_cast<UINT>(Offset), static_cast<UINT>(Size));
			}

			FPVertexBufferData PositionVB = AssetManager->GetPositionVertexBuffer(RenderItem.MeshPath);
			FPVertexBufferData ColorVB = AssetManager->GetColorVertexBuffer(RenderItem.MeshPath);

			//HLSL은 열벡터 기준이므로 HLSL에서는 연산을 반대로 할 것
			MVPCB.WorldMatrix = ((RenderItem.Scale) * (RenderItem.Rotation) * (RenderItem.Location)).Matrix;
			MVPCB.InverseWorldMatrix = DirectX::XMMatrixInverse(nullptr, MVPCB.WorldMatrix);
			MVPCB.TranseposeWorldMatrix = DirectX::XMMatrixTranspose(MVPCB.WorldMatrix);
			MVPCB.InverseTranseposeWorldMatrix = DirectX::XMMatrixTranspose(MVPCB.InverseWorldMatrix);

			MVPCB.ViewMatrix = (CamItem.View).Matrix;
			MVPCB.InverseViewMatrix = DirectX::XMMatrixInverse(nullptr, MVPCB.ViewMatrix);
			MVPCB.TranseposeViewMatrix = DirectX::XMMatrixTranspose(MVPCB.ViewMatrix);
			MVPCB.InverseTranseposeViewMatrix = DirectX::XMMatrixTranspose(MVPCB.InverseViewMatrix);

			MVPCB.ProjMatrix = (CamItem.Projection).Matrix;
			MVPCB.InverseProjMatrix = DirectX::XMMatrixInverse(nullptr, MVPCB.ProjMatrix);
			MVPCB.TranseposeProjMatrix = DirectX::XMMatrixTranspose(MVPCB.ProjMatrix);
			MVPCB.InverseTranseposeProjMatrix = DirectX::XMMatrixTranspose(MVPCB.InverseProjMatrix);

			MVPCB.WVMatrix = MVPCB.WorldMatrix * MVPCB.ViewMatrix;
			MVPCB.InverseWVMatrix = DirectX::XMMatrixInverse(nullptr, MVPCB.WVMatrix);
			MVPCB.TranseposeWVMatrix = DirectX::XMMatrixTranspose(MVPCB.WVMatrix);
			MVPCB.InverseTranseposeWVMatrix = DirectX::XMMatrixTranspose(MVPCB.InverseWVMatrix);

			MVPCB.WVPMatrix = MVPCB.WorldMatrix * MVPCB.ViewMatrix * MVPCB.ProjMatrix;
			MVPCB.InverseWVPMatrix = DirectX::XMMatrixInverse(nullptr, MVPCB.WVPMatrix);
			MVPCB.TranseposeWVPMatrix = DirectX::XMMatrixTranspose(MVPCB.WVPMatrix);
			MVPCB.InverseTranseposeWVPMatrix = DirectX::XMMatrixTranspose(MVPCB.InverseWVPMatrix);

			//Object 상수 버퍼 갱신
			Device.UpdateVertexShaderSubresource(0, reinterpret_cast<const uint8_t*>(&MVPCB), 0, 1280);
			RenderingData::ClipPlanarReflectionConstBuffer ClipCB;
			Device.UpdateVertexShaderSubresource(13, reinterpret_cast<const uint8_t*>(&ClipCB), 0, sizeof(RenderingData::ClipPlanarReflectionConstBuffer));

			Device.IASetVertexBuffers(0, 1, PositionVB.VertexBuffer, &(PositionVB.Stride), &(PositionVB.Offset));
			Device.IASetVertexBuffers(2, 1, ColorVB.VertexBuffer, &(ColorVB.Stride), &(ColorVB.Offset));

			Device.Draw(PositionVB.VB_Cnt, 0);																		//Draw Call
		}

		Device.ResolveRenderTarget(RTInfo.RenderTragetFormat, RTData.Texture, RTData.ResolveTexture);
	}

	Quad2DRenderPass(RenderPassRT);

	Device.OMSetBlendState(AssetManager->GetBlendStateData(FPDefaultAssetName::BlendState_Default).BlendStateData);
}

//현재 View 에서 그릴 Ocean Tile 을 모음 (최대 9개 : 고정 배열이라 동적 할당 없음)
//Frustum 은 CameraItem 이 이미 가지고 있는 공용 Frustum 을 그대로 사용하며, Ocean 에서 다시 계산하거나 여유 공간을 중복 적용하지 않음
//Tile 의 bActive 는 플레이어 기준 거리 상태일 뿐이며, 카메라 방향에 따라 Inactive Tile 이 화면에 필요할 수 있으므로 View 의 가시성 검사 결과를 우선함
void Renderer::MakeVisibleOceanTileIndices(const RenderingData::OceanRenderItem& RenderItem, const RenderingData::CameraItem& CamItem, std::array<unsigned int, MaxOceanTiles>& OutIndices, unsigned int& OutCount)
{
	OutCount = 0;

	//Culling 이 꺼져 있거나 Frustum 이 유효하지 않으면 Pool 의 Tile 을 모두 제출 (잘못된 Frustum 으로 바다가 사라지지 않게)
	const bool bCullTiles = CamItem.FrustumCullingSettings.bEnabled && CamItem.Frustum.bValid;

	for (unsigned int i = 0; i < MaxOceanTiles; ++i)
	{
		if (bCullTiles && !IsBoundsVisible(RenderItem.Tiles[i].WorldBounds, CamItem.Frustum)) { continue; }

		OutIndices[OutCount++] = i;
	}
}

//Ocean 전용 RenderItem 1개를 GPU Instancing 으로 그림 (DrawMeshRenderItem과 동일한 패턴 + IBL/CSM Shadow까지 Set)
//PBR 라이팅을 쓰므로 SkyLight 환경맵/IBL(Irradiance, Prefiltered, BRDF_LUT)과 CSM Shadow를 Mesh와 동일하게 바인딩
//공용 리소스(Shader · Material · OceanConstructBuffer · Texture · Sampler · 공용 Mesh)는 한 번만 바인딩하고, Tile 마다 다른 MVP 만 StructuredBuffer(t120)로 전달함
void Renderer::DrawOceanInstancedRenderItem(const RenderingData::OceanRenderItem& RenderItem, const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager, const RenderingData::CascadeShadowConstBuffer& ShadowItem, unsigned int ShadowIndex, RenderingData::FPOceanTileStats& Stats)
{
	//현재 View 에서 필요한 Tile 만 Instance 로 만듦
	std::array<unsigned int, MaxOceanTiles> VisibleTileIndices;
	unsigned int VisibleTileCount = 0;
	MakeVisibleOceanTileIndices(RenderItem, CamItem, VisibleTileIndices, VisibleTileCount);

	Stats.FrustumCulledTileCount += MaxOceanTiles - VisibleTileCount;
	Stats.VisibleTileCount += VisibleTileCount;

	//보이는 Tile 이 없으면 DrawCall 을 만들지 않음
	if (VisibleTileCount == 0) { return; }

	//Material이 TwoSided가 아니면 Back Face Culling (Mesh와 동일한 규칙)
	SetRasterizerState(AssetManager, true, !(RenderItem.TwoSided));
	//SetRasterizerState(AssetManager, false, !(RenderItem.TwoSided));

	//Material이 정의한 DepthStencilState/BlendState 적용 (ZEnable이 꺼져있으면 디버그용으로 Depth Test 끔)
	//Ocean Component 에 StencilMask 가 지정돼 있으면 Depth 를 기록하면서 그 Bit 만 Stencil 에 기록 (Depth Test 를 통과한 Pixel 만. Front · Back Face 모두 같은 규칙. 다른 Bit 는 보존)
	//StencilMask 가 0 이면 Stencil 을 기록하지 않는 기존 State 를 사용
	if (ZEnable && RenderItem.StencilMask != 0)
	{
		FPDepthStencilStateData& StencilWriteStateData = AssetManager->GetDepthOnStencilWriteState(RenderItem.StencilMask);
		Device.OMSetDepthStencilState(StencilWriteStateData.DepthStencilData, RenderItem.StencilMask);
	}
	else
	{
		FPDepthStencilStateData& DepthStencilStateData = AssetManager->GetDepthStencilStateData(ZEnable ? FPDefaultAssetName::DepthStencilState_DepthOn : FPDefaultAssetName::DepthStencilState_DepthOff);
		Device.OMSetDepthStencilState(DepthStencilStateData.DepthStencilData, 0);
	}

	FPBlendStateData& BlendStateData = AssetManager->GetBlendStateData(RenderItem.BlendState);
	Device.OMSetBlendState(BlendStateData.BlendStateData);

	std::tuple<void*, void*, void*> VertexShaderData = AssetManager->GetVertexShader(RenderItem.VertexShaderPath);
	std::pair<void*, void*> PixelShaderData = AssetManager->GetPixelShader(RenderItem.PixelShaderPath);

	//입력 레이아웃 설정
	Device.IASetInputLayout(std::get<2>(VertexShaderData));

	//Shader 연결
	Device.VSSetShader(std::get<0>(VertexShaderData));
	Device.PSSetShader(std::get<0>(PixelShaderData));

	//Shader ConstBuffer 연결 (Material Reflection 기반)

	//vertex
	for (FPConstantBufferInfo ConstantBufferInfo : RenderItem.VertexConstBuffer.ConstantBuffers)
	{
		unsigned int Slot = ConstantBufferInfo.Slot;
		size_t Offset = ConstantBufferInfo.Offset;
		size_t Size = ConstantBufferInfo.Size;

		Device.UpdateVertexShaderSubresource(Slot, RenderItem.VertexConstBuffer.Buffer.data(), static_cast<UINT>(Offset), static_cast<UINT>(Size));
	}

	//Pixel
	for (FPConstantBufferInfo ConstantBufferInfo : RenderItem.PixelConstBuffer.ConstantBuffers)
	{
		unsigned int Slot = ConstantBufferInfo.Slot;
		size_t Offset = ConstantBufferInfo.Offset;
		size_t Size = ConstantBufferInfo.Size;

		Device.UpdatePixelShaderSubresource(Slot, RenderItem.PixelConstBuffer.Buffer.data(), static_cast<UINT>(Offset), static_cast<UINT>(Size));
	}

	//Texture 연결 (WaterBumpTex 등, Material Reflection으로 수집된 리소스)
	const std::vector<FPReflectionResourceInfo>& Resources = RenderItem.Resources;

	for (const FPReflectionResourceInfo& TextureItem : Resources)
	{
		void* TextureData = nullptr;
		if (TextureItem.TextureType == Texture2D) { TextureData = AssetManager->GetTextureData(TextureItem.AssetName).ShaderResourceView; }
		if (TextureItem.TextureType == Texture2DArray) { TextureData = AssetManager->GetTextureArrayData(TextureItem.AssetName).TextureArraySRV; }
		if (TextureItem.TextureType == RenderTargetTexture2D) { TextureData = AssetManager->GetRenderTargetData(TextureItem.AssetName).ShaderResourceView; }
		if (TextureItem.TextureType == DepthStencilTexture2D) { TextureData = AssetManager->GetDepthStencilData(TextureItem.AssetName).ShaderResourceView; }
		if (TextureItem.TextureType == StencilTexture2D) { TextureData = AssetManager->GetDepthStencilData(TextureItem.AssetName).StencilShaderResourceView; }
		if (TextureItem.TextureType == CubeMap) { TextureData = AssetManager->GetTextureData(TextureItem.AssetName).ShaderResourceView; }

		Device.PSSetShaderResources(TextureItem.Slot, 1, TextureData);
	}

	//Sampler 연결
	const std::vector<FPReflectionSamplerInfo>& Samplers = RenderItem.Samplers;

	for (const FPReflectionSamplerInfo& SamplerItem : Samplers)
	{
		Device.PSSetSamplers(SamplerItem.Slot, 1, AssetManager->GetSamplerStateData(SamplerItem.SamplerType).SamplerStateData);
	}

	//SkyLight 환경맵 텍스처/샘플러 바인딩 (EnvTex : t127, EnvSampler : s15)
	void* EnvTextureData = nullptr;
	if (!FPSkyLightList.IsEmpty() && AssetManager->HasTextureData(FPSkyLightList[0].SphereMap))
	{
		EnvTextureData = AssetManager->GetTextureData(FPSkyLightList[0].SphereMap).ShaderResourceView;
	}
	Device.PSSetShaderResources(127, 1, EnvTextureData);
	Device.PSSetSamplers(15, 1, AssetManager->GetSamplerStateData(FPDefaultAssetName::SamplerState_TriLinearSphereMap).SamplerStateData);

	//IBL IrradianceMap(t126) / PrefilteredMap(t125) : SphereMap으로부터 생성된 결과, 없으면(굽기 전) null 바인딩
	void* IrradianceTextureData = nullptr;
	void* PrefilteredTextureData = nullptr;
	if (!FPSkyLightList.IsEmpty())
	{
		if (AssetManager->HasRenderTargetData(FPSkyLightList[0].IrradianceMap))
		{
			IrradianceTextureData = AssetManager->GetRenderTargetData(FPSkyLightList[0].IrradianceMap).ShaderResourceView;
		}
		if (AssetManager->HasMipChainRenderTargetData(FPSkyLightList[0].PrefilteredMap))
		{
			PrefilteredTextureData = AssetManager->GetMipChainRenderTargetData(FPSkyLightList[0].PrefilteredMap).ShaderResourceView;
		}
	}
	Device.PSSetShaderResources(126, 1, IrradianceTextureData);
	Device.PSSetShaderResources(125, 1, PrefilteredTextureData);

	//IBL BRDF_LUT(t124) : 엔진 초기화 시점에 한 번만 구워지는 전역 리소스
	void* BRDFLUTTextureData = nullptr;
	if (AssetManager->HasRenderTargetData(FPDefaultAssetName::RenderTarget_BRDFLUT))
	{
		BRDFLUTTextureData = AssetManager->GetRenderTargetData(FPDefaultAssetName::RenderTarget_BRDFLUT).ShaderResourceView;
	}
	Device.PSSetShaderResources(124, 1, BRDFLUTTextureData);
	Device.PSSetSamplers(14, 1, AssetManager->GetSamplerStateData(FPDefaultAssetName::SamplerState_TriLinearClamp).SamplerStateData);

	//CSM 깊이맵/그림자맵/샘플러 Set (b13, CascadeShadowMap : t123, ShadowSampler : s13)
	void* CSMTextureData = nullptr;
	if (ShadowIndex < CascadeShadowList.GetValidCount() && AssetManager->HasDepthStencilArrayData(CascadeShadowList[ShadowIndex].CascadeShadowMapName))
	{
		CSMTextureData = AssetManager->GetDepthStencilArrayData(CascadeShadowList[ShadowIndex].CascadeShadowMapName).ShaderResourceView;
	}
	else if (AssetManager->HasDepthStencilArrayData(FPDefaultAssetName::DepthStencilArray_DefaultShadowMap))
	{
		//ShadowMap이 없거나 Shadow를 그리는 오브젝트가 없어 ShadowMap이 생성되지 않은 경우, t123에 Null SRV가 바인딩되지 않도록 Engine DefaultShadowMap으로 대체
		CSMTextureData = AssetManager->GetDepthStencilArrayData(FPDefaultAssetName::DepthStencilArray_DefaultShadowMap).ShaderResourceView;
	}
	Device.UpdatePixelShaderSubresource(13, reinterpret_cast<const uint8_t*>(&ShadowItem), 0, sizeof(RenderingData::CascadeShadowConstBuffer));
	Device.PSSetShaderResources(123, 1, CSMTextureData);
	Device.PSSetSamplers(13, 1, AssetManager->GetSamplerStateData(FPDefaultAssetName::SamplerState_ShadowComparison).SamplerStateData);

	//Ocean 자신이 반사면으로서 소비하는 Planar Reflection (반사 컴포넌트가 ReflectionTex/ReflectionWeight를 공급, b13/b12)
	float OceanReflectionWeight = 0.0f;
	float OceanFresnelBias = 0.0f;
	FPMatrix OceanReflectionViewProj = ComputePlanarReflectionViewProj(RenderItem.Resources, CamItem, AssetManager, OceanReflectionWeight, OceanFresnelBias);

	RenderingData::ClipPlanarReflectionConstBuffer OceanClipCB;
	OceanClipCB.ReflectionViewProj = OceanReflectionViewProj;
	OceanClipCB.ReflectionWeight = OceanReflectionWeight;
	OceanClipCB.FresnelBias = OceanFresnelBias;
	Device.UpdateVertexShaderSubresource(13, reinterpret_cast<const uint8_t*>(&OceanClipCB), 0, sizeof(RenderingData::ClipPlanarReflectionConstBuffer));

	//Pixel Shader는 CascadeShadowConstBuffer가 이미 b13을 쓰므로 PS에는 b12로 바인딩
	Device.UpdatePixelShaderSubresource(12, reinterpret_cast<const uint8_t*>(&OceanClipCB), 0, sizeof(RenderingData::ClipPlanarReflectionConstBuffer));


	//Ocean 전용 Wave/WaterBump/DeltaTime 상수버퍼 (b4) : Wave / WaterBump / SurfaceReference 를 포함하며 OceanWave.hlsli 의 register(b4) 와 레이아웃이 같음 (모든 Tile 공용)
	Device.UpdateVertexShaderSubresource(4, reinterpret_cast<const uint8_t*>(&(RenderItem.OceanBuffer)), 0, sizeof(OceanConstructBuffer));
	Device.UpdatePixelShaderSubresource(4, reinterpret_cast<const uint8_t*>(&(RenderItem.OceanBuffer)), 0, sizeof(OceanConstructBuffer));

	//Tile 별 MVP : 현재 View(CamItem) 기준으로 보이는 Tile 의 WorldMatrix 만 계산해 기존 Mesh 의 MVP StructuredBuffer(t120)를 재사용 (Ocean 전용 Buffer · Slot 없음)
	for (unsigned int i = 0; i < VisibleTileCount; ++i)
	{
		OceanInstanceMVPScratch[i] = ComputeMVPConstBuffer(RenderItem.Tiles[VisibleTileIndices[i]].WorldMatrix, CamItem);
	}
	AssetManager->MakeStructuredBuffer(FPDefaultAssetName::StructuredBuffer_MeshMVP, (void*)OceanInstanceMVPScratch.data(), (unsigned int)sizeof(RenderingData::MVPConstBuffer), VisibleTileCount);

	void* MVPSRV = AssetManager->GetStructuredBufferData(FPDefaultAssetName::StructuredBuffer_MeshMVP).ShaderResourceView;
	Device.VSSetShaderResources(FPShaderSlot::SB_MeshMVP, 1, MVPSRV);
	Device.PSSetShaderResources(FPShaderSlot::SB_MeshMVP, 1, MVPSRV);

	//MakeOceanGrid로 만들어진 공용 격자 Mesh (Position + UV) : Tile 마다 Buffer 를 만들지 않음
	FPVertexBufferData PositionVB = AssetManager->GetPositionVertexBuffer(RenderItem.MeshPath);
	FPVertexBufferData UVVB = AssetManager->GetUVVertexBuffer(RenderItem.MeshPath);
	FPIndexBufferData IndexB = AssetManager->GetIndexBuffer(RenderItem.MeshPath);

	Device.IASetVertexBuffers(0, 1, PositionVB.VertexBuffer, &(PositionVB.Stride), &(PositionVB.Offset));
	Device.IASetVertexBuffers(3, 1, UVVB.VertexBuffer, &(UVVB.Stride), &(UVVB.Offset));
	Device.IASetIndexBuffers(IndexB.IndexBuffer, IndexB.Offset);

	Device.DrawIndexedInstanced(IndexB.Index_Cnt, VisibleTileCount, 0, 0, 0);														//Draw Call (보이는 Tile 이 1~9개여도 1회)

	//통계
	++Stats.OceanDrawCallCount;
	Stats.OceanInstanceCount += VisibleTileCount;
	Stats.OceanTriangleCount += static_cast<unsigned long long>(IndexB.Index_Cnt / 3) * VisibleTileCount;

	//t120 은 다른 RenderPass(Mesh · Decal · Shadow)도 쓰는 Slot 이므로 Ocean 이 바인딩한 StructuredBuffer 를 해제
	Device.VSSetShaderResources(FPShaderSlot::SB_MeshMVP, 1, nullptr);
	Device.PSSetShaderResources(FPShaderSlot::SB_MeshMVP, 1, nullptr);
}

//Ocean RenderPass : MeshRenderPass / SceneCaptureRenderPass에서 기존 Mesh들을 모두 그린 뒤 1회만 호출됨
//PlanarReflectionRenderPass(Capture RT)에서는 호출하지 않음
//ShadowIndex 가 (unsigned int)-1 이면 SceneCapture View (Main Camera 와 통계를 구분)
void Renderer::OceanRenderPass(const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager, const RenderingData::CascadeShadowConstBuffer& ShadowItem, unsigned int ShadowIndex)
{
	if (!Device.IsDeviceReady()) return;		//Device 가 소실되면 이 Pass 를 건너뜀

	Device.SetCurrentRenderPass(FPRenderPassName::OceanRenderPass);

	//Ocean 은 Geometry Shader 를 쓰지 않으므로 Cascade Shadow Pass 가 남긴 GS 를 해제 (보이는 Tile 이 0개여도 유지)
	Device.ResetGeometryShader();

	//Ocean 도 Frame 공용 Light / SkyLight 를 사용
	if (!OceanRenderList.IsEmpty()) BindGlobalLightingResources();

	RenderingData::FPOceanTileStats& Stats = (ShadowIndex == (unsigned int)-1) ? OceanTileStatsCapture : OceanTileStatsMain;

	for (const RenderingData::OceanRenderItem& RenderItem : OceanRenderList)
	{
		DrawOceanInstancedRenderItem(RenderItem, CamItem, AssetManager, ShadowItem, ShadowIndex, Stats);
	}
}

void Renderer::NormalRenderPass()
{
	if (!Device.IsDeviceReady()) return;		//Device 가 소실되면 이 Pass 를 건너뜀

	if (!bNormal) return;

	Device.SetCurrentRenderPass(FPRenderPassName::NormalRenderPass);

	//BackBuffer RenderTarget / DepthStencil Default Set
	FPDepthStencilData& BackBufferDepthStencilData = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager())->GetDepthStencilData(FPDefaultAssetName::DepthStencil_BackBuffer);
	Device.OMSetBackBufferRenderTargets(1, BackBufferDepthStencilData.DepthStencilView);

	//상수 버퍼 14개씩 Set
	for (int i = 0; i < 14; ++i)
	{
		Device.VSSetConstantBuffers(i, 1);
		Device.PSSetConstantBuffers(i, 1);
	}

	//Depth Dtencill 상태 설정
	FPDepthStencilStateData& DepthStencilStateData = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager())->GetDepthStencilStateData(ZEnable ? FPDefaultAssetName::DepthStencilState_DepthOn : FPDefaultAssetName::DepthStencilState_DepthOff);
	Device.OMSetDepthStencilState(DepthStencilStateData.DepthStencilData);

	//렌더링 모드 전환
	SetRasterizerState(static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager()), bFill, bCull);

	//기하 위상 구조 설정
	Device.IASetPrimitiveTopology(Topology::LINELIST);

	//상수 버퍼 설정
	//Vertex Shader
	//MeshRenderPass에서 0번은 WVP, 1번은 ViewPort용 슬롯 임
	//Slot is the absolute register number (b#) in all passes: b0 Object, b1 ViewPort, b2 Light / NormalDebug

	//PixelShader
	//MeshRenderPass에서 0번은 ViewPort용 슬롯


	RenderingData::MVPConstBuffer MVPCB;

	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
	FPDepthStencilInfo& BackBufferDepthStencilInfo = AssetManager->GetBuiltInDepthStencilInfoData(FPDefaultAssetName::DepthStencil_BackBuffer);
	float ViewPortTopLeftX, ViewPortTopLeftY, ViewPortWidth, ViewPortHeight;
	CalculateViewPortSize((float)BackBufferDepthStencilInfo.SizeX, (float)BackBufferDepthStencilInfo.SizeY, ViewPortTopLeftX, ViewPortTopLeftY, ViewPortWidth, ViewPortHeight);
	Device.SetViewPort(ViewPortTopLeftX, ViewPortTopLeftY, ViewPortWidth, ViewPortHeight, 0.0f, 1.0f);

	for (RenderingData::CameraItem& CamItem : CameraList)
	{
		for (const RenderingData::NormalRenderItem& RenderItem : NormalRenderList)
		{
			std::tuple<void*, void*, void*> VertexShaderData = AssetManager->GetVertexShader(RenderItem.VertexShaderPath);
			std::pair<void*, void*> PixelShaderData = AssetManager->GetPixelShader(RenderItem.PixelShaderPath);

			//입력 레이아웃 설정
			Device.IASetInputLayout(std::get<2>(VertexShaderData));

			//Shader 설정
			Device.VSSetShader(std::get<0>(VertexShaderData));
			Device.PSSetShader(std::get<0>(PixelShaderData));

			//Shader ConstBuffer 갱신

			//vertex
			for (FPConstantBufferInfo ConstantBufferInfo : RenderItem.VertexConstBuffer.ConstantBuffers)
			{
				unsigned int Slot = ConstantBufferInfo.Slot;
				size_t Offset = ConstantBufferInfo.Offset;
				size_t Size = ConstantBufferInfo.Size;

				Device.UpdateVertexShaderSubresource(Slot, RenderItem.VertexConstBuffer.Buffer.data(), static_cast<UINT>(Offset), static_cast<UINT>(Size));
			}

			//Pixel
			for (FPConstantBufferInfo ConstantBufferInfo : RenderItem.PixelConstBuffer.ConstantBuffers)
			{
				unsigned int Slot = ConstantBufferInfo.Slot;
				size_t Offset = ConstantBufferInfo.Offset;
				size_t Size = ConstantBufferInfo.Size;

				Device.UpdatePixelShaderSubresource(Slot, RenderItem.PixelConstBuffer.Buffer.data(), static_cast<UINT>(Offset), static_cast<UINT>(Size));
			}

			FPVertexBufferData PositionVB = AssetManager->GetPositionVertexBuffer(RenderItem.MeshPath);
			FPVertexBufferData NormalVB = AssetManager->GetNormalVertexBuffer(RenderItem.MeshPath);
			FPIndexBufferData IndexB = AssetManager->GetIndexBuffer(RenderItem.MeshPath);

			//HLSL은 열벡터 기준이므로 HLSL에서는 연산을 반대로 할 것
			MVPCB.WorldMatrix = ((RenderItem.Scale) * (RenderItem.Rotation) * (RenderItem.Location)).Matrix;
			MVPCB.InverseWorldMatrix = DirectX::XMMatrixInverse(nullptr, MVPCB.WorldMatrix);
			MVPCB.TranseposeWorldMatrix = DirectX::XMMatrixTranspose(MVPCB.WorldMatrix);
			MVPCB.InverseTranseposeWorldMatrix = DirectX::XMMatrixTranspose(MVPCB.InverseWorldMatrix);

			MVPCB.ViewMatrix = (CamItem.View).Matrix;
			MVPCB.InverseViewMatrix = DirectX::XMMatrixInverse(nullptr, MVPCB.ViewMatrix);
			MVPCB.TranseposeViewMatrix = DirectX::XMMatrixTranspose(MVPCB.ViewMatrix);
			MVPCB.InverseTranseposeViewMatrix = DirectX::XMMatrixTranspose(MVPCB.InverseViewMatrix);

			MVPCB.ProjMatrix = (CamItem.Projection).Matrix;
			MVPCB.InverseProjMatrix = DirectX::XMMatrixInverse(nullptr, MVPCB.ProjMatrix);
			MVPCB.TranseposeProjMatrix = DirectX::XMMatrixTranspose(MVPCB.ProjMatrix);
			MVPCB.InverseTranseposeProjMatrix = DirectX::XMMatrixTranspose(MVPCB.InverseProjMatrix);

			MVPCB.WVMatrix = MVPCB.WorldMatrix * MVPCB.ViewMatrix;
			MVPCB.InverseWVMatrix = DirectX::XMMatrixInverse(nullptr, MVPCB.WVMatrix);
			MVPCB.TranseposeWVMatrix = DirectX::XMMatrixTranspose(MVPCB.WVMatrix);
			MVPCB.InverseTranseposeWVMatrix = DirectX::XMMatrixTranspose(MVPCB.InverseWVMatrix);

			MVPCB.WVPMatrix = MVPCB.WorldMatrix * MVPCB.ViewMatrix * MVPCB.ProjMatrix;
			MVPCB.InverseWVPMatrix = DirectX::XMMatrixInverse(nullptr, MVPCB.WVPMatrix);
			MVPCB.TranseposeWVPMatrix = DirectX::XMMatrixTranspose(MVPCB.WVPMatrix);
			MVPCB.InverseTranseposeWVPMatrix = DirectX::XMMatrixTranspose(MVPCB.InverseWVPMatrix);

			//Object 상수 버퍼 갱신
			Device.UpdateVertexShaderSubresource(0, reinterpret_cast<const uint8_t*>(&MVPCB), 0, 1280);
			RenderingData::ClipPlanarReflectionConstBuffer ClipCB;
			Device.UpdateVertexShaderSubresource(13, reinterpret_cast<const uint8_t*>(&ClipCB), 0, sizeof(RenderingData::ClipPlanarReflectionConstBuffer));

			Device.IASetVertexBuffers(0, 1, PositionVB.VertexBuffer, &(PositionVB.Stride), &(PositionVB.Offset));
			Device.IASetVertexBuffers(1, 1, NormalVB.VertexBuffer, &(NormalVB.Stride), &(NormalVB.Offset));
			Device.IASetIndexBuffers(IndexB.IndexBuffer, IndexB.Offset);

			Device.DrawInstanced(2, PositionVB.VB_Cnt, 0, 0);																		//Draw Call
		}
	}
}

void Renderer::DrawWidgetItem(const RenderingData::WidgetDrawItem& Item, FPAssetManager* AssetManager, float CanvasWidth, float CanvasHeight)
{
	//FPImage Material의 BlendState 적용 (보통 BS_FX_ALPHA)
	FPBlendStateData& BlendStateData = AssetManager->GetBlendStateData(Item.BlendState);
	Device.OMSetBlendState(BlendStateData.BlendStateData);

	std::tuple<void*, void*, void*> VertexShaderData = AssetManager->GetVertexShader(Item.VertexShaderPath);
	Device.IASetInputLayout(std::get<2>(VertexShaderData));
	Device.VSSetShader(std::get<0>(VertexShaderData));

	std::pair<void*, void*> PixelShaderData = AssetManager->GetPixelShader(Item.PixelShaderPath);
	Device.PSSetShader(std::get<0>(PixelShaderData));

	//Widget의 World, Canvas 크기 기준 Ortho(View는 Identity) : MakeQuad2DMVP와 동일한 규약, World만 Widget별로 다름
	RenderingData::MVPConstBuffer MVPCB;

	FPMatrix View = MatrixIdentity();
	FPMatrix Proj = MatrixOrthographicOffCenterLH(0, CanvasWidth, CanvasHeight, 0.0f, 1.0f, 100.0f);

	MVPCB.WorldMatrix = Item.WorldMatrix.Matrix;
	MVPCB.InverseWorldMatrix = DirectX::XMMatrixInverse(nullptr, MVPCB.WorldMatrix);
	MVPCB.TranseposeWorldMatrix = DirectX::XMMatrixTranspose(MVPCB.WorldMatrix);
	MVPCB.InverseTranseposeWorldMatrix = DirectX::XMMatrixTranspose(MVPCB.InverseWorldMatrix);

	MVPCB.ViewMatrix = View.Matrix;
	MVPCB.InverseViewMatrix = DirectX::XMMatrixInverse(nullptr, MVPCB.ViewMatrix);
	MVPCB.TranseposeViewMatrix = DirectX::XMMatrixTranspose(MVPCB.ViewMatrix);
	MVPCB.InverseTranseposeViewMatrix = DirectX::XMMatrixTranspose(MVPCB.InverseViewMatrix);

	MVPCB.ProjMatrix = Proj.Matrix;
	MVPCB.InverseProjMatrix = DirectX::XMMatrixInverse(nullptr, MVPCB.ProjMatrix);
	MVPCB.TranseposeProjMatrix = DirectX::XMMatrixTranspose(MVPCB.ProjMatrix);
	MVPCB.InverseTranseposeProjMatrix = DirectX::XMMatrixTranspose(MVPCB.InverseProjMatrix);

	MVPCB.WVMatrix = MVPCB.WorldMatrix * MVPCB.ViewMatrix;
	MVPCB.InverseWVMatrix = DirectX::XMMatrixInverse(nullptr, MVPCB.WVMatrix);
	MVPCB.TranseposeWVMatrix = DirectX::XMMatrixTranspose(MVPCB.WVMatrix);
	MVPCB.InverseTranseposeWVMatrix = DirectX::XMMatrixTranspose(MVPCB.InverseWVMatrix);

	MVPCB.WVPMatrix = MVPCB.WorldMatrix * MVPCB.ViewMatrix * MVPCB.ProjMatrix;
	MVPCB.InverseWVPMatrix = DirectX::XMMatrixInverse(nullptr, MVPCB.WVPMatrix);
	MVPCB.TranseposeWVPMatrix = DirectX::XMMatrixTranspose(MVPCB.WVPMatrix);
	MVPCB.InverseTranseposeWVPMatrix = DirectX::XMMatrixTranspose(MVPCB.InverseWVPMatrix);

	Device.UpdateVertexShaderSubresource(0, reinterpret_cast<const uint8_t*>(&MVPCB), 0, 1280);
	RenderingData::ClipPlanarReflectionConstBuffer ClipCB;
	Device.UpdateVertexShaderSubresource(13, reinterpret_cast<const uint8_t*>(&ClipCB), 0, sizeof(RenderingData::ClipPlanarReflectionConstBuffer));
	Device.UpdatePixelShaderSubresource(0, reinterpret_cast<const uint8_t*>(&MVPCB), 0, 1280);

	//Material Reflection으로 찾은 커스텀 상수 버퍼(UIConstantBuffer 등) 업로드
	for (const FPConstantBufferInfo& ConstantBufferInfo : Item.VertexConstBuffer.ConstantBuffers)
	{
		Device.UpdateVertexShaderSubresource(ConstantBufferInfo.Slot, Item.VertexConstBuffer.Buffer.data(), static_cast<UINT>(ConstantBufferInfo.Offset), static_cast<UINT>(ConstantBufferInfo.Size));
	}
	for (const FPConstantBufferInfo& ConstantBufferInfo : Item.PixelConstBuffer.ConstantBuffers)
	{
		Device.UpdatePixelShaderSubresource(ConstantBufferInfo.Slot, Item.PixelConstBuffer.Buffer.data(), static_cast<UINT>(ConstantBufferInfo.Offset), static_cast<UINT>(ConstantBufferInfo.Size));
	}

	//Texture 바인딩
	for (const FPReflectionResourceInfo& TextureItem : Item.Resources)
	{
		void* TextureData = nullptr;
		if (TextureItem.TextureType == Texture2D) { TextureData = AssetManager->GetTextureData(TextureItem.AssetName).ShaderResourceView; }
		if (TextureItem.TextureType == Texture2DArray) { TextureData = AssetManager->GetTextureArrayData(TextureItem.AssetName).TextureArraySRV; }
		if (TextureItem.TextureType == RenderTargetTexture2D) { TextureData = AssetManager->GetRenderTargetData(TextureItem.AssetName).ShaderResourceView; }
		if (TextureItem.TextureType == DepthStencilTexture2D) { TextureData = AssetManager->GetDepthStencilData(TextureItem.AssetName).ShaderResourceView; }
		if (TextureItem.TextureType == StencilTexture2D) { TextureData = AssetManager->GetDepthStencilData(TextureItem.AssetName).StencilShaderResourceView; }
		if (TextureItem.TextureType == CubeMap) { TextureData = AssetManager->GetTextureData(TextureItem.AssetName).ShaderResourceView; }

		Device.PSSetShaderResources(TextureItem.Slot, 1, TextureData);
	}

	//Sampler 바인딩
	for (const FPReflectionSamplerInfo& SamplerItem : Item.Samplers)
	{
		Device.PSSetSamplers(SamplerItem.Slot, 1, AssetManager->GetSamplerStateData(SamplerItem.SamplerType).SamplerStateData);
	}

	//Quad2D Mesh Setting (FPImage는 항상 공용 Quad2D Mesh를 사용)
	FPVertexBufferData PositionVB = AssetManager->GetPositionVertexBuffer(FPDefaultAssetName::Mesh_Quad2D);
	FPVertexBufferData NormalVB = AssetManager->GetNormalVertexBuffer(FPDefaultAssetName::Mesh_Quad2D);
	FPVertexBufferData ColorVB = AssetManager->GetColorVertexBuffer(FPDefaultAssetName::Mesh_Quad2D);
	FPVertexBufferData UVVB = AssetManager->GetUVVertexBuffer(FPDefaultAssetName::Mesh_Quad2D);
	FPIndexBufferData IndexB = AssetManager->GetIndexBuffer(FPDefaultAssetName::Mesh_Quad2D);
	FPVertexBufferData TangentVB = AssetManager->GetTangentVertexBuffer(FPDefaultAssetName::Mesh_Quad2D);

	Device.IASetVertexBuffers(0, 1, PositionVB.VertexBuffer, &(PositionVB.Stride), &(PositionVB.Offset));
	Device.IASetVertexBuffers(1, 1, NormalVB.VertexBuffer, &(NormalVB.Stride), &(NormalVB.Offset));
	Device.IASetVertexBuffers(2, 1, ColorVB.VertexBuffer, &(ColorVB.Stride), &(ColorVB.Offset));
	Device.IASetVertexBuffers(3, 1, UVVB.VertexBuffer, &(UVVB.Stride), &(UVVB.Offset));
	Device.IASetVertexBuffers(4, 1, TangentVB.VertexBuffer, &(TangentVB.Stride), &(TangentVB.Offset));
	Device.IASetIndexBuffers(IndexB.IndexBuffer, IndexB.Offset);

	Device.DrawIndexed(IndexB.Index_Cnt, 0, 0);
}

void Renderer::CompositeCanvasToBackBuffer(const std::string& InRenderTarget)
{
	//공용 상수 버퍼 14개 Set
	for (int i = 0; i < 14; ++i)
	{
		Device.VSSetConstantBuffers(i, 1);
		Device.PSSetConstantBuffers(i, 1);
	}

	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
	FPGameProjectSetting* GameProjectSetting = static_cast<FPGameProjectSetting*>(FPGameInstance::Get().GetGameProjectSetting());

	float DisplayWidth = static_cast<float>(GameProjectSetting->GetDisplayWidth());
	float DisplayHeight = static_cast<float>(GameProjectSetting->GetDeisplayHeight());

	RenderingData::MVPConstBuffer MVPCB;
	MakeQuad2DMVP(MVPCB, DisplayWidth, DisplayHeight);

	FPDepthStencilData& BackBufferDepthStencilData = AssetManager->GetDepthStencilData(FPDefaultAssetName::DepthStencil_BackBuffer);
	Device.OMSetBackBufferRenderTargets(1, BackBufferDepthStencilData.DepthStencilView);

	SetRasterizerState(AssetManager, bFill, false);

	//Canvas RenderTarget의 투명 영역이 뒤쪽 화면을 가리지 않도록 Alpha Blend로 합성 (Quad2DRenderPass는 Opaque 합성이라 재사용하지 않음)
	Device.OMSetBlendState(AssetManager->GetBlendStateData(FPDefaultAssetName::BlendState_PremultAlpha).BlendStateData);

	Device.IASetPrimitiveTopology(Topology::TRIANGLESTRIP);

	FPDepthStencilStateData& DepthStencilStateData = AssetManager->GetDepthStencilStateData(FPDefaultAssetName::DepthStencilState_DepthOff);
	Device.OMSetDepthStencilState(DepthStencilStateData.DepthStencilData);

	Device.SetViewPort(0, 0, (float)DisplayWidth, (float)DisplayHeight, 0, 1);

	std::string VertexShaderPath = FPDefaultAssetName::VertexShader_DefaultQuad2D;
	std::string PixelShaderPath = FPDefaultAssetName::PixelShader_DefaultQuad2D;
	std::tuple<void*, void*, void*> VertexShaderData = AssetManager->GetVertexShader(VertexShaderPath);
	std::pair<void*, void*> PixelShaderData = AssetManager->GetPixelShader(PixelShaderPath);

	Device.IASetInputLayout(std::get<2>(VertexShaderData));
	Device.VSSetShader(std::get<0>(VertexShaderData));
	Device.PSSetShader(std::get<0>(PixelShaderData));

	Device.UpdateVertexShaderSubresource(0, reinterpret_cast<const uint8_t*>(&MVPCB), 0, 1280);
	RenderingData::ClipPlanarReflectionConstBuffer ClipCB;
	Device.UpdateVertexShaderSubresource(13, reinterpret_cast<const uint8_t*>(&ClipCB), 0, sizeof(RenderingData::ClipPlanarReflectionConstBuffer));
	Device.UpdatePixelShaderSubresource(0, reinterpret_cast<const uint8_t*>(&MVPCB), 0, 1280);

	void* TextureData = AssetManager->GetRenderTargetData(InRenderTarget).ShaderResourceView;
	Device.PSSetShaderResources(0, 1, TextureData);
	Device.PSSetSamplers(0, 1, AssetManager->GetSamplerStateData(FPDefaultAssetName::SamplerState_TriLinearClamp).SamplerStateData);

	FPVertexBufferData PositionVB = AssetManager->GetPositionVertexBuffer(FPDefaultAssetName::Mesh_Quad2D);
	FPVertexBufferData NormalVB = AssetManager->GetNormalVertexBuffer(FPDefaultAssetName::Mesh_Quad2D);
	FPVertexBufferData ColorVB = AssetManager->GetColorVertexBuffer(FPDefaultAssetName::Mesh_Quad2D);
	FPVertexBufferData UVVB = AssetManager->GetUVVertexBuffer(FPDefaultAssetName::Mesh_Quad2D);
	FPIndexBufferData IndexB = AssetManager->GetIndexBuffer(FPDefaultAssetName::Mesh_Quad2D);
	FPVertexBufferData TangentVB = AssetManager->GetTangentVertexBuffer(FPDefaultAssetName::Mesh_Quad2D);

	Device.IASetVertexBuffers(0, 1, PositionVB.VertexBuffer, &(PositionVB.Stride), &(PositionVB.Offset));
	Device.IASetVertexBuffers(1, 1, NormalVB.VertexBuffer, &(NormalVB.Stride), &(NormalVB.Offset));
	Device.IASetVertexBuffers(2, 1, ColorVB.VertexBuffer, &(ColorVB.Stride), &(ColorVB.Offset));
	Device.IASetVertexBuffers(3, 1, UVVB.VertexBuffer, &(UVVB.Stride), &(UVVB.Offset));
	Device.IASetVertexBuffers(4, 1, TangentVB.VertexBuffer, &(TangentVB.Stride), &(TangentVB.Offset));
	Device.IASetIndexBuffers(IndexB.IndexBuffer, IndexB.Offset);

	Device.DrawIndexed(IndexB.Index_Cnt, 0, 0);
}

void Renderer::RenderCanvasToRenderTarget(FPCanvasPanel* Canvas)
{
	if (!Device.IsDeviceReady()) return;		//Device 가 소실되면 이 Pass 를 건너뜀

	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
	//FPCanvasPanel::CreateRenderData()가 Canvas RT를 항상 RGBA8로 생성하므로 동일한 Format을 사용
	FPRenderTargetFormat CanvasRenderTargetFormat = FPRenderTargetFormat::RGBA8;

	FPVector2 CanvasSize = Canvas->GetCanvasSize();
	if (CanvasSize.x <= 0.0f || CanvasSize.y <= 0.0f) return;

	for (FPWidget* Child : Canvas->GetChildrenSortedByZOrder())
	{
		if (!Child->GetVisibility()) continue;

		if (FPCanvasPanel* ChildCanvas = dynamic_cast<FPCanvasPanel*>(Child))
		{
			RenderCanvasToRenderTarget(ChildCanvas);
		}
	}

	FPRenderTargetData& RTData = AssetManager->GetRenderTargetData(Canvas->GetRenderTargetName());

	for (int i = 0; i < 14; ++i)
	{
		Device.VSSetConstantBuffers(i, 1);
		Device.PSSetConstantBuffers(i, 1);
	}

	Device.OMSetRenderTargets(1, RTData.RenderTargetView, nullptr);

	FPVector4 ClearColor = Canvas->GetClearColor();
	Device.ClearRenderTargetView(RTData.RenderTargetView, (float*)&ClearColor);

	SetRasterizerState(AssetManager, true, false);
	Device.OMSetDepthStencilState(AssetManager->GetDepthStencilStateData(FPDefaultAssetName::DepthStencilState_DepthOff).DepthStencilData);
	Device.IASetPrimitiveTopology(Topology::TRIANGLESTRIP);
	Device.SetViewPort(0.0f, 0.0f, CanvasSize.x, CanvasSize.y, 0.0f, 1.0f);

	for (const RenderingData::WidgetDrawItem& Item : Canvas->GetDrawItems())
	{
		if (!Item.Active) continue;
		DrawWidgetItem(Item, AssetManager, CanvasSize.x, CanvasSize.y);
	}

	//Canvas 의 Text : 연속된 Text 는 하나의 Begin / End 로 묶어 제출 순서를 그대로 유지해서 그림 (SpriteBatch 가 같은 Font Texture 의 연속 Glyph 를 알아서 묶음)
	//SpriteBatch 는 Geometry Shader 를 쓰지 않으므로 Begin 전에 이전 Pass 의 Geometry Shader 를 해제. 그릴 Text 가 하나도 없으면 Begin 도 하지 않음
	{
		try
		{
			bool bBatchBegun = false;
			const std::string* LastFontName = nullptr;
			SpriteFont* Font = nullptr;

			for (const RenderingData::WidgetTextDrawItem& TextItem : Canvas->GetTextDrawItems())
			{
				if (FontBatch == nullptr || !Device.IsDeviceReady() || !TextItem.Active || TextItem.Text.empty()) continue;

				//같은 Font 가 이어지면 직전 조회 결과를 이 구간에서만 재사용 (장기간 SpriteFont 포인터를 저장하지 않음)
				if (LastFontName == nullptr || *LastFontName != TextItem.FontName)
				{
					Font = AssetManager->GetFontOrDefault(TextItem.FontName);
					LastFontName = &TextItem.FontName;
				}
				if (Font == nullptr) continue;

				if (!bBatchBegun)
				{
					Device.ResetGeometryShader();
					FontBatch->Begin();
					bBatchBegun = true;
				}

				XMFLOAT4 TextColor = { TextItem.Color.x, TextItem.Color.y, TextItem.Color.z, TextItem.Color.w };
				XMFLOAT2 TextPosition = { TextItem.Position.x, TextItem.Position.y };
				XMFLOAT2 TextOrigin = { 0.0f, 0.0f };
				Font->DrawString(FontBatch, TextItem.Text.c_str(), TextPosition, XMLoadFloat4(&TextColor), 0.0f, TextOrigin, TextItem.Scale);
			}

			if (bBatchBegun) FontBatch->End();
		}
		catch (const std::exception&)
		{
			HandleSpriteBatchFailure("Renderer::RenderCanvasToRenderTarget");
		}
	}

	//RenderTargetView(Texture)에 그린 내용을 ShaderResourceView가 실제로 읽는 ResolveTexture로 복사한다
	//(서로 다른 GPU 리소스이므로, MSAA==1인 Canvas RT라도 이 호출이 없으면 Composite/WidgetComponent 합성 시
	//ShaderResourceView가 항상 비어있는 과거 상태를 샘플링해 아무것도 그려지지 않는 것처럼 보인다)
	Device.ResolveRenderTarget(CanvasRenderTargetFormat, RTData.Texture, RTData.ResolveTexture);
}

void Renderer::DrawWidgetComponentItem(FPWidgetComponent* Component, const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager)
{
	FPCanvasPanel* Widget = Component->GetWidget();
	if (Widget == nullptr) return;

	FPMaterialInterface* Material = Component->GetOrCreateMaterial();
	if (Material == nullptr) return;

	Material->SetNamedTexture(FPShaderType::PS, "TexDiff", Widget->GetRenderTargetName(), RenderTargetTexture2D, 0);

	FPBlendStateData& BlendStateData = AssetManager->GetBlendStateData(*(Material->GetBlendState()));
	Device.OMSetBlendState(BlendStateData.BlendStateData);

	FPDepthStencilStateData& DepthStencilStateData = AssetManager->GetDepthStencilStateData(FPDefaultAssetName::DepthStencilState_DepthOn);
	Device.OMSetDepthStencilState(DepthStencilStateData.DepthStencilData);

	std::tuple<void*, void*, void*> VertexShaderData = AssetManager->GetVertexShader(*(Material->GetVertexShader()));
	Device.IASetInputLayout(std::get<2>(VertexShaderData));
	Device.VSSetShader(std::get<0>(VertexShaderData));

	std::pair<void*, void*> PixelShaderData = AssetManager->GetPixelShader(*(Material->GetPixelShader()));
	Device.PSSetShader(std::get<0>(PixelShaderData));

	FTransform ComponentTransform = Component->GetComponentTransform();
	FPVector2 WidgetSize = Component->GetWidgetSize();
	FPVector2 Pivot = Component->GetPivot();

	FPVector2 CenterOffset = { WidgetSize.x * (0.5f - Pivot.x), WidgetSize.y * (0.5f - Pivot.y) };

	FPMatrix ScaleWidget = MatrixScaling(FPVector3(WidgetSize.x, WidgetSize.y, 1.0f));
	FPMatrix TranslatePivot = MatrtixTranslation(CenterOffset.x, CenterOffset.y, 0.0f);
	FPMatrix WorldMatrix = ScaleWidget * TranslatePivot * ComponentTransform.ScaleMatrix * ComponentTransform.RotationMatrix * ComponentTransform.LocationMatrix;

	RenderingData::MVPConstBuffer MVPCB;

	MVPCB.WorldMatrix = WorldMatrix.Matrix;
	MVPCB.InverseWorldMatrix = DirectX::XMMatrixInverse(nullptr, MVPCB.WorldMatrix);
	MVPCB.TranseposeWorldMatrix = DirectX::XMMatrixTranspose(MVPCB.WorldMatrix);
	MVPCB.InverseTranseposeWorldMatrix = DirectX::XMMatrixTranspose(MVPCB.InverseWorldMatrix);

	MVPCB.ViewMatrix = CamItem.View.Matrix;
	MVPCB.InverseViewMatrix = DirectX::XMMatrixInverse(nullptr, MVPCB.ViewMatrix);
	MVPCB.TranseposeViewMatrix = DirectX::XMMatrixTranspose(MVPCB.ViewMatrix);
	MVPCB.InverseTranseposeViewMatrix = DirectX::XMMatrixTranspose(MVPCB.InverseViewMatrix);

	MVPCB.ProjMatrix = CamItem.Projection.Matrix;
	MVPCB.InverseProjMatrix = DirectX::XMMatrixInverse(nullptr, MVPCB.ProjMatrix);
	MVPCB.TranseposeProjMatrix = DirectX::XMMatrixTranspose(MVPCB.ProjMatrix);
	MVPCB.InverseTranseposeProjMatrix = DirectX::XMMatrixTranspose(MVPCB.InverseProjMatrix);

	MVPCB.WVMatrix = MVPCB.WorldMatrix * MVPCB.ViewMatrix;
	MVPCB.InverseWVMatrix = DirectX::XMMatrixInverse(nullptr, MVPCB.WVMatrix);
	MVPCB.TranseposeWVMatrix = DirectX::XMMatrixTranspose(MVPCB.WVMatrix);
	MVPCB.InverseTranseposeWVMatrix = DirectX::XMMatrixTranspose(MVPCB.InverseWVMatrix);

	MVPCB.WVPMatrix = MVPCB.WorldMatrix * MVPCB.ViewMatrix * MVPCB.ProjMatrix;
	MVPCB.InverseWVPMatrix = DirectX::XMMatrixInverse(nullptr, MVPCB.WVPMatrix);
	MVPCB.TranseposeWVPMatrix = DirectX::XMMatrixTranspose(MVPCB.WVPMatrix);
	MVPCB.InverseTranseposeWVPMatrix = DirectX::XMMatrixTranspose(MVPCB.InverseWVPMatrix);

	Device.UpdateVertexShaderSubresource(0, reinterpret_cast<const uint8_t*>(&MVPCB), 0, 1280);
	RenderingData::ClipPlanarReflectionConstBuffer ClipCB;
	Device.UpdateVertexShaderSubresource(13, reinterpret_cast<const uint8_t*>(&ClipCB), 0, sizeof(RenderingData::ClipPlanarReflectionConstBuffer));
	Device.UpdatePixelShaderSubresource(0, reinterpret_cast<const uint8_t*>(&MVPCB), 0, 1280);

	for (const FPConstantBufferInfo& ConstantBufferInfo : Material->GetVertexConstantBufferRenderData()->ConstantBuffers)
	{
		Device.UpdateVertexShaderSubresource(ConstantBufferInfo.Slot, Material->GetVertexConstantBufferRenderData()->Buffer.data(), static_cast<UINT>(ConstantBufferInfo.Offset), static_cast<UINT>(ConstantBufferInfo.Size));
	}
	for (const FPConstantBufferInfo& ConstantBufferInfo : Material->GetPixelConstantBufferRenderData()->ConstantBuffers)
	{
		Device.UpdatePixelShaderSubresource(ConstantBufferInfo.Slot, Material->GetPixelConstantBufferRenderData()->Buffer.data(), static_cast<UINT>(ConstantBufferInfo.Offset), static_cast<UINT>(ConstantBufferInfo.Size));
	}

	for (const FPReflectionResourceInfo& TextureItem : Material->GetReflectionData()->Resources)
	{
		void* TextureData = nullptr;
		if (TextureItem.TextureType == Texture2D) { TextureData = AssetManager->GetTextureData(TextureItem.AssetName).ShaderResourceView; }
		if (TextureItem.TextureType == Texture2DArray) { TextureData = AssetManager->GetTextureArrayData(TextureItem.AssetName).TextureArraySRV; }
		if (TextureItem.TextureType == RenderTargetTexture2D) { TextureData = AssetManager->GetRenderTargetData(TextureItem.AssetName).ShaderResourceView; }
		if (TextureItem.TextureType == DepthStencilTexture2D) { TextureData = AssetManager->GetDepthStencilData(TextureItem.AssetName).ShaderResourceView; }
		if (TextureItem.TextureType == StencilTexture2D) { TextureData = AssetManager->GetDepthStencilData(TextureItem.AssetName).StencilShaderResourceView; }
		if (TextureItem.TextureType == CubeMap) { TextureData = AssetManager->GetTextureData(TextureItem.AssetName).ShaderResourceView; }

		Device.PSSetShaderResources(TextureItem.Slot, 1, TextureData);
	}

	for (const FPReflectionSamplerInfo& SamplerItem : Material->GetReflectionData()->Samplers)
	{
		Device.PSSetSamplers(SamplerItem.Slot, 1, AssetManager->GetSamplerStateData(SamplerItem.SamplerType).SamplerStateData);
	}

	FPVertexBufferData PositionVB = AssetManager->GetPositionVertexBuffer(FPDefaultAssetName::Mesh_Quad2D);
	FPVertexBufferData NormalVB = AssetManager->GetNormalVertexBuffer(FPDefaultAssetName::Mesh_Quad2D);
	FPVertexBufferData ColorVB = AssetManager->GetColorVertexBuffer(FPDefaultAssetName::Mesh_Quad2D);
	FPVertexBufferData UVVB = AssetManager->GetUVVertexBuffer(FPDefaultAssetName::Mesh_Quad2D);
	FPIndexBufferData IndexB = AssetManager->GetIndexBuffer(FPDefaultAssetName::Mesh_Quad2D);
	FPVertexBufferData TangentVB = AssetManager->GetTangentVertexBuffer(FPDefaultAssetName::Mesh_Quad2D);

	Device.IASetVertexBuffers(0, 1, PositionVB.VertexBuffer, &(PositionVB.Stride), &(PositionVB.Offset));
	Device.IASetVertexBuffers(1, 1, NormalVB.VertexBuffer, &(NormalVB.Stride), &(NormalVB.Offset));
	Device.IASetVertexBuffers(2, 1, ColorVB.VertexBuffer, &(ColorVB.Stride), &(ColorVB.Offset));
	Device.IASetVertexBuffers(3, 1, UVVB.VertexBuffer, &(UVVB.Stride), &(UVVB.Offset));
	Device.IASetVertexBuffers(4, 1, TangentVB.VertexBuffer, &(TangentVB.Stride), &(TangentVB.Offset));
	Device.IASetIndexBuffers(IndexB.IndexBuffer, IndexB.Offset);

	Device.DrawIndexed(IndexB.Index_Cnt, 0, 0);
}

void Renderer::ScreenSpaceCanvasRenderPass()
{
	if (!Device.IsDeviceReady()) return;		//Device 가 소실되면 이 Pass 를 건너뜀

	Device.SetCurrentRenderPass(FPRenderPassName::ScreenSpaceCanvasRenderPass);

	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
	FPCanvasRenderProxyList* CanvasRenderList = static_cast<FPCanvasRenderProxyList*>(FPGameInstance::Get().GetCanvasRenderList());
	const FPReusablePointerList<FPCanvasPanel>& CanvasList = CanvasRenderList->GetRenderList();

	if (CanvasList.IsEmpty()) return;

	//1단계 : 각 RootCanvas를 자신의 RenderTarget에 그린다
	for (FPCanvasPanel* Canvas : CanvasList)
	{
		if (Canvas == nullptr) continue;

		Canvas->ArrangeChildren();
		Canvas->CreateRenderData();

		RenderCanvasToRenderTarget(Canvas);
	}

	//2단계 : 각 RootCanvas의 RenderTarget을 BackBuffer에 Alpha Blend로 합성
	for (FPCanvasPanel* Canvas : CanvasList)
	{
		if (Canvas == nullptr) continue;

		FPVector2 CanvasSize = Canvas->GetCanvasSize();
		if (CanvasSize.x <= 0.0f || CanvasSize.y <= 0.0f) continue;

		std::string RenderTargetName = Canvas->GetRenderTargetName();
		CompositeCanvasToBackBuffer(RenderTargetName);
	}
}

void Renderer::WorldSpaceWidgetRenderPass()
{
	if (!Device.IsDeviceReady()) return;		//Device 가 소실되면 이 Pass 를 건너뜀

	Device.SetCurrentRenderPass(FPRenderPassName::WorldSpaceWidgetRenderPass);

	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
	FPWidgetComponentRenderProxyList* WidgetComponentRenderList = static_cast<FPWidgetComponentRenderProxyList*>(FPGameInstance::Get().GetWidgetComponentRenderList());
	const FPReusablePointerList<FPWidgetComponent>& WidgetComponentList = WidgetComponentRenderList->GetRenderList();

	if (WidgetComponentList.IsEmpty()) return;
	if (CameraList.IsEmpty()) return;

	for (FPWidgetComponent* Component : WidgetComponentList)
	{
		if (Component == nullptr || !Component->GetActive()) continue;

		FPCanvasPanel* Widget = Component->GetWidget();
		if (Widget == nullptr) continue;

		Widget->SetCanvasSize(Component->GetDrawSize());
		Widget->ArrangeChildren();
		Widget->CreateRenderData();

		RenderCanvasToRenderTarget(Widget);
	}

	FPRenderTargetTexture2DInfo& RTInfo = AssetManager->GetBuiltInRenderTargetTexture2DInfoData(SceneRenderTarget);
	FPRenderTargetData& RTData = AssetManager->GetRenderTargetData(SceneRenderTarget);
	FPDepthStencilData& BackBufferDepthStencilData = AssetManager->GetDepthStencilData(FPDefaultAssetName::DepthStencil_BackBuffer);

	float ViewPortTopLeftX, ViewPortTopLeftY, ViewPortWidth, ViewPortHeight;
	CalculateViewPortSize((float)RTInfo.SizeX, (float)RTInfo.SizeY, ViewPortTopLeftX, ViewPortTopLeftY, ViewPortWidth, ViewPortHeight);

	for (RenderingData::CameraItem& CamItem : CameraList)
	{
		for (int i = 0; i < 14; ++i)
		{
			Device.VSSetConstantBuffers(i, 1);
			Device.PSSetConstantBuffers(i, 1);
		}

		Device.OMSetRenderTargets(1, RTData.RenderTargetView, BackBufferDepthStencilData.DepthStencilView);
		Device.IASetPrimitiveTopology(Topology::TRIANGLESTRIP);
		SetRasterizerState(AssetManager, true, false);
		Device.SetViewPort(ViewPortTopLeftX, ViewPortTopLeftY, ViewPortWidth, ViewPortHeight, 0.0f, 1.0f);

		for (FPWidgetComponent* Component : WidgetComponentList)
		{
			if (Component == nullptr || !Component->GetActive()) continue;
			if (Component->GetWidget() == nullptr) continue;

			DrawWidgetComponentItem(Component, CamItem, AssetManager);
		}
	}
}

void Renderer::UIRenderPass()
{
	if (!Device.IsDeviceReady()) return;		//Device 가 소실되면 이 Pass 를 건너뜀

	//Screen Space Canvas(Widget) 렌더 및 BackBuffer 합성 (서브 RenderPass)
	ScreenSpaceCanvasRenderPass();

	//Canvas 를 그리는 동안 소실되었을 수 있음 (SpriteBatch 는 RenderingDevice 의 차단을 거치지 않으므로 여기서 다시 검사)
	if (!Device.IsDeviceReady()) return;

	//BackBuffer RenderTarget / DepthStencil Default Set
	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
	FPDepthStencilData& BackBufferDepthStencilData = AssetManager->GetDepthStencilData(FPDefaultAssetName::DepthStencil_BackBuffer);
	FPDepthStencilInfo& BackBufferDepthStencilInfo = AssetManager->GetBuiltInDepthStencilInfoData(FPDefaultAssetName::DepthStencil_BackBuffer);
	Device.OMSetBackBufferRenderTargets(1, BackBufferDepthStencilData.DepthStencilView);

	//상수 버퍼 14개씩 Set
	for (int i = 0; i < 14; ++i)
	{
		Device.VSSetConstantBuffers(i, 1);
		Device.PSSetConstantBuffers(i, 1);
	}

	Device.SetViewPort(0.0f, 0.0f, (float)BackBufferDepthStencilInfo.SizeX, (float)BackBufferDepthStencilInfo.SizeY, 0.0f, 1.0f);

	//UI : 지정된 Priority
	//Priority 순서를 그대로 지키면서 하나의 Begin / End 로 묶어 그림 (Font 별로 순서를 바꾸지 않음)
	//SpriteBatch 는 Geometry Shader 를 쓰지 않으므로 Begin 전에 이전 Pass 의 Geometry Shader 를 해제. 그릴 Text 가 하나도 없으면 Begin 도 하지 않음
	try
	{
		std::vector<size_t>& SortedIndex = UISortedIndexScratch;
		SortUIIndexByPriority(UIRenderList, SortedIndex);
		bool bBatchBegun = false;
		const std::string* LastFontName = nullptr;
		SpriteFont* Font = nullptr;

		for (size_t Index : SortedIndex)
		{
			if (FontBatch == nullptr) break;

			const RenderingData::UIContextItem& UIData = UIRenderList[Index];

			//같은 Font 가 이어지면 직전 조회 결과를 이 구간에서만 재사용 (장기간 SpriteFont 포인터를 저장하지 않음)
			if (LastFontName == nullptr || *LastFontName != UIData.FontName)
			{
				Font = AssetManager->GetFontOrDefault(UIData.FontName);
				LastFontName = &UIData.FontName;
			}
			if (Font == nullptr) continue;

			if (!bBatchBegun)
			{
				Device.ResetGeometryShader();
				FontBatch->Begin();
				bBatchBegun = true;
			}

			XMFLOAT4 Color = { (UIData.color.x), (UIData.color.y), (UIData.color.z), (UIData.color.w) };
			XMFLOAT2 Position = { (float)((UIData.x)), (float)((UIData.y)) };
			XMFLOAT2 Origin = { 0.0f, 0.0f };
			Font->DrawString(FontBatch, UIData.msg.c_str(), Position, XMLoadFloat4(&Color), 0.0f, Origin, UIData.FontScale);
		}

		if (bBatchBegun) FontBatch->End();
	}
	catch (const std::exception&)
	{
		HandleSpriteBatchFailure("Renderer::UIRenderPass");
	}

}


HRESULT Renderer::Finalize()
{
	ReleaseRenderLists();
	FontRelease();
	HRESULT hr = Device.DeviceFinalize();


	return hr;
}

RenderingDevice& Renderer::GetRenderingDevice()
{
	return Device;
}

void Renderer::ClearDepthStencil()
{
	if (!Device.IsDeviceReady()) return;		//Device 가 소실되면 이 Pass 를 건너뜀

	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
	FPDepthStencilData& BackBufferDepthStencilData = AssetManager->GetDepthStencilData(FPDefaultAssetName::DepthStencil_BackBuffer);
	FPDepthStencilInfo& BackBufferDepthStencilInfo = AssetManager->GetBuiltInDepthStencilInfoData(FPDefaultAssetName::DepthStencil_BackBuffer);

	Device.ClearBackBuffer(BackBufferDepthStencilData.DepthStencilView, BackBufferDepthStencilInfo.ClearDepth, (UINT8)BackBufferDepthStencilInfo.ClearStencil);

	for (auto& [DepthStencilName, DepthStencilData] : AssetManager->GetDepthStencilDataMap())
	{
		if (DepthStencilName == FPDefaultAssetName::DepthStencil_BackBuffer) continue;

		FPDepthStencilInfo& DepthStencilInfo = AssetManager->HasDepthStencilInfoData(DepthStencilName) ? AssetManager->GetDepthStencilInfoData(DepthStencilName) : AssetManager->GetBuiltInDepthStencilInfoData(DepthStencilName);
		Device.ClearDepthStencilView(DepthStencilData.DepthStencilView, DepthStencilInfo.ClearDepth, (UINT8)DepthStencilInfo.ClearStencil);
	}

	//Cascade Shadow Map(DepthStencilArray)도 Clear
	for (auto& [DepthStencilArrayName, DepthStencilArrayData] : AssetManager->GetDepthStencilArrayDataMap())
	{
		FPDepthStencilArrayInfo& DepthStencilArrayInfo = AssetManager->GetDepthStencilArrayInfoData(DepthStencilArrayName);

		for (void* DepthStencilView : DepthStencilArrayData.DepthStencilView)
		{
			Device.ClearDepthStencilView(DepthStencilView, DepthStencilArrayInfo.ClearDepth, (UINT8)DepthStencilArrayInfo.ClearStencil);
		}
	}
}

void Renderer::RenderTargetPresent()
{
	Device.RenderTargetPresent();
}

//SpriteBatch 만 해제 : SpriteFont 는 FPAssetManager 가 소유하므로 여기서 지우지 않음 (중복 해제 방지)
void Renderer::FontRelease()
{
	SafeDelete(FontBatch);
}

//RenderTarget 재생성 (임시)
bool Renderer::ResizeRenderTarget()
{
	if (!Device.IsDeviceReady()) return false;

	FPGameProjectSetting* GameProjectSetting = static_cast<FPGameProjectSetting*>(FPGameInstance::Get().GetGameProjectSetting());
	
	//기존 렌더 타겟 바인딩 해제
	Device.OMResetRenderTargets();

	//기존 RenderTargetView / Depth 관련 객체 해제
	Device.ResetRTVandDepthObj();

	//DisplayMode 재설정
	Device.DisplayModeSize(GameProjectSetting->GetDisplayWidth(), GameProjectSetting->GetDeisplayHeight());

	//Swapchain BackBuffer Resize : 소실이면 중단하고 Main Loop 의 복구에 맡김. 그 밖의 실패는 BackBuffer RTV 를 다시 만들어 계속 진행
	const HRESULT ResizeResult = Device.ResizeSwapChainBuffer(GameProjectSetting->GetDisplayWidth(), GameProjectSetting->GetDeisplayHeight());
	if (Device.IsDeviceLost()) return false;

	GameProjectSetting->SyncGameSettingData();

	//새 BackBuffer로 RTV 생성
	if (FAILED(Device.CreateBackBufferRenderTarget())) return false;

	//새 Depth Buffer생성
	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	//BuiltIn Render Target / DepthStencil 전체 재생성 (BackBufferDepthStencil 포함)
	const bool bResourcesReady = AssetManager->ResizeBuiltInRenderTargetAndDepthStencil();

	if (Device.IsDeviceLost() || !AssetManager->HastDepthStencilData(FPDefaultAssetName::DepthStencil_BackBuffer)) return false;

	FPDepthStencilData& BackBufferDepthStencilData = AssetManager->GetDepthStencilData(FPDefaultAssetName::DepthStencil_BackBuffer);
	Device.OMSetBackBufferRenderTargets(1, BackBufferDepthStencilData.DepthStencilView);

	return SUCCEEDED(ResizeResult) && bResourcesReady;
}


//Quad2D MVP (Quad2DRenderPass와 PostProcessRenderPass가 공유)
void Renderer::MakeQuad2DMVP(RenderingData::MVPConstBuffer& MVPCB, float DisplayWidth, float DisplayHeight)
{
	//View는 단위 행렬 사용
	FPMatrix View = MatrixIdentity();

	//Ortho-Off Projection 행렬
	FPMatrix Proj = MatrixOrthographicOffCenterLH(0, (float)DisplayWidth,(float)DisplayHeight, 0.0f, 1.0f, 100.0f);

	//화면 해상도 대응 : 렌더타겟과 동일, 화면 중앙 이동
	FPMatrix Scale = MatrixScaling((float)DisplayWidth, (float)DisplayHeight, 1);
	FPMatrix Rotation = MatrixIdentity();
	FPMatrix Location = MatrixTranslation(DisplayWidth/2, DisplayHeight/2, 2.0f);

	////World/View/Proj 행렬 설정 (HLSL과 곱셈 순서가 반대)
	MVPCB.WorldMatrix = (Scale * Rotation * Location).Matrix;
	MVPCB.InverseWorldMatrix = DirectX::XMMatrixInverse(nullptr, MVPCB.WorldMatrix);
	MVPCB.TranseposeWorldMatrix = DirectX::XMMatrixTranspose(MVPCB.WorldMatrix);
	MVPCB.InverseTranseposeWorldMatrix = DirectX::XMMatrixTranspose(MVPCB.InverseWorldMatrix);

	MVPCB.ViewMatrix = View.Matrix;
	MVPCB.InverseViewMatrix = DirectX::XMMatrixInverse(nullptr, MVPCB.ViewMatrix);
	MVPCB.TranseposeViewMatrix = DirectX::XMMatrixTranspose(MVPCB.ViewMatrix);
	MVPCB.InverseTranseposeViewMatrix = DirectX::XMMatrixTranspose(MVPCB.InverseViewMatrix);

	MVPCB.ProjMatrix = Proj.Matrix;
	MVPCB.InverseProjMatrix = DirectX::XMMatrixInverse(nullptr, MVPCB.ProjMatrix);
	MVPCB.TranseposeProjMatrix = DirectX::XMMatrixTranspose(MVPCB.ProjMatrix);
	MVPCB.InverseTranseposeProjMatrix = DirectX::XMMatrixTranspose(MVPCB.InverseProjMatrix);

	MVPCB.WVMatrix = MVPCB.WorldMatrix * MVPCB.ViewMatrix;
	MVPCB.InverseWVMatrix = DirectX::XMMatrixInverse(nullptr, MVPCB.WVMatrix);
	MVPCB.TranseposeWVMatrix = DirectX::XMMatrixTranspose(MVPCB.WVMatrix);
	MVPCB.InverseTranseposeWVMatrix = DirectX::XMMatrixTranspose(MVPCB.InverseWVMatrix);

	MVPCB.WVPMatrix = MVPCB.WorldMatrix * MVPCB.ViewMatrix * MVPCB.ProjMatrix;
	MVPCB.InverseWVPMatrix = DirectX::XMMatrixInverse(nullptr, MVPCB.WVPMatrix);
	MVPCB.TranseposeWVPMatrix = DirectX::XMMatrixTranspose(MVPCB.WVPMatrix);
	MVPCB.InverseTranseposeWVPMatrix = DirectX::XMMatrixTranspose(MVPCB.InverseWVPMatrix);

	//MakeQuad2DMVP 끝
}

//PostProcess 목록 (활성 상태이고 PostProcess Material을 가진 Camera)
void Renderer::CreatePostProcessList()
{
	PostProcessList.Reset();

	FPCameraRenderProxyList* CameraRenderList = static_cast<FPCameraRenderProxyList*>(FPGameInstance::Get().GetCameraList());
	auto& CamList = CameraRenderList->GetRenderList();

	for (const auto& CamItemPtr : CamList)
	{
		CameraProxy& CamItem = *CamItemPtr;

		if (!(*(CamItem.Active))) continue;
		if (CamItem.PostProcessMaterial == nullptr) continue;
		if (*(CamItem.PostProcessMaterial) == nullptr) continue;

		PostProcessList.Acquire().Material = *(CamItem.PostProcessMaterial);
	}
}

bool Renderer::BakeBRDFLUT()
{
	if (!Device.CanUseDevice()) return false;		//Device 복구 중에도 호출됨

	Device.SetCurrentRenderPass(FPRenderPassName::BakeBRDFLUT);

	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	//512x512 RG16F 1장 : SkyLight와 무관하게 엔진이 공유하는 고정 이름의 RenderTarget
	FPRenderTargetTexture2DInfo RTInfo;
	RTInfo.Name = FPDefaultAssetName::RenderTarget_BRDFLUT;
	RTInfo.SizeX = 512;
	RTInfo.SizeY = 512;
	RTInfo.RenderTragetFormat = FPRenderTargetFormat::RG16F;
	RTInfo.MSAA = 1;
	RTInfo.MipMap = false;
	RTInfo.Owner = AssetOwner::Engine;

	//추후 자원 소실(Device Lost 등) 대응을 위해 생성 Info도 저장해둠
	if (!AssetManager->MakeRenderTarget(RTInfo)) return false;
	FPRenderTargetData& RTData = AssetManager->GetRenderTargetData(RTInfo.Name);

	for (int i = 0; i < 14; ++i)
	{
		Device.VSSetConstantBuffers(i, 1);
		Device.PSSetConstantBuffers(i, 1);
	}

	Device.OMSetRenderTargets(1, RTData.RenderTargetView, nullptr);

	SetRasterizerState(AssetManager, true, false);
	Device.OMSetBlendState(AssetManager->GetBlendStateData(FPDefaultAssetName::BlendState_Default).BlendStateData);
	Device.OMSetDepthStencilState(AssetManager->GetDepthStencilStateData(FPDefaultAssetName::DepthStencilState_DepthOff).DepthStencilData);

	Device.IASetPrimitiveTopology(Topology::TRIANGLESTRIP);
	Device.SetViewPort(0.0f, 0.0f, (float)RTInfo.SizeX, (float)RTInfo.SizeY, 0.0f, 1.0f);

	std::tuple<void*, void*, void*> VertexShaderData = AssetManager->GetVertexShader(FPDefaultAssetName::VertexShader_DefaultQuad2D);
	std::pair<void*, void*> PixelShaderData = AssetManager->GetPixelShader(FPDefaultAssetName::PixelShader_IBLBRDFIntegration);

	Device.IASetInputLayout(std::get<2>(VertexShaderData));
	Device.VSSetShader(std::get<0>(VertexShaderData));
	Device.PSSetShader(std::get<0>(PixelShaderData));

	//Quad2D VS가 참조하는 Object 상수 버퍼(슬롯 0) : WVP는 쓰이지 않지만 VS가 참조하므로 채워서 올려줌
	RenderingData::MVPConstBuffer MVPCB;
	MakeQuad2DMVP(MVPCB, (float)RTInfo.SizeX, (float)RTInfo.SizeY);
	Device.UpdateVertexShaderSubresource(0, reinterpret_cast<const uint8_t*>(&MVPCB), 0, 1280);
	RenderingData::ClipPlanarReflectionConstBuffer ClipCB;
	Device.UpdateVertexShaderSubresource(13, reinterpret_cast<const uint8_t*>(&ClipCB), 0, sizeof(RenderingData::ClipPlanarReflectionConstBuffer));

	FPVertexBufferData PositionVB = AssetManager->GetPositionVertexBuffer(FPDefaultAssetName::Mesh_Quad2D);
	FPVertexBufferData NormalVB = AssetManager->GetNormalVertexBuffer(FPDefaultAssetName::Mesh_Quad2D);
	FPVertexBufferData ColorVB = AssetManager->GetColorVertexBuffer(FPDefaultAssetName::Mesh_Quad2D);
	FPVertexBufferData UVVB = AssetManager->GetUVVertexBuffer(FPDefaultAssetName::Mesh_Quad2D);
	FPIndexBufferData IndexB = AssetManager->GetIndexBuffer(FPDefaultAssetName::Mesh_Quad2D);
	FPVertexBufferData TangentVB = AssetManager->GetTangentVertexBuffer(FPDefaultAssetName::Mesh_Quad2D);

	Device.IASetVertexBuffers(0, 1, PositionVB.VertexBuffer, &(PositionVB.Stride), &(PositionVB.Offset));
	Device.IASetVertexBuffers(1, 1, NormalVB.VertexBuffer, &(NormalVB.Stride), &(NormalVB.Offset));
	Device.IASetVertexBuffers(2, 1, ColorVB.VertexBuffer, &(ColorVB.Stride), &(ColorVB.Offset));
	Device.IASetVertexBuffers(3, 1, UVVB.VertexBuffer, &(UVVB.Stride), &(UVVB.Offset));
	Device.IASetVertexBuffers(4, 1, TangentVB.VertexBuffer, &(TangentVB.Stride), &(TangentVB.Offset));
	Device.IASetIndexBuffers(IndexB.IndexBuffer, IndexB.Offset);

	Device.DrawIndexed(IndexB.Index_Cnt, 0, 0);

	//MakeRenderTarget이 만든 자원은 MSAA 여부와 무관하게 Texture/ResolveTexture가 분리돼 있어 항상 Resolve가 필요
	Device.ResolveRenderTarget(RTInfo.RenderTragetFormat, RTData.Texture, RTData.ResolveTexture);

	//BRDF_LUT는 1회성 전역 자원이므로 전용 플래그로 저장한다 (자원 소실시 BakeBRDFLUT를 직접 다시 호출)
	if (!Device.CanUseDevice()) return false;		//굽는 도중 소실

	AssetManager->AddLoadedBRDFLUT(RTInfo.Name);
	return true;
}

bool Renderer::BakeIrradianceMap(const std::string& SourceSphereMap, const std::string& OutputName)
{
	if (!Device.CanUseDevice()) return false;		//Device 복구 중에도 호출됨

	Device.SetCurrentRenderPass(FPRenderPassName::BakeIrradianceMap);

	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	if (!AssetManager->HasTextureData(SourceSphereMap))
	{
		std::cout << "[IBL] SphereMap 텍스처를 찾을 수 없습니다 : " << SourceSphereMap << "\n";
		return false;
	}

	FPRenderTargetTexture2DInfo RTInfo;
	RTInfo.Name = OutputName;
	RTInfo.SizeX = 128;
	RTInfo.SizeY = 64;
	RTInfo.RenderTragetFormat = FPRenderTargetFormat::RGBA16F;
	RTInfo.MSAA = 1;
	RTInfo.MipMap = false;
	RTInfo.Owner = AssetOwner::Engine;

	//추후 자원 소실(Device Lost 등) 대응을 위해 생성 Info도 저장해둠
	if (!AssetManager->MakeRenderTarget(RTInfo)) return false;
	FPRenderTargetData& RTData = AssetManager->GetRenderTargetData(RTInfo.Name);

	for (int i = 0; i < 14; ++i)
	{
		Device.VSSetConstantBuffers(i, 1);
		Device.PSSetConstantBuffers(i, 1);
	}

	Device.OMSetRenderTargets(1, RTData.RenderTargetView, nullptr);

	SetRasterizerState(AssetManager, true, false);
	Device.OMSetBlendState(AssetManager->GetBlendStateData(FPDefaultAssetName::BlendState_Default).BlendStateData);
	Device.OMSetDepthStencilState(AssetManager->GetDepthStencilStateData(FPDefaultAssetName::DepthStencilState_DepthOff).DepthStencilData);

	Device.IASetPrimitiveTopology(Topology::TRIANGLESTRIP);
	Device.SetViewPort(0.0f, 0.0f, (float)RTInfo.SizeX, (float)RTInfo.SizeY, 0.0f, 1.0f);

	std::tuple<void*, void*, void*> VertexShaderData = AssetManager->GetVertexShader(FPDefaultAssetName::VertexShader_DefaultQuad2D);
	std::pair<void*, void*> PixelShaderData = AssetManager->GetPixelShader(FPDefaultAssetName::PixelShader_IBLIrradianceConvolution);

	Device.IASetInputLayout(std::get<2>(VertexShaderData));
	Device.VSSetShader(std::get<0>(VertexShaderData));
	Device.PSSetShader(std::get<0>(PixelShaderData));

	RenderingData::MVPConstBuffer MVPCB;
	MakeQuad2DMVP(MVPCB, (float)RTInfo.SizeX, (float)RTInfo.SizeY);
	Device.UpdateVertexShaderSubresource(0, reinterpret_cast<const uint8_t*>(&MVPCB), 0, 1280);
	RenderingData::ClipPlanarReflectionConstBuffer ClipCB;
	Device.UpdateVertexShaderSubresource(13, reinterpret_cast<const uint8_t*>(&ClipCB), 0, sizeof(RenderingData::ClipPlanarReflectionConstBuffer));

	//IBL.hlsli가 선언하는 EnvironmentMap(t127) / IBLSampler(s15)에 원본 SphereMap을 그대로 바인딩
	void* SourceTextureData = AssetManager->GetTextureData(SourceSphereMap).ShaderResourceView;
	Device.PSSetShaderResources(127, 1, SourceTextureData);
	Device.PSSetSamplers(15, 1, AssetManager->GetSamplerStateData(FPDefaultAssetName::SamplerState_TriLinearSphereMap).SamplerStateData);

	FPVertexBufferData PositionVB = AssetManager->GetPositionVertexBuffer(FPDefaultAssetName::Mesh_Quad2D);
	FPVertexBufferData NormalVB = AssetManager->GetNormalVertexBuffer(FPDefaultAssetName::Mesh_Quad2D);
	FPVertexBufferData ColorVB = AssetManager->GetColorVertexBuffer(FPDefaultAssetName::Mesh_Quad2D);
	FPVertexBufferData UVVB = AssetManager->GetUVVertexBuffer(FPDefaultAssetName::Mesh_Quad2D);
	FPIndexBufferData IndexB = AssetManager->GetIndexBuffer(FPDefaultAssetName::Mesh_Quad2D);
	FPVertexBufferData TangentVB = AssetManager->GetTangentVertexBuffer(FPDefaultAssetName::Mesh_Quad2D);

	Device.IASetVertexBuffers(0, 1, PositionVB.VertexBuffer, &(PositionVB.Stride), &(PositionVB.Offset));
	Device.IASetVertexBuffers(1, 1, NormalVB.VertexBuffer, &(NormalVB.Stride), &(NormalVB.Offset));
	Device.IASetVertexBuffers(2, 1, ColorVB.VertexBuffer, &(ColorVB.Stride), &(ColorVB.Offset));
	Device.IASetVertexBuffers(3, 1, UVVB.VertexBuffer, &(UVVB.Stride), &(UVVB.Offset));
	Device.IASetVertexBuffers(4, 1, TangentVB.VertexBuffer, &(TangentVB.Stride), &(TangentVB.Offset));
	Device.IASetIndexBuffers(IndexB.IndexBuffer, IndexB.Offset);

	Device.DrawIndexed(IndexB.Index_Cnt, 0, 0);

	Device.ResolveRenderTarget(RTInfo.RenderTragetFormat, RTData.Texture, RTData.ResolveTexture);

	//IBL Irradiance는 BakeQueue 구조이므로 자원 소실시 다시 요청할 수 있도록 별도로 저장
	if (!Device.CanUseDevice()) return false;		//굽는 도중 소실

	AssetManager->AddLoadedIrradianceMap(OutputName, SourceSphereMap);

	//다음 Draw에서 t127이 그대로 남아있지 않도록 해제
	Device.PSSetShaderResources(127, 1, nullptr);

	return true;
}

bool Renderer::BakePrefilteredMap(const std::string& SourceSphereMap, const std::string& OutputName)
{
	if (!Device.CanUseDevice()) return false;		//Device 복구 중에도 호출됨

	Device.SetCurrentRenderPass(FPRenderPassName::BakePrefilteredMap);

	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	if (!AssetManager->HasTextureData(SourceSphereMap))
	{
		std::cout << "[IBL] SphereMap 텍스처를 찾을 수 없습니다 : " << SourceSphereMap << "\n";
		return false;
	}

	//밉 레벨 수/해상도는 IBL.hlsli의 IBL_PREFILTER_MIP_COUNT, CalculateIBL()의 MipLevel 계산과 반드시 맞아야 함
	const unsigned int MipCount = 6;
	const unsigned int BaseSizeX = 1024;
	const unsigned int BaseSizeY = 512;

	FPMipChainRenderTargetTexture2DInfo MipChainRTInfo;
	MipChainRTInfo.Name = OutputName;
	MipChainRTInfo.SizeX = BaseSizeX;
	MipChainRTInfo.SizeY = BaseSizeY;
	MipChainRTInfo.RenderTragetFormat = FPRenderTargetFormat::RGBA16F;
	MipChainRTInfo.MipCount = MipCount;
	MipChainRTInfo.Owner = AssetOwner::Engine;

	//추후 자원 소실(Device Lost 등) 대응을 위해 생성 Info도 저장해둠 (일반 RenderTarget과 생성 호출이 달라 별도 map 사용)
	if (!AssetManager->MakeMipChainRenderTarget(MipChainRTInfo)) return false;
	FPMipChainRenderTargetData& RTData = AssetManager->GetMipChainRenderTargetData(OutputName);

	std::tuple<void*, void*, void*> VertexShaderData = AssetManager->GetVertexShader(FPDefaultAssetName::VertexShader_DefaultQuad2D);
	std::pair<void*, void*> PixelShaderData = AssetManager->GetPixelShader(FPDefaultAssetName::PixelShader_IBLPrefilterConvolution);

	void* SourceTextureData = AssetManager->GetTextureData(SourceSphereMap).ShaderResourceView;

	for (unsigned int MipIndex = 0; MipIndex < MipCount; ++MipIndex)
	{
		unsigned int MipSizeX = (std::max)((unsigned int)1, BaseSizeX >> MipIndex);
		unsigned int MipSizeY = (std::max)((unsigned int)1, BaseSizeY >> MipIndex);

		for (int i = 0; i < 14; ++i)
		{
			Device.VSSetConstantBuffers(i, 1);
			Device.PSSetConstantBuffers(i, 1);
		}

		Device.OMSetRenderTargets(1, RTData.MipRenderTargetViews[MipIndex], nullptr);

		SetRasterizerState(AssetManager, true, false);
		Device.OMSetBlendState(AssetManager->GetBlendStateData(FPDefaultAssetName::BlendState_Default).BlendStateData);
		Device.OMSetDepthStencilState(AssetManager->GetDepthStencilStateData(FPDefaultAssetName::DepthStencilState_DepthOff).DepthStencilData);

		Device.IASetPrimitiveTopology(Topology::TRIANGLESTRIP);
		Device.SetViewPort(0.0f, 0.0f, (float)MipSizeX, (float)MipSizeY, 0.0f, 1.0f);

		Device.IASetInputLayout(std::get<2>(VertexShaderData));
		Device.VSSetShader(std::get<0>(VertexShaderData));
		Device.PSSetShader(std::get<0>(PixelShaderData));

		RenderingData::MVPConstBuffer MVPCB;
		MakeQuad2DMVP(MVPCB, (float)MipSizeX, (float)MipSizeY);
		Device.UpdateVertexShaderSubresource(0, reinterpret_cast<const uint8_t*>(&MVPCB), 0, 1280);
		RenderingData::ClipPlanarReflectionConstBuffer ClipCB;
		Device.UpdateVertexShaderSubresource(13, reinterpret_cast<const uint8_t*>(&ClipCB), 0, sizeof(RenderingData::ClipPlanarReflectionConstBuffer));

		RenderingData::IBLPrefilterConstBuffer PrefilterCB;
		PrefilterCB.Roughness = (MipCount > 1) ? ((float)MipIndex / (float)(MipCount - 1)) : 0.0f;
		Device.UpdatePixelShaderSubresource(1, reinterpret_cast<const uint8_t*>(&PrefilterCB), 0, sizeof(RenderingData::IBLPrefilterConstBuffer));

		Device.PSSetShaderResources(127, 1, SourceTextureData);
		Device.PSSetSamplers(15, 1, AssetManager->GetSamplerStateData(FPDefaultAssetName::SamplerState_TriLinearSphereMap).SamplerStateData);

		FPVertexBufferData PositionVB = AssetManager->GetPositionVertexBuffer(FPDefaultAssetName::Mesh_Quad2D);
		FPVertexBufferData NormalVB = AssetManager->GetNormalVertexBuffer(FPDefaultAssetName::Mesh_Quad2D);
		FPVertexBufferData ColorVB = AssetManager->GetColorVertexBuffer(FPDefaultAssetName::Mesh_Quad2D);
		FPVertexBufferData UVVB = AssetManager->GetUVVertexBuffer(FPDefaultAssetName::Mesh_Quad2D);
		FPIndexBufferData IndexB = AssetManager->GetIndexBuffer(FPDefaultAssetName::Mesh_Quad2D);
		FPVertexBufferData TangentVB = AssetManager->GetTangentVertexBuffer(FPDefaultAssetName::Mesh_Quad2D);

		Device.IASetVertexBuffers(0, 1, PositionVB.VertexBuffer, &(PositionVB.Stride), &(PositionVB.Offset));
		Device.IASetVertexBuffers(1, 1, NormalVB.VertexBuffer, &(NormalVB.Stride), &(NormalVB.Offset));
		Device.IASetVertexBuffers(2, 1, ColorVB.VertexBuffer, &(ColorVB.Stride), &(ColorVB.Offset));
		Device.IASetVertexBuffers(3, 1, UVVB.VertexBuffer, &(UVVB.Stride), &(UVVB.Offset));
		Device.IASetVertexBuffers(4, 1, TangentVB.VertexBuffer, &(TangentVB.Stride), &(TangentVB.Offset));
		Device.IASetIndexBuffers(IndexB.IndexBuffer, IndexB.Offset);

		Device.DrawIndexed(IndexB.Index_Cnt, 0, 0);
	}

	//IBL Prefiltered는 BakeQueue 구조이므로 자원 소실시 다시 요청할 수 있도록 별도로 저장
	if (!Device.CanUseDevice()) return false;		//굽는 도중 소실

	AssetManager->AddLoadedPrefilteredMap(OutputName, SourceSphereMap);

	Device.PSSetShaderResources(127, 1, nullptr);

	return true;
}

void Renderer::IBLBakeRenderPass()
{
	//Device 복구 중에도 호출되므로 Ready 가 아니라 Device 사용 가능 여부로 검사 (남은 요청은 큐에 그대로 둠)
	if (!Device.CanUseDevice()) return;

	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	std::vector<FPPendingIBLBakeRequest> Requests = AssetManager->ConsumePendingIBLBakeRequests();

	for (const FPPendingIBLBakeRequest& Request : Requests)
	{
		if (Device.CanUseDevice())
		{
			BakeIrradianceMap(Request.SourceSphereMap, Request.IrradianceMapName);
			BakePrefilteredMap(Request.SourceSphereMap, Request.PrefilteredMapName);
		}

		//Device 소실로 굽지 못한 요청은 다시 큐에 넣어 복구 뒤에 굽도록 함
		if (!Device.CanUseDevice())
		{
			AssetManager->RequestIBLBake(Request.SourceSphereMap, Request.IrradianceMapName, Request.PrefilteredMapName);
		}
	}
}

//Bloom : Scene RT에서 밝은 부분 추출(Extract) -> 가우시안 블러(가로/세로 반복) -> Scene RT에 합성(Composite)
//BloomComponent의 설정값(BloomItem)을 상수 버퍼(b1)로 전달하고, 단계마다 출력 / 입력 / Pixel Shader / Step만 바꿔서 같은 Quad를 그린다
void Renderer::BloomRenderPass()
{
	if (!Device.IsDeviceReady()) return;		//Device 가 소실되면 이 Pass 를 건너뜀

	//활성 카메라들이 같은 장면을 공유하므로 한 대일 때만 적용
	if (BloomList.IsEmpty() || CameraList.GetValidCount() != 1) return;

	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
	const std::string& BloomRT = FPDefaultAssetName::RenderTarget_BloomRenderPass;
	if (!AssetManager->HasRenderTargetData(SceneRenderTarget) || !AssetManager->HasRenderTargetData(BloomRT)) return;

	const RenderingData::BloomItem& BloomItem = BloomList[0];

	//RenderTarget 재생성에 대비해 매 프레임 조회
	FPRenderTargetTexture2DInfo& SceneInfo = AssetManager->GetBuiltInRenderTargetTexture2DInfoData(SceneRenderTarget);
	FPRenderTargetTexture2DInfo& BloomInfo = AssetManager->GetBuiltInRenderTargetTexture2DInfoData(BloomRT);
	FPRenderTargetData& SceneData = AssetManager->GetRenderTargetData(SceneRenderTarget);
	FPRenderTargetData& BloomData = AssetManager->GetRenderTargetData(BloomRT);

	//MSAA RT -> Resolve Texture 구조이므로 Texture와 ResolveTexture가 모두 있고 서로 달라야 함
	auto ValidTarget = [](const FPRenderTargetData& Target)
	{
		return Target.RenderTargetView && Target.ShaderResourceView && Target.Texture && Target.ResolveTexture
			&& Target.Texture != Target.ResolveTexture;
	};
	if (!ValidTarget(SceneData) || !ValidTarget(BloomData)) return;
	if (!SceneInfo.SizeX || !SceneInfo.SizeY || !BloomInfo.SizeX || !BloomInfo.SizeY) return;

	void* ExtractShader = AssetManager->GetPixelShader(FPDefaultAssetName::PixelShader_BloomExtract).first;
	void* BlurShader = AssetManager->GetPixelShader(FPDefaultAssetName::PixelShader_GaussianBlur).first;
	void* CompositeShader = AssetManager->GetPixelShader(FPDefaultAssetName::PixelShader_BloomComposite).first;
	if (!ExtractShader || !BlurShader || !CompositeShader) return;

	std::tuple<void*, void*, void*> VertexShaderData = AssetManager->GetVertexShader(FPDefaultAssetName::VertexShader_DefaultQuad2D);
	if (!std::get<0>(VertexShaderData) || !std::get<2>(VertexShaderData)) return;

	//Quad 상태는 한 번만 설정
	Device.IASetInputLayout(std::get<2>(VertexShaderData));
	Device.VSSetShader(std::get<0>(VertexShaderData));
	Device.IASetPrimitiveTopology(Topology::TRIANGLESTRIP);
	SetRasterizerState(AssetManager, true, false);
	Device.OMSetBlendState(AssetManager->GetBlendStateData(FPDefaultAssetName::BlendState_Default).BlendStateData);
	Device.OMSetDepthStencilState(AssetManager->GetDepthStencilStateData(FPDefaultAssetName::DepthStencilState_DepthOff).DepthStencilData);
	Device.PSSetSamplers(0, 1, AssetManager->GetSamplerStateData(FPDefaultAssetName::SamplerState_TriLinearClamp).SamplerStateData);

	//Object 상수 버퍼 (VS b0 / b13) : Quad2DRenderPass와 동일하게 Scene 크기 기준
	RenderingData::MVPConstBuffer MVPCB;
	MakeQuad2DMVP(MVPCB, float(SceneInfo.SizeX), float(SceneInfo.SizeY));
	RenderingData::ClipPlanarReflectionConstBuffer ClipCB;
	Device.VSSetConstantBuffers(0, 1);
	Device.VSSetConstantBuffers(13, 1);
	Device.PSSetConstantBuffers(1, 1);
	Device.UpdateVertexShaderSubresource(0, reinterpret_cast<const uint8_t*>(&MVPCB), 0, sizeof(MVPCB));
	Device.UpdateVertexShaderSubresource(13, reinterpret_cast<const uint8_t*>(&ClipCB), 0, sizeof(ClipCB));

	//Quad Mesh Setting
	FPVertexBufferData PositionVB = AssetManager->GetPositionVertexBuffer(FPDefaultAssetName::Mesh_Quad2D);
	FPVertexBufferData NormalVB = AssetManager->GetNormalVertexBuffer(FPDefaultAssetName::Mesh_Quad2D);
	FPVertexBufferData ColorVB = AssetManager->GetColorVertexBuffer(FPDefaultAssetName::Mesh_Quad2D);
	FPVertexBufferData UVVB = AssetManager->GetUVVertexBuffer(FPDefaultAssetName::Mesh_Quad2D);
	FPIndexBufferData IndexB = AssetManager->GetIndexBuffer(FPDefaultAssetName::Mesh_Quad2D);
	FPVertexBufferData TangentVB = AssetManager->GetTangentVertexBuffer(FPDefaultAssetName::Mesh_Quad2D);

	Device.IASetVertexBuffers(0, 1, PositionVB.VertexBuffer, &(PositionVB.Stride), &(PositionVB.Offset));
	Device.IASetVertexBuffers(1, 1, NormalVB.VertexBuffer, &(NormalVB.Stride), &(NormalVB.Offset));
	Device.IASetVertexBuffers(2, 1, ColorVB.VertexBuffer, &(ColorVB.Stride), &(ColorVB.Offset));
	Device.IASetVertexBuffers(3, 1, UVVB.VertexBuffer, &(UVVB.Stride), &(UVVB.Offset));
	Device.IASetVertexBuffers(4, 1, TangentVB.VertexBuffer, &(TangentVB.Stride), &(TangentVB.Offset));
	Device.IASetIndexBuffers(IndexB.IndexBuffer, IndexB.Offset);

	//Bloom 상수 버퍼 (PS b1) : 단계마다 달라지는 Step을 제외한 값은 모든 단계에서 동일
	RenderingData::BloomConstBuffer BloomCB{};
	BloomCB.Threshold = BloomItem.Threshold;
	BloomCB.Intensity = BloomItem.Intensity;
	std::copy_n(BloomItem.BlurWeights, 5, BloomCB.BlurWeights);
	std::copy_n(BloomItem.LumaCoefficients, 3, BloomCB.LumaCoefficients);
	BloomCB.ExtractScale = BloomItem.ExtractScale;

	//한 단계 : Output RT에 Shader로 Quad를 그리고 Resolve (입력은 Source / Bloom SRV)
	auto DrawBloomStep = [&](const std::string& RenderPassName, void* Shader, void* SourceSRV, void* BloomSRV,
		FPRenderTargetData& Output, FPRenderTargetTexture2DInfo& OutputInfo, float StepX, float StepY)
	{
		if (!Device.IsDeviceReady()) return;
		Device.SetCurrentRenderPass(RenderPassName);

		BloomCB.StepX = StepX;
		BloomCB.StepY = StepY;
		Device.UpdatePixelShaderSubresource(1, reinterpret_cast<const uint8_t*>(&BloomCB), 0, sizeof(BloomCB));

		Device.SetViewPort(0, 0, float(OutputInfo.SizeX), float(OutputInfo.SizeY), 0, 1);
		Device.OMSetRenderTargets(1, Output.RenderTargetView, nullptr);
		Device.PSSetShader(Shader);
		Device.PSSetShaderResources(0, 1, SourceSRV);
		Device.PSSetShaderResources(1, 1, BloomSRV);
		Device.DrawIndexed(IndexB.Index_Cnt, 0, 0);

		//Resolve Texture를 읽고 Texture에 쓰는 구조이므로, 복사 전에 입력 바인딩을 해제
		Device.PSSetShaderResources(0, 1, nullptr);
		Device.PSSetShaderResources(1, 1, nullptr);
		Device.OMResetRenderTargets();
		Device.ResolveRenderTarget(OutputInfo.RenderTragetFormat, Output.Texture, Output.ResolveTexture);
	};

	//1. Extract : Scene -> Bloom RT
	DrawBloomStep(FPRenderPassName::BloomExtractRenderPass, ExtractShader, SceneData.ShaderResourceView, nullptr,
		BloomData, BloomInfo, 1.0f / SceneInfo.SizeX, 1.0f / SceneInfo.SizeY);

	//2. Blur : Bloom RT 가로 -> 세로를 BlurIterations번 반복
	for (unsigned int i = 0; i < BloomItem.BlurIterations; ++i)
	{
		DrawBloomStep(FPRenderPassName::BloomHorizontalBlurRenderPass, BlurShader, BloomData.ShaderResourceView, nullptr,
			BloomData, BloomInfo, BloomItem.BlurScale / BloomInfo.SizeX, 0.0f);
		DrawBloomStep(FPRenderPassName::BloomVerticalBlurRenderPass, BlurShader, BloomData.ShaderResourceView, nullptr,
			BloomData, BloomInfo, 0.0f, BloomItem.BlurScale / BloomInfo.SizeY);
	}

	//3. Composite : Scene + Bloom -> Scene RT
	DrawBloomStep(FPRenderPassName::BloomCompositeRenderPass, CompositeShader, SceneData.ShaderResourceView, BloomData.ShaderResourceView,
		SceneData, SceneInfo, 0.0f, 0.0f);

	Quad2DRenderPass(SceneRenderTarget);
}

//PostProcess : Mesh RT -> (PostProcess Material의 PS, DefaultQuad2DVertexShader) -> PostProcess RT -> Quad2DRenderPass -> BackBuffer
void Renderer::PostProcessRenderPass()
{
	if (!Device.IsDeviceReady()) return;		//Device 가 소실되면 이 Pass 를 건너뜀

	if (PostProcessList.IsEmpty()) return;

	Device.SetCurrentRenderPass(FPRenderPassName::PostProcessRenderPass);

	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
	const std::string PostProcessRT = FPDefaultAssetName::RenderTarget_PostProcessRenderPass;

	if (!AssetManager->HasRenderTargetData(PostProcessRT))
	{
		std::cout << "PostProcess RenderTarget not loaded: " << PostProcessRT << "\n";
		return;
	}

	FPRenderTargetTexture2DInfo& RTInfo = AssetManager->GetBuiltInRenderTargetTexture2DInfoData(PostProcessRT);
	FPRenderTargetData& RTData = AssetManager->GetRenderTargetData(PostProcessRT);

	FPGameProjectSetting* GameProjectSetting = static_cast<FPGameProjectSetting*>(FPGameInstance::Get().GetGameProjectSetting());
	float DisplayWidth = static_cast<float>(GameProjectSetting->GetDisplayWidth());
	float DisplayHeight = static_cast<float>(GameProjectSetting->GetDeisplayHeight());

	bool bDrawn = false;

	for (const RenderingData::PostProcessItem& PostProcessItem : PostProcessList)
	{
		//Camera가 가진 PostProcess Material
		FPMaterialInterface* Material = PostProcessItem.Material;
		if (Material == nullptr) continue;

		//출력 : PostProcess RT만 사용 (깊이 버퍼 없음)
		Device.OMSetRenderTargets(1, RTData.RenderTargetView, nullptr);

		//상수 버퍼 14개 슬롯 바인딩
		for (int i = 0; i < 14; ++i)
		{
			Device.VSSetConstantBuffers(i, 1);
			Device.PSSetConstantBuffers(i, 1);
		}

		//렌더 상태 : 컬링 없음, Solid, 블렌드 없음, 깊이 없음
		SetRasterizerState(AssetManager, true, false);
		Device.OMSetBlendState(AssetManager->GetBlendStateData(FPDefaultAssetName::BlendState_Default).BlendStateData);
		Device.OMSetDepthStencilState(AssetManager->GetDepthStencilStateData(FPDefaultAssetName::DepthStencilState_DepthOff).DepthStencilData);

		Device.IASetPrimitiveTopology(Topology::TRIANGLESTRIP);
		Device.SetViewPort(0.0f, 0.0f, (float)RTInfo.SizeX, (float)RTInfo.SizeY, 0.0f, 1.0f);

		//셰이더 : Vertex Shader는 고정, Pixel Shader는 Material에서 가져옴
		std::tuple<void*, void*, void*> VertexShaderData = AssetManager->GetVertexShader(FPDefaultAssetName::VertexShader_DefaultQuad2D);
		std::pair<void*, void*> PixelShaderData = AssetManager->GetPixelShader(*(Material->GetPixelShader()));

		Device.IASetInputLayout(std::get<2>(VertexShaderData));
		Device.VSSetShader(std::get<0>(VertexShaderData));
		Device.PSSetShader(std::get<0>(PixelShaderData));

		//Object 상수 버퍼 (슬롯 0), Quad2DRenderPass와 동일
		RenderingData::MVPConstBuffer MVPCB;
		MakeQuad2DMVP(MVPCB, DisplayWidth, DisplayHeight);
		Device.UpdateVertexShaderSubresource(0, reinterpret_cast<const uint8_t*>(&MVPCB), 0, 1280);
		RenderingData::ClipPlanarReflectionConstBuffer ClipCB;
		Device.UpdateVertexShaderSubresource(13, reinterpret_cast<const uint8_t*>(&ClipCB), 0, sizeof(RenderingData::ClipPlanarReflectionConstBuffer));
		Device.UpdatePixelShaderSubresource(0, reinterpret_cast<const uint8_t*>(&MVPCB), 0, 1280);

		//Material 상수 버퍼
		FPConstantBufferRenderData* VertexConstBuffer = Material->GetVertexConstantBufferRenderData();
		for (FPConstantBufferInfo ConstantBufferInfo : VertexConstBuffer->ConstantBuffers)
		{
			Device.UpdateVertexShaderSubresource(ConstantBufferInfo.Slot, VertexConstBuffer->Buffer.data(), static_cast<UINT>(ConstantBufferInfo.Offset), static_cast<UINT>(ConstantBufferInfo.Size));
		}

		FPConstantBufferRenderData* PixelConstBuffer = Material->GetPixelConstantBufferRenderData();
		for (FPConstantBufferInfo ConstantBufferInfo : PixelConstBuffer->ConstantBuffers)
		{
			Device.UpdatePixelShaderSubresource(ConstantBufferInfo.Slot, PixelConstBuffer->Buffer.data(), static_cast<UINT>(ConstantBufferInfo.Offset), static_cast<UINT>(ConstantBufferInfo.Size));
		}

		//Material JSON에 지정된 텍스처 / 샘플러
		const std::vector<FPReflectionResourceInfo>& Resources = Material->GetReflectionData()->Resources;
		for (const FPReflectionResourceInfo& TextureItem : Resources)
		{
			void* TextureData = nullptr;
			if (TextureItem.TextureType == Texture2D) { TextureData = AssetManager->GetTextureData(TextureItem.AssetName).ShaderResourceView; }
			if (TextureItem.TextureType == Texture2DArray) { TextureData = AssetManager->GetTextureArrayData(TextureItem.AssetName).TextureArraySRV; }
			if (TextureItem.TextureType == RenderTargetTexture2D) { TextureData = AssetManager->GetRenderTargetData(TextureItem.AssetName).ShaderResourceView; }
			if (TextureItem.TextureType == DepthStencilTexture2D) { TextureData = AssetManager->GetDepthStencilData(TextureItem.AssetName).ShaderResourceView; }
			if (TextureItem.TextureType == StencilTexture2D) { TextureData = AssetManager->GetDepthStencilData(TextureItem.AssetName).StencilShaderResourceView; }
			if (TextureItem.TextureType == CubeMap) { TextureData = AssetManager->GetTextureData(TextureItem.AssetName).ShaderResourceView; }

			Device.PSSetShaderResources(TextureItem.Slot, 1, TextureData);
		}

		const std::vector<FPReflectionSamplerInfo>& Samplers = Material->GetReflectionData()->Samplers;
		for (const FPReflectionSamplerInfo& SamplerItem : Samplers)
		{
			Device.PSSetSamplers(SamplerItem.Slot, 1, AssetManager->GetSamplerStateData(SamplerItem.SamplerType).SamplerStateData);
		}

		//Quad Mesh 설정
		FPVertexBufferData PositionVB = AssetManager->GetPositionVertexBuffer(FPDefaultAssetName::Mesh_Quad2D);
		FPVertexBufferData NormalVB = AssetManager->GetNormalVertexBuffer(FPDefaultAssetName::Mesh_Quad2D);
		FPVertexBufferData ColorVB = AssetManager->GetColorVertexBuffer(FPDefaultAssetName::Mesh_Quad2D);
		FPVertexBufferData UVVB = AssetManager->GetUVVertexBuffer(FPDefaultAssetName::Mesh_Quad2D);
		FPIndexBufferData IndexB = AssetManager->GetIndexBuffer(FPDefaultAssetName::Mesh_Quad2D);
		FPVertexBufferData TangentVB = AssetManager->GetTangentVertexBuffer(FPDefaultAssetName::Mesh_Quad2D);

		Device.IASetVertexBuffers(0, 1, PositionVB.VertexBuffer, &(PositionVB.Stride), &(PositionVB.Offset));
		Device.IASetVertexBuffers(1, 1, NormalVB.VertexBuffer, &(NormalVB.Stride), &(NormalVB.Offset));
		Device.IASetVertexBuffers(2, 1, ColorVB.VertexBuffer, &(ColorVB.Stride), &(ColorVB.Offset));
		Device.IASetVertexBuffers(3, 1, UVVB.VertexBuffer, &(UVVB.Stride), &(UVVB.Offset));
		Device.IASetVertexBuffers(4, 1, TangentVB.VertexBuffer, &(TangentVB.Stride), &(TangentVB.Offset));
		Device.IASetIndexBuffers(IndexB.IndexBuffer, IndexB.Offset);

		Device.DrawIndexed(IndexB.Index_Cnt, 0, 0);

		//MSAA RT -> Resolve Texture (Quad2DRenderPass / Material은 Resolve Texture를 읽음)
		Device.ResolveRenderTarget(RTInfo.RenderTragetFormat, RTData.Texture, RTData.ResolveTexture);

		//텍스처 바인딩을 해제해 다시 렌더 타겟으로 쓸 수 있게 함
		for (const FPReflectionResourceInfo& TextureItem : Resources)
		{
			Device.PSSetShaderResources(TextureItem.Slot, 1, nullptr);
		}

		bDrawn = true;
	}

	if (!bDrawn) return;

	//이후부터 PostProcess RT가 장면 색상 (GizmoRenderPass가 여기에 그리고 출력함)
	SceneRenderTarget = PostProcessRT;
	Quad2DRenderPass(SceneRenderTarget);
}

//Level 전환 · Device 복구 : 유효 개수를 초기화하고, 유효 범위 밖 슬롯까지 외부 참조를 끊음 (객체와 저장 공간은 유지)
void Renderer::InvalidateRenderLists()
{
	auto ClearInstanceBuffers = [](RenderingData::MeshRenderItem& Item) { Item.InstanceBuffers.clear(); };

	OpaqueRenderList.Invalidate(ClearInstanceBuffers);
	MaskedRenderList.Invalidate(ClearInstanceBuffers);
	TranslucentRenderList.Invalidate(ClearInstanceBuffers);
	SkyBoxRenderList.Invalidate(ClearInstanceBuffers);
	PlanarReflectionOpaqueRenderList.Invalidate(ClearInstanceBuffers);
	PlanarReflectionMaskedRenderList.Invalidate(ClearInstanceBuffers);
	PlanarReflectionmTranslucentRenderList.Invalidate(ClearInstanceBuffers);

	DecalRenderList.Invalidate([](RenderingData::DecalRenderItem& Item)
	{
		Item.Material = nullptr;
		Item.InstanceBuffers.clear();
	});
	PostProcessList.Invalidate([](RenderingData::PostProcessItem& Item) { Item.Material = nullptr; });

	//나머지는 외부 객체를 가리키지 않으므로 유효 개수만 초기화
	CameraList.Reset();
	BloomList.Reset();
	CameraVisibleMeshLists.Reset();
	OceanRenderList.Reset();
	GizmoRenderList.Reset();
	NormalRenderList.Reset();
	UIRenderList.Reset();
	LightRenderList.Reset();
	FPSkyLightList.Reset();
	SceneCaptureList.Reset();
	PlanarReflectionList.Reset();
	CascadeShadowList.Reset();

	DecalRunScratch.clear();
	UsedDepthStencilScratch.clear();
	EffectBatchItemScratch.reset();
}

//모든 RenderList · Scratch Buffer 의 메모리를 해제
void Renderer::ReleaseRenderLists()
{
	CameraList.Release();
	BloomList.Release();
	CameraVisibleMeshLists.Release();
	PostProcessList.Release();
	OpaqueRenderList.Release();
	MaskedRenderList.Release();
	TranslucentRenderList.Release();
	SkyBoxRenderList.Release();
	PlanarReflectionOpaqueRenderList.Release();
	PlanarReflectionMaskedRenderList.Release();
	PlanarReflectionmTranslucentRenderList.Release();
	OceanRenderList.Release();
	DecalRenderList.Release();
	GizmoRenderList.Release();
	NormalRenderList.Release();
	UIRenderList.Release();
	LightRenderList.Release();
	FPSkyLightList.Release();
	SceneCaptureList.Release();
	PlanarReflectionList.Release();
	CascadeShadowList.Release();
	CascadeFrustumScratch.Release();
	BatchGroupScratch.Release();

	auto ReleaseVector = [](auto& Vector) { std::decay_t<decltype(Vector)>().swap(Vector); };
	ReleaseVector(VisibleIndexScratch);
	ReleaseVector(FilteredIndexScratch);
	ReleaseVector(SortedIndexScratch);
	ReleaseVector(DistanceScratch);
	ReleaseVector(ShadowIndexScratch);
	ReleaseVector(ReflectionOpaqueIndexScratch);
	ReleaseVector(ReflectionMaskedIndexScratch);
	ReleaseVector(ReflectionTranslucentIndexScratch);
	ReleaseVector(MainShadowListScratch);
	ReleaseVector(ReflectionShadowListScratch);
	ReleaseVector(CaptureShadowListScratch);
	ReleaseVector(CascadeNearFarScratch);
	ReleaseVector(UsedDepthStencilScratch);
	ReleaseVector(DecalRunScratch);
	ReleaseVector(UISortedIndexScratch);
	ReleaseVector(BatchGroupTableScratch);
	ReleaseVector(BatchGroupOrderScratch);
	ReleaseVector(BatchRunScratch);
	ReleaseVector(BatchVSBufferScratch);
	ReleaseVector(BatchPSBufferScratch);
	ReleaseVector(BatchBoundSlotScratch);
	ReleaseVector(EffectSortedIndexScratch);
	ReleaseVector(EffectMVPScratch);
	ReleaseVector(EffectInstanceScratch);
	ReleaseVector(DecalInstanceScratch);
	ReleaseVector(MeshInstanceMVPScratch);
	ReleaseVector(MeshInstanceBufferScratch);
	ReleaseVector(ShadowInstanceWorldScratch);
	EffectBatchItemScratch.reset();
}

//RenderList 사용량 Log (SetRenderListStatsLog(true) 일 때 약 60 Frame 마다 1회)
void Renderer::LogRenderListStats()
{
	if (!bLogRenderListStats || ++RenderListStatsLogFrame < 60) return;
	RenderListStatsLogFrame = 0;

	auto PrintList = [](const char* Name, const auto& List)
	{
		if (List.GetAllocatedCount() == 0) return;

		std::cout << "[RenderList] " << Name
			<< " : Valid " << List.GetValidCount()
			<< " Allocated " << List.GetAllocatedCount()
			<< " Capacity " << List.GetCapacity()
			<< " Peak " << List.GetPeakValidCount()
			<< " Created " << List.GetCreatedCount() << "\n";
	};

	PrintList("Camera", CameraList);
	PrintList("Bloom", BloomList);
	PrintList("PostProcess", PostProcessList);
	PrintList("CameraVisibleMesh", CameraVisibleMeshLists);
	PrintList("Opaque", OpaqueRenderList);
	PrintList("Masked", MaskedRenderList);
	PrintList("Translucent", TranslucentRenderList);
	PrintList("SkyBox", SkyBoxRenderList);
	PrintList("PlanarOpaque", PlanarReflectionOpaqueRenderList);
	PrintList("PlanarMasked", PlanarReflectionMaskedRenderList);
	PrintList("PlanarTranslucent", PlanarReflectionmTranslucentRenderList);
	PrintList("Ocean", OceanRenderList);
	PrintList("Decal", DecalRenderList);
	PrintList("Gizmo", GizmoRenderList);
	PrintList("Normal", NormalRenderList);
	PrintList("UI", UIRenderList);
	PrintList("Light", LightRenderList);
	PrintList("SkyLight", FPSkyLightList);
	PrintList("SceneCapture", SceneCaptureList);
	PrintList("PlanarReflection", PlanarReflectionList);
	PrintList("CascadeShadow", CascadeShadowList);
	PrintList("BatchGroup", BatchGroupScratch);

	auto PrintProxy = [](const char* Name, const auto& Pool)
	{
		if (Pool.GetAllocatedCount() == 0) return;

		std::cout << "[RenderProxy] " << Name
			<< " : Valid " << Pool.GetValidCount()
			<< " Allocated " << Pool.GetAllocatedCount()
			<< " Reused " << Pool.GetReuseCount() << "\n";
	};

	PrintProxy("Mesh", static_cast<FPMeshRenderProxyList*>(FPGameInstance::Get().GetMeshRenderList())->GetRenderList());
	PrintProxy("Decal", static_cast<FPDecalRenderProxyList*>(FPGameInstance::Get().GetDecalRenderList())->GetRenderList());
	PrintProxy("Text", static_cast<FPTextRenderProxyList*>(FPGameInstance::Get().GetTextRenderList())->GetRenderList());
	PrintProxy("Ocean", static_cast<FPOceanRenderProxyList*>(FPGameInstance::Get().GetOceanRenderList())->GetRenderList());
}
