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
	if (Font == nullptr || FontBatch == nullptr) return;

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
		//글자 출력 실패는 Loading 을 막지 않음
	}
}

void Renderer::LoadingScreenRenderPass()
{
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
	//List에 값이 있다면 우선 비운
	CameraList.clear();
	BloomList.clear();

	//Camera List
	FPCameraRenderProxyList* CameraList = static_cast<FPCameraRenderProxyList*>(FPGameInstance::Get().GetCameraList());
	auto& CamList = CameraList->GetRenderList();

	for (const auto& CamItemPtr : CamList)
	{
		CameraProxy& CamItem = *CamItemPtr;

		//Cam이 활성 상태가 아니라면 넘어감
		if (!(*(CamItem.Active))) continue;

		RenderingData::CameraItem RenderCamItem;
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

		this->CameraList.push_back(RenderCamItem);
	}

	//Bloom List : BloomComponent가 등록한 Proxy 중 사용 중인 것만 복사
	FPBloomRenderProxyList* BloomRenderList = static_cast<FPBloomRenderProxyList*>(FPGameInstance::Get().GetBloomRenderList());
	for (const auto& BloomItemPtr : BloomRenderList->GetRenderList())
	{
		const BloomProxy& BloomItem = *BloomItemPtr;

		//소유 Camera가 비활성이거나 Bloom이 꺼져 있으면 넘어감
		if (BloomItem.Active && !(*BloomItem.Active)) continue;
		if (!(*BloomItem.Enabled)) continue;

		RenderingData::BloomItem RenderBloomItem{};
		RenderBloomItem.Threshold = *BloomItem.Threshold;
		RenderBloomItem.Intensity = *BloomItem.Intensity;
		RenderBloomItem.BlurScale = *BloomItem.BlurScale;
		RenderBloomItem.BlurIterations = *BloomItem.BlurIterations;
		std::copy_n(BloomItem.BlurWeights, 5, RenderBloomItem.BlurWeights);
		std::copy_n(BloomItem.LumaCoefficients, 3, RenderBloomItem.LumaCoefficients);
		RenderBloomItem.ExtractScale = *BloomItem.ExtractScale;
		BloomList.push_back(RenderBloomItem);
	}

}

void Renderer::CreateMeshRenderList()
{
	//비어 있지 않다면 비우기
	OpaqueRenderList.clear();
	MaskedRenderList.clear();
	TranslucentRenderList.clear();
	SkyBoxRenderList.clear();
	PlanarReflectionOpaqueRenderList.clear();
	PlanarReflectionMaskedRenderList.clear();
	PlanarReflectionmTranslucentRenderList.clear();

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

		RenderingData::MeshRenderItem MeshRenderData;
		MeshRenderData.Bounds = *(RenderItemData.Bounds);
		MeshRenderData.ActorName = static_cast<FPActor*>(RenderItemData.OwnActor)->GetName();		//살짝 맘에 들지는 않네...
		MeshRenderData.MeshPath = *(RenderItemData.MeshPath);
		MeshRenderData.NodeName = *(RenderItemData.NodeName);
		MeshRenderData.Location = *(RenderItemData.Location);
		MeshRenderData.Rotation = *(RenderItemData.Rotation);
		MeshRenderData.Scale = *(RenderItemData.Scale);
		MeshRenderData.VertexConstBuffer = *(RenderItemData.VertexConstBuffer);		//Material에 있는 모든 Vertex Constatnt Buffer를 넘겨 받음
		MeshRenderData.PixelConstBuffer = *(RenderItemData.PixelConstBuffer);		//Material에 있는 모든 Pixel Constatnt Buffer를 넘겨 받음

		if(RenderItemData.Resources != nullptr) MeshRenderData.Resources = *(RenderItemData.Resources);
		if(RenderItemData.Samplers != nullptr) MeshRenderData.Samplers = *(RenderItemData.Samplers);

		//모델링 행렬 계산
		FPMatrix WorldMatrix = ((MeshRenderData.Scale) * (MeshRenderData.Rotation) * (MeshRenderData.Location));

		//////////////////////////////////////////////////
		// 
		// Light RenderList 계산 (여기 변경 필요)
		//
		int MAX_LIGHT = 64;
		int LightRenderLoopSize = min(MAX_LIGHT, static_cast<int>(LightRenderList.size()));
		int LightCount = 0;

		RenderingData::LightItem LightBuffer;
		LightBuffer.LightCnt = LightRenderLoopSize;

		//Light 정보
		for (LightCount = 0; LightCount < LightRenderLoopSize; ++LightCount)
		{
			RenderingData::LightDataItem LightData;

			LightData.LightType = LightRenderList[LightCount].LightType;

			LightData.LightPosition = LightRenderList[LightCount].Location.Matrix.r[3];

			FPVector4 LightDir = { LightRenderList[LightCount].Direction.x, LightRenderList[LightCount].Direction.y, LightRenderList[LightCount].Direction.z, 0.0f };
			LightData.Direction = -(LightDir.Normalize()); //Local로 변환

			LightData.Range = LightRenderList[LightCount].Range;
			LightData.Strength = LightRenderList[LightCount].Strength;
			LightData.Diffuse = LightRenderList[LightCount].Diffuse;
			LightData.Ambient = LightRenderList[LightCount].Ambient;
			LightData.Specular = LightRenderList[LightCount].Specular;
			LightData.Attenuation = LightRenderList[LightCount].Attenuation;
			LightData.LightColor = LightRenderList[LightCount].LightColor;


			LightBuffer.Light[LightCount] = LightData;


			/*
			std::cout << "\n========== LightDataItem ==========\n";

			RenderingData::LightDataItem& Data = LightData;
			std::cout << "LightCount : " << LightCount << "\n";
			std::cout << "LightType : " << Data.LightType << "\n";

			std::cout << "LightPosition : ("
				<< Data.LightPosition.x << ", "
				<< Data.LightPosition.y << ", "
				<< Data.LightPosition.z << ", "
				<< Data.LightPosition.w << ")\n";

			std::cout << "Direction : ("
				<< Data.Direction.x << ", "
				<< Data.Direction.y << ", "
				<< Data.Direction.z << ", "
				<< Data.Direction.w << ")\n";

			std::cout << "Range : " << Data.Range << "\n";

			std::cout << "Strength : " << Data.Strength << "\n";

			std::cout << "Diffuse : ("
				<< Data.Diffuse.x << ", "
				<< Data.Diffuse.y << ", "
				<< Data.Diffuse.z << ", "
				<< Data.Diffuse.w << ")\n";

			std::cout << "Ambient : ("
				<< Data.Ambient.x << ", "
				<< Data.Ambient.y << ", "
				<< Data.Ambient.z << ", "
				<< Data.Ambient.w << ")\n";

			std::cout << "Specular : ("
				<< Data.Specular.x << ", "
				<< Data.Specular.y << ", "
				<< Data.Specular.z << ", "
				<< Data.Specular.w << ")\n";

			std::cout << "Attenuation : ("
				<< Data.Attenuation.x << ", "
				<< Data.Attenuation.y << ", "
				<< Data.Attenuation.z << ", "
				<< Data.Attenuation.w << ")\n";

			std::cout << "LightColor : ("
				<< Data.LightColor.x << ", "
				<< Data.LightColor.y << ", "
				<< Data.LightColor.z << ", "
				<< Data.LightColor.w << ")\n";

			std::cout << "===================================\n";
			*/
		}

		//VertexBuffer에 등록 2번은 Light
		//FPConstantBufferRenderDataUtil::AddConstantBuffer(RenderItemData.VertexConstBuffer, 2, LightBuffer);

		//PixelBuffer에 등록 2번은 Light
		FPConstantBufferRenderDataUtil::AddConstantBuffer(MeshRenderData.PixelConstBuffer, 2, LightBuffer);

		//SkyLight 처리 (PixelBuffer의 슬롯 1번은 SkyLight)
		RenderingData::FPSkyLightDataItem SkyLightDataItem{};
		if (!FPSkyLightList.empty())
		{
			SkyLightDataItem = FPSkyLightList[0].SkyLightDataItem;
		}

		FPConstantBufferRenderDataUtil::AddConstantBuffer(MeshRenderData.PixelConstBuffer, 1, SkyLightDataItem);

		//Material 처리
		MeshRenderData.VertexShaderPath = *(RenderItemData.VertexShaderPath);
		MeshRenderData.PixelShaderPath = *(RenderItemData.PixelShaderPath);
		MeshRenderData.TwoSided = *(RenderItemData.TwoSided);
		MeshRenderData.BlendState = *(RenderItemData.BlendState);
		MeshRenderData.Detail = *(RenderItemData.Detail);
		MeshRenderData.bIsSky = *(RenderItemData.bIsSky);
		MeshRenderData.bUsePlanarForwardReflections = *(RenderItemData.bUsePlanarForwardReflections);
		MeshRenderData.StencilRefValue = *(RenderItemData.StencilRefValue);
		MeshRenderData.bCustomDepthStencil = *(RenderItemData.bCustomDepthStencil);
		MeshRenderData.bCastShadow = *(RenderItemData.bCastShadow);

		//Material Detail에 따라 각각의 RenderPass에 넣음
		if (MeshRenderData.bIsSky)
		{
			this->SkyBoxRenderList.push_back(MeshRenderData);
		}
		else if (MeshRenderData.bUsePlanarForwardReflections)
		{
			switch (MeshRenderData.Detail)
			{
				case FPMaterialDetail::Masked:
					this->PlanarReflectionMaskedRenderList.push_back(MeshRenderData);
					break;
				case FPMaterialDetail::Translucent:
					this->PlanarReflectionmTranslucentRenderList.push_back(MeshRenderData);
					break;
				default:
					this->PlanarReflectionOpaqueRenderList.push_back(MeshRenderData);
					break;
			}
		}
		else
		{
			switch (MeshRenderData.Detail)
			{
				case FPMaterialDetail::Masked:
					this->MaskedRenderList.push_back(MeshRenderData);
					break;
				case FPMaterialDetail::Translucent:
					this->TranslucentRenderList.push_back(MeshRenderData);
					break;
				default:
					this->OpaqueRenderList.push_back(MeshRenderData);
					break;
			}
		}
	}

}

//Ocean Render List 생성 : FPOceanRenderProxyList를 순회해 OceanRenderItem으로 복사
//(Light/SkyLight 상수버퍼 병합, Detail별 분류는 OceanRenderPass 구현 시점에 추가)
void Renderer::CreateOceanRenderList()
{
	OceanRenderList.clear();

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

		RenderingData::OceanRenderItem OceanRenderData;
		OceanRenderData.Bounds = *(RenderItemData.Bounds);
		OceanRenderData.ActorName = static_cast<FPActor*>(RenderItemData.OwnActor)->GetName();
		OceanRenderData.MeshPath = *(RenderItemData.MeshPath);
		OceanRenderData.NodeName = *(RenderItemData.NodeName);
		OceanRenderData.Location = *(RenderItemData.Location);
		OceanRenderData.Rotation = *(RenderItemData.Rotation);
		OceanRenderData.Scale = *(RenderItemData.Scale);
		OceanRenderData.VertexConstBuffer = *(RenderItemData.VertexConstBuffer);
		OceanRenderData.PixelConstBuffer = *(RenderItemData.PixelConstBuffer);

		if (RenderItemData.Resources != nullptr) OceanRenderData.Resources = *(RenderItemData.Resources);
		if (RenderItemData.Samplers != nullptr) OceanRenderData.Samplers = *(RenderItemData.Samplers);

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

		//Mesh와 동일하게 Light(b2)/SkyLight(b1) 데이터를 PixelConstBuffer 리플렉션 목록에 추가 (DrawOceanRenderItem의 공용 상수버퍼 루프가 그대로 바인딩)
		int OceanMaxLight = 64;
		int OceanLightRenderLoopSize = min(OceanMaxLight, static_cast<int>(LightRenderList.size()));

		RenderingData::LightItem OceanLightBuffer;
		OceanLightBuffer.LightCnt = OceanLightRenderLoopSize;

		for (int OceanLightCount = 0; OceanLightCount < OceanLightRenderLoopSize; ++OceanLightCount)
		{
			RenderingData::LightDataItem OceanLightData;

			OceanLightData.LightType = LightRenderList[OceanLightCount].LightType;

			OceanLightData.LightPosition = LightRenderList[OceanLightCount].Location.Matrix.r[3];

			FPVector4 OceanLightDir = { LightRenderList[OceanLightCount].Direction.x, LightRenderList[OceanLightCount].Direction.y, LightRenderList[OceanLightCount].Direction.z, 0.0f };
			OceanLightData.Direction = -(OceanLightDir.Normalize());

			OceanLightData.Range = LightRenderList[OceanLightCount].Range;
			OceanLightData.Strength = LightRenderList[OceanLightCount].Strength;
			OceanLightData.Diffuse = LightRenderList[OceanLightCount].Diffuse;
			OceanLightData.Ambient = LightRenderList[OceanLightCount].Ambient;
			OceanLightData.Specular = LightRenderList[OceanLightCount].Specular;
			OceanLightData.Attenuation = LightRenderList[OceanLightCount].Attenuation;
			OceanLightData.LightColor = LightRenderList[OceanLightCount].LightColor;

			OceanLightBuffer.Light[OceanLightCount] = OceanLightData;
		}

		FPConstantBufferRenderDataUtil::AddConstantBuffer(OceanRenderData.PixelConstBuffer, 2, OceanLightBuffer);

		RenderingData::FPSkyLightDataItem OceanSkyLightDataItem{};
		if (!FPSkyLightList.empty())
		{
			OceanSkyLightDataItem = FPSkyLightList[0].SkyLightDataItem;
		}

		FPConstantBufferRenderDataUtil::AddConstantBuffer(OceanRenderData.PixelConstBuffer, 1, OceanSkyLightDataItem);

		this->OceanRenderList.push_back(OceanRenderData);
	}
}

void Renderer::CreateDecalRenderList()
{
	DecalRenderList.clear();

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

		RenderingData::DecalRenderItem DecalRenderData;
		DecalRenderData.WorldMatrix = DecalWorldMatrix;
		DecalRenderData.Bounds = TransformBounds(DecalLocalBounds, DecalWorldMatrix);
		DecalRenderData.ActorName = static_cast<FPActor*>(RenderItemData.OwnActor)->GetName();
		DecalRenderData.DecalColor = *(RenderItemData.DecalColor);
		DecalRenderData.Opacity = *(RenderItemData.Opacity);
		DecalRenderData.MinFacing = *(RenderItemData.MinFacing);
		DecalRenderData.MaxFacing = *(RenderItemData.MaxFacing);

		DecalRenderData.VertexShaderPath = *(DecalMaterial->GetVertexShader());
		DecalRenderData.PixelShaderPath = *(DecalMaterial->GetPixelShader());
		DecalRenderData.VertexConstBuffer = *(DecalMaterial->GetVertexConstantBufferRenderData());
		DecalRenderData.PixelConstBuffer = *(DecalMaterial->GetPixelConstantBufferRenderData());
		DecalRenderData.Resources = DecalMaterial->GetReflectionData()->Resources;
		DecalRenderData.Samplers = DecalMaterial->GetReflectionData()->Samplers;

		DecalRenderData.Material = DecalMaterial;

		//Mesh와 동일하게 Light(b2)/SkyLight(b1) 데이터를 PixelConstBuffer 리플렉션 목록에 추가
		//(DrawDecalRenderItem의 공용 상수버퍼 루프가 그대로 바인딩하므로 Renderer에서 직접 b1/b2를 Set하지 않아도 됨)
		int DecalMaxLight = 64;
		int DecalLightRenderLoopSize = min(DecalMaxLight, static_cast<int>(LightRenderList.size()));

		RenderingData::LightItem DecalLightBuffer;
		DecalLightBuffer.LightCnt = DecalLightRenderLoopSize;

		for (int DecalLightCount = 0; DecalLightCount < DecalLightRenderLoopSize; ++DecalLightCount)
		{
			RenderingData::LightDataItem DecalLightData;

			DecalLightData.LightType = LightRenderList[DecalLightCount].LightType;

			DecalLightData.LightPosition = LightRenderList[DecalLightCount].Location.Matrix.r[3];

			FPVector4 DecalLightDir = { LightRenderList[DecalLightCount].Direction.x, LightRenderList[DecalLightCount].Direction.y, LightRenderList[DecalLightCount].Direction.z, 0.0f };
			DecalLightData.Direction = -(DecalLightDir.Normalize());

			DecalLightData.Range = LightRenderList[DecalLightCount].Range;
			DecalLightData.Strength = LightRenderList[DecalLightCount].Strength;
			DecalLightData.Diffuse = LightRenderList[DecalLightCount].Diffuse;
			DecalLightData.Ambient = LightRenderList[DecalLightCount].Ambient;
			DecalLightData.Specular = LightRenderList[DecalLightCount].Specular;
			DecalLightData.Attenuation = LightRenderList[DecalLightCount].Attenuation;
			DecalLightData.LightColor = LightRenderList[DecalLightCount].LightColor;

			DecalLightBuffer.Light[DecalLightCount] = DecalLightData;
		}

		FPConstantBufferRenderDataUtil::AddConstantBuffer(DecalRenderData.PixelConstBuffer, 2, DecalLightBuffer);

		RenderingData::FPSkyLightDataItem DecalSkyLightDataItem{};
		if (!FPSkyLightList.empty())
		{
			DecalSkyLightDataItem = FPSkyLightList[0].SkyLightDataItem;
		}

		FPConstantBufferRenderDataUtil::AddConstantBuffer(DecalRenderData.PixelConstBuffer, 1, DecalSkyLightDataItem);

		this->DecalRenderList.push_back(DecalRenderData);
	}
}

void Renderer::CreateGizmoRenderList()
{
	//비어 있지 않다면 비우기
	GizmoRenderList.clear();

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

		RenderingData::GizmoRenderItem GizmoRenderData;
		GizmoRenderData.Priority = *(RenderItemData.Priority);
		GizmoRenderData.MeshPath = *(RenderItemData.MeshPath);
		GizmoRenderData.Location = *(RenderItemData.Location);
		GizmoRenderData.Rotation = *(RenderItemData.Rotation);
		GizmoRenderData.Scale = *(RenderItemData.Scale);
		GizmoRenderData.VertexShaderPath = *(RenderItemData.VertexShaderPath);
		GizmoRenderData.PixelShaderPath = *(RenderItemData.PixelShaderPath);

		if (RenderItemData.VertexConstBuffer != nullptr) GizmoRenderData.VertexConstBuffer = *(RenderItemData.VertexConstBuffer);
		if (RenderItemData.PixelConstBuffer != nullptr) GizmoRenderData.PixelConstBuffer = *(RenderItemData.PixelConstBuffer);

		this->GizmoRenderList.push_back(GizmoRenderData);
	}

	std::sort(this->GizmoRenderList.begin(), this->GizmoRenderList.end(), RenderingData::GizmoRenderItemCompare{});

}

void Renderer::CreateUIRenderList()
{
	//비어 있지 않다면 비우기
	UIRenderList.clear();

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

		RenderingData::UIContextItem UIRenderingData;
		UIRenderingData.Priority = *(UIItem.Priority);
		UIRenderingData.x = *(UIItem.x);
		UIRenderingData.y = *(UIItem.y);
		UIRenderingData.color = *(UIItem.color);
		UIRenderingData.msg = *(UIItem.msg);


		UIRenderList.push_back(UIRenderingData);
	}
}

void Renderer::CreateLightRenderList()
{
	LightRenderList.clear();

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

		RenderingData::LightRenderItem LightRenderingData;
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
		this->LightRenderList.push_back(LightRenderingData);
	}


}

void Renderer::CreateSkyLightRenderList()
{
	FPSkyLightList.clear();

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

		RenderingData::FPSkyLightRenderItem SkyLightRenderingData;
		SkyLightRenderingData.SkyLightDataItem.LightColor = *(SkyLightItem.LightColor);
		SkyLightRenderingData.SkyLightDataItem.LightIntensity = *(SkyLightItem.LightIntensity);
		SkyLightRenderingData.SphereMap = *(SkyLightItem.SphereMap);
		SkyLightRenderingData.IrradianceMap = *(SkyLightItem.IrradianceMap);
		SkyLightRenderingData.PrefilteredMap = *(SkyLightItem.PrefilteredMap);

		FPSkyLightList.push_back(SkyLightRenderingData);
	}
}

void Renderer::CreateCascadeShadowRenderList()
{
	CascadeShadowList.clear();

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

		RenderingData::FPCascadeShadowRenderItem CascadeShadowRenderingData;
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

		CascadeShadowList.push_back(CascadeShadowRenderingData);
	}
}

//카메라 Near/Far, Light의 CascadeCount/DynamicShadowDistance/CascadeSplitLambda로 Cascade별 Near/Far 계산
//TODO: 각 카메라가 사용되기 전에 호출될 예정 (현재는 호출하지 않음)
std::vector<RenderingData::FPCascadeNearFar> Renderer::CalculateCascadeNearFar(float CameraNear, float CameraFar, unsigned int CascadeCount, float DynamicShadowDistance, float CascadeSplitLambda)
{
	std::vector<RenderingData::FPCascadeNearFar> Result;

	if (CascadeCount == 0)
	{
		return Result;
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

		Result.push_back(CascadeNearFarData);

		PrevFar = Split;
	}

	return Result;
}

//매 카메라 사용 시(카메라별로) CalculateCascadeNearFar() 이후 호출되어야 함
std::vector<RenderingData::FPCascadeFrustum> Renderer::CalculateFrustumCascade(const RenderingData::CameraItem& CamItem, std::vector<RenderingData::FPCascadeNearFar> CascadeNearFarList)
{
	std::vector<RenderingData::FPCascadeFrustum> Result;

	//NDC 공간의 단위 큐브 8개 정점 (LH, Depth 0~1)
	std::vector<FPVector3> NDCVertex =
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

	for (RenderingData::FPCascadeNearFar& CascadeNearFar : CascadeNearFarList)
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

		RenderingData::FPCascadeFrustum CascadeFrustum;
		CascadeFrustum.NDCVertex = NDCVertex;
		CascadeFrustum.Center = Center;
		CascadeFrustum.InvCascadeVP = InvCascadeVP;

		Result.push_back(CascadeFrustum);
	}

	return Result;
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
	Device.SetCurrentRenderPass(FPRenderPassName::CascadeShadowMapMeshRenderPass);

	//상수 버퍼 14개씩 Set (이전 RenderPass에서 사용하던 값이 그대로 남아있을 수 있으므로 매번 재설정. Pixel Shader는 사용하지 않아 제외)
	for (int i = 0; i < 14; ++i)
	{
		Device.VSSetConstantBuffers(i, 1);
		Device.GSSetConstantBuffers(i, 1);
	}

	//Asset Name은 고정 규칙(Prefix + CascadeCount)으로 결정됨 (DefaultShadowCascadeGS1~8)
	std::string ShadowGeometryShaderName = FPDefaultAssetName::GeometryShader_ShadowCascadePrefix + std::to_string(ShadowCascadeCB.CascadeCount);

	for (const std::vector<RenderingData::MeshRenderItem>* RenderList : { &OpaqueRenderList, &MaskedRenderList, &TranslucentRenderList })
	{
		//Shadow : 광원 기준 가시성(bCastShadow) 및 렌더링 상태
		std::vector<size_t> SortedIndex = SortMeshIndexForShadow(*RenderList, ShadowCamItem);
		for (size_t Index : SortedIndex)
		{
			DrawShadowMeshRenderItem((*RenderList)[Index], ShadowGeometryShaderName, ShadowCascadeCB, AssetManager);
		}
	}
}

//Cascade Shadow Map 전용 Draw 함수 (Layered Rendering)
//일반 Mesh Draw(DrawMeshRenderItem)와 달리 View/Projection 연산이 없고(LightViewProj는 Geometry Shader에서 Cascade별로 적용),
//Position Vertex Buffer만 사용하며, Material/Light/IBL/CascadeShadowMap SRV 등은 전혀 Binding하지 않는다 (Pixel Shader 자체가 없음)
void Renderer::DrawShadowMeshRenderItem(const RenderingData::MeshRenderItem& RenderItem, const std::string& ShadowGeometryShaderName, const RenderingData::FPShadowCascadeConstBuffer& ShadowCascadeItem, FPAssetManager* AssetManager)
{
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

	//Object(World Matrix) : VS b0 (Binding 자체는 CascadeShadowMapMeshRenderPass 진입 시 이미 Set됨, 여기서는 내용만 갱신)
	RenderingData::FPShadowObjectConstBuffer ShadowObjectCB;
	ShadowObjectCB.WorldMatrix = ((RenderItem.Scale) * (RenderItem.Rotation) * (RenderItem.Location)).Matrix;
	Device.UpdateVertexShaderSubresource(0, reinterpret_cast<const uint8_t*>(&ShadowObjectCB), 0, sizeof(RenderingData::FPShadowObjectConstBuffer));

	//Cascade(LightViewProj 배열) : GS b0 (Binding 자체는 CascadeShadowMapMeshRenderPass 진입 시 이미 Set됨, 여기서는 내용만 갱신)
	Device.UpdateGeometryShaderConstantBuffer(0, reinterpret_cast<const uint8_t*>(&ShadowCascadeItem), 0, sizeof(RenderingData::FPShadowCascadeConstBuffer));

	//일반 Mesh와 달리 Position Vertex Buffer만 사용 (Normal/Color/UV/Tangent는 Bind하지 않음)
	FPVertexBufferData PositionVB = AssetManager->GetPositionVertexBuffer(RenderItem.NodeName);
	FPIndexBufferData IndexB = AssetManager->GetIndexBuffer(RenderItem.NodeName);

	Device.IASetVertexBuffers(0, 1, PositionVB.VertexBuffer, &(PositionVB.Stride), &(PositionVB.Offset));
	Device.IASetIndexBuffers(IndexB.IndexBuffer, IndexB.Offset);

	Device.DrawIndexed(IndexB.Index_Cnt, 0, 0);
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

//PreDepth(Front to Back) / Translucent(Back to Front) : CamItem 기준 깊이로 정렬한 Index 배열
std::vector<size_t> Renderer::SortMeshIndexByDepth(const std::vector<RenderingData::MeshRenderItem>& RenderList, const RenderingData::CameraItem& CamItem, bool bFrontToBack)
{
	std::vector<size_t> SortedIndex(RenderList.size());
	for (size_t i = 0; i < SortedIndex.size(); ++i) SortedIndex[i] = i;

	std::sort(SortedIndex.begin(), SortedIndex.end(), [this, &RenderList, &CamItem, bFrontToBack](size_t Left, size_t Right)
	{
		float LeftDepth = CalculateDistanceFromCamera(RenderList[Left], CamItem);
		float RightDepth = CalculateDistanceFromCamera(RenderList[Right], CamItem);

		return bFrontToBack ? (LeftDepth < RightDepth) : (LeftDepth > RightDepth);
	});

	return SortedIndex;
}

//Shadow : 광원 위치를 Cam으로 하여 가시성(bCastShadow)인 항목만 남기고 깊이(Bounding Sphere 중심)로 정렬한 Index 배열
std::vector<size_t> Renderer::SortMeshIndexForShadow(const std::vector<RenderingData::MeshRenderItem>& RenderList, const RenderingData::CameraItem& CamItem)
{
	std::vector<size_t> SortedIndex;
	SortedIndex.reserve(RenderList.size());

	for (size_t i = 0; i < RenderList.size(); ++i)
	{
		if (RenderList[i].bCastShadow) SortedIndex.push_back(i);
	}

	std::sort(SortedIndex.begin(), SortedIndex.end(), [this, &RenderList, &CamItem](size_t Left, size_t Right)
	{
		return CalculateDistanceFromCamera(RenderList[Left], CamItem) < CalculateDistanceFromCamera(RenderList[Right], CamItem);
	});

	return SortedIndex;
}

//UI : 지정된 Priority로 정렬한 Index 배열
std::vector<size_t> Renderer::SortUIIndexByPriority(const std::vector<RenderingData::UIContextItem>& RenderList)
{
	std::vector<size_t> SortedIndex(RenderList.size());
	for (size_t i = 0; i < SortedIndex.size(); ++i) SortedIndex[i] = i;

	std::sort(SortedIndex.begin(), SortedIndex.end(), [&RenderList](size_t Left, size_t Right)
	{
		return RenderList[Left].Priority < RenderList[Right].Priority;
	});

	return SortedIndex;
}

//카메라(또는 그에 대응하는 시점) 사용 시 Cascade별 LightVP를 계산해 CascadeShadowMapRenderPass()로 ShadowMap만 그리고, 계산된 CascadeShadowConstBuffer를 Light별로 반환
std::vector<RenderingData::CascadeShadowConstBuffer> Renderer::UpdateCascadeShadowMaps(const RenderingData::CameraItem& CamItem)
{
	std::vector<RenderingData::CascadeShadowConstBuffer> CascadeShadowCBList;

	for (RenderingData::FPCascadeShadowRenderItem& CascadeShadowItem : CascadeShadowList)
	{
		std::vector<RenderingData::FPCascadeNearFar> CascadeNearFarList = CalculateCascadeNearFar(CamItem.Zn, CamItem.Zf, CascadeShadowItem.CascadeCount, CascadeShadowItem.DynamicShadowDistance, CascadeShadowItem.CascadeSplitLambda);
		std::vector<RenderingData::FPCascadeFrustum> CascadeFrustumList = CalculateFrustumCascade(CamItem, CascadeNearFarList);

		RenderingData::CascadeShadowConstBuffer CascadeShadowCB{};
		CascadeShadowCB.CascadeCount = static_cast<unsigned int>(CascadeFrustumList.size());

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

		for (size_t CascadeIndex = 0; CascadeIndex < CascadeFrustumList.size() && CascadeIndex < RenderingData::Cascade_MAX; ++CascadeIndex)
		{
			float LightDepthRange = 0.0f;
			FPVector3 LightPosition;
			FPMatrix LightVP = CalculateCascadeLightViewProj(CascadeNearFarList[CascadeIndex], CascadeFrustumList[CascadeIndex], CascadeShadowItem, LightDepthRange, LightPosition);

			if (CascadeIndex == 0) NearestCascadeLightPosition = LightPosition;

			ShadowCascadeCB.LightViewProj[CascadeIndex] = LightVP;

			CascadeShadowCB.mLightViewProj[CascadeIndex] = LightVP;
			CascadeShadowCB.CascadeNear[CascadeIndex].x = CascadeNearFarList[CascadeIndex].Near;
			CascadeShadowCB.CascadeFar[CascadeIndex].x = CascadeNearFarList[CascadeIndex].Far;
			CascadeShadowCB.CascadeDepthRange[CascadeIndex].x = LightDepthRange;
		}

		//Cascade가 하나도 없으면(CascadeCount == 0) ShadowMap을 그릴 필요가 없음 (기존 Per-Cascade Loop가 비어 그려지지 않던 것과 동일)
		if (!CascadeFrustumList.empty())
		{
			CascadeShadowMapRenderPass(CascadeShadowItem, ShadowCascadeCB, NearestCascadeLightPosition);
		}

		CascadeShadowCBList.push_back(CascadeShadowCB);
	}

	//Geometry Shader는 Cascade Shadow Map Rendering 전용. 이 함수가 끝나면 곧바로 Opaque/Masked/Translucent 등
	//일반 Mesh RenderPass가 이어지므로, 거기서도 계속 GS가 Bind된 채로 남아(VS 출력 구조가 ShadowVSOutput과 전혀 다름에도
	//GS에 그대로 흘러들어가) 렌더링이 깨지지 않도록 여기서 반드시 해제
	//(DepthStencilArray 내용 자체의 Clear는 아직 이 Shadow Map을 샘플링해야 할 메인 Pass가 남아있어 ClearCascadeShadowMaps에서 별도로, 더 나중에 수행)
	Device.ResetGeometryShader();

	return CascadeShadowCBList;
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
	NormalRenderList.clear();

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

		RenderingData::NormalRenderItem NormalRenderData;
		NormalRenderData.MeshPath = *(RenderItemData.MeshPath);
		NormalRenderData.Location = *(RenderItemData.Location);
		NormalRenderData.Rotation = *(RenderItemData.Rotation);
		NormalRenderData.Scale = *(RenderItemData.Scale);
		NormalRenderData.NormalLength = *(RenderItemData.NormalLength);
		NormalRenderData.VertexShaderPath = *(RenderItemData.VertexShaderPath);
		NormalRenderData.PixelShaderPath = *(RenderItemData.PixelShaderPath);

		RenderingData::NormalDebugItem NormalItem;
		NormalItem.NormalLength = NormalRenderData.NormalLength;
		//모델링 행렬 계산
		FPMatrix WorldMatrix = ((NormalRenderData.Scale) * (NormalRenderData.Rotation) * (NormalRenderData.Location));

		const DirectX::XMMATRIX World = WorldMatrix.Matrix;
		//역행렬이 존재하는지 확인
		float Determinant = DirectX::XMVectorGetX(DirectX::XMMatrixDeterminant(World));

		if (!std::isfinite(Determinant) || std::abs(Determinant) < 1e-8f)
		{
			// 이 Mesh의 Normal Debug 렌더링 생략
			continue;
		}

		NormalItem.NormalMatrix = DirectX::XMMatrixTranspose(DirectX::XMMatrixInverse(nullptr, World));

		//VB 설정
		FPConstantBufferRenderDataUtil::AddConstantBuffer(NormalRenderData.VertexConstBuffer, 2, NormalItem);

		this->NormalRenderList.push_back(NormalRenderData);

		//뒷면 노말
		NormalItem.NormalSign = -1.0f;
		FPConstantBufferRenderDataUtil::UpdateConstantBuffer(NormalRenderData.VertexConstBuffer, 0, NormalItem);
		this->NormalRenderList.push_back(NormalRenderData);
	}
}

void Renderer::CreateSceneCaptureList()
{
	//List에 값이 있다면 우선 비운
	SceneCaptureList.clear();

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
			RenderingData::SceneCaptureItem RenderSceneCaptureItem;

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

			this->SceneCaptureList.push_back(RenderSceneCaptureItem);
		}

		//CaptureEveryFrame을 따라감  (true면 계속 true, False면 호출시만 Capture 될꺼임)
		*(SceneCaptureItem.CaptureThisFrame) = CaptureEveryFrame;
	}
}

void Renderer::CreatePlanarReflectionList()
{
	PlanarReflectionList.clear();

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
			RenderingData::PlanarReflectionItem RenderPlanarReflectionItem;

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

			this->PlanarReflectionList.push_back(RenderPlanarReflectionItem);
		}

		*(PlanarReflectionItem.CaptureThisFrame) = CaptureEveryFrame;
	}
}

void Renderer::PlanarReflectionRenderPass(const RenderingData::CameraItem& CamItem)
{
	if (PlanarReflectionList.empty()) return;

	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	bool bAnyDrawn = false;
	std::vector<std::string> UsedDepthStencils;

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

		std::vector<RenderingData::CascadeShadowConstBuffer> ShadowList = UpdateCascadeShadowMaps(ReflectedCamera);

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

		Device.SetCurrentRenderPass(FPRenderPassName::PlanarReflectionRenderPass);
		for (const RenderingData::MeshRenderItem& RenderItem : SkyBoxRenderList)
		{
			if (std::find(PlanarReflectionItem.HiddenActors.begin(), PlanarReflectionItem.HiddenActors.end(), RenderItem.ActorName) != PlanarReflectionItem.HiddenActors.end()) continue;
			DrawMeshRenderItem(RenderItem, ReflectedCamera, AssetManager, FPDefaultAssetName::DepthStencilState_DepthWriteOff, 0, false, false, true, PlanarReflectionItem.Plane);
		}

		//ReflectedCamera 기준 Opaque/Masked : Front to Back, Translucent : Back to Front
		std::vector<size_t> OpaqueSortedIndex = SortMeshIndexByDepth(OpaqueRenderList, ReflectedCamera, true);
		std::vector<size_t> MaskedSortedIndex = SortMeshIndexByDepth(MaskedRenderList, ReflectedCamera, true);
		std::vector<size_t> TranslucentSortedIndex = SortMeshIndexByDepth(TranslucentRenderList, ReflectedCamera, false);

		//Opaque/Masked : Shadow List 개수만큼 Pass를 반복 수행 (Cascade Shadow를 지는 Light 수만큼 Mesh를 다시 그림)
		for (size_t ShadowIndex = 0; ShadowIndex < ShadowList.size(); ++ShadowIndex)
		{
			const RenderingData::CascadeShadowConstBuffer& ShadowItem = ShadowList[ShadowIndex];

			for (size_t Index : OpaqueSortedIndex)
			{
				const RenderingData::MeshRenderItem& RenderItem = OpaqueRenderList[Index];
				if (std::find(PlanarReflectionItem.HiddenActors.begin(), PlanarReflectionItem.HiddenActors.end(), RenderItem.ActorName) != PlanarReflectionItem.HiddenActors.end()) continue;
				DrawMeshRenderItem(RenderItem, ReflectedCamera, AssetManager, FPDefaultAssetName::DepthStencilState_DepthOn, 0, false, true, true, PlanarReflectionItem.Plane, FPMatrix(), 0.0f, 0.0f, ShadowItem, (unsigned int)ShadowIndex);
			}

			for (size_t Index : MaskedSortedIndex)
			{
				const RenderingData::MeshRenderItem& RenderItem = MaskedRenderList[Index];
				if (std::find(PlanarReflectionItem.HiddenActors.begin(), PlanarReflectionItem.HiddenActors.end(), RenderItem.ActorName) != PlanarReflectionItem.HiddenActors.end()) continue;
				DrawMeshRenderItem(RenderItem, ReflectedCamera, AssetManager, FPDefaultAssetName::DepthStencilState_DepthOn, 0, false, true, true, PlanarReflectionItem.Plane, FPMatrix(), 0.0f, 0.0f, ShadowItem, (unsigned int)ShadowIndex);
			}
		}

		//Decal : 이 Reflection View당 1회만, Masked 이후 Translucent 이전에 Reflection Scene Color에 합성
		//반사로 Winding이 뒤집히므로 bFlipCull=true. Owner Actor가 HiddenActors에 있으면 제외
		DecalRenderPass(ReflectedCamera, AssetManager, RTData, DSData, 0.0f, 0.0f, (float)RTInfo.SizeX, (float)RTInfo.SizeY, true, ShadowList[0], 0, &(PlanarReflectionItem.HiddenActors));

		//Translucent : Shadow List 개수만큼 Pass를 반복 수행, Decal이 합성된 이후에 그려짐
		Device.SetCurrentRenderPass(FPRenderPassName::PlanarReflectionRenderPass);
		for (size_t ShadowIndex = 0; ShadowIndex < ShadowList.size(); ++ShadowIndex)
		{
			const RenderingData::CascadeShadowConstBuffer& ShadowItem = ShadowList[ShadowIndex];

			for (size_t Index : TranslucentSortedIndex)
			{
				const RenderingData::MeshRenderItem& RenderItem = TranslucentRenderList[Index];
				if (std::find(PlanarReflectionItem.HiddenActors.begin(), PlanarReflectionItem.HiddenActors.end(), RenderItem.ActorName) != PlanarReflectionItem.HiddenActors.end()) continue;
				DrawMeshRenderItem(RenderItem, ReflectedCamera, AssetManager, FPDefaultAssetName::DepthStencilState_DepthWriteOff, 0, false, true, true, PlanarReflectionItem.Plane, FPMatrix(), 0.0f, 0.0f, ShadowItem, (unsigned int)ShadowIndex);
			}
		}

		Device.ResolveRenderTarget(RTInfo.RenderTragetFormat, RTData.Texture, RTData.ResolveTexture);

		ClearCascadeShadowMaps();

		bAnyDrawn = true;
		if (std::find(UsedDepthStencils.begin(), UsedDepthStencils.end(), PlanarReflectionItem.DepthStencil) == UsedDepthStencils.end())
		{
			UsedDepthStencils.push_back(PlanarReflectionItem.DepthStencil);
		}
	}

	if (!bAnyDrawn) return;

	//이후 Pass에 영향이 없도록 Clip Plane을 다시 비활성화
	RenderingData::ClipPlanarReflectionConstBuffer DisabledClipCB;
	Device.UpdateVertexShaderSubresource(13, reinterpret_cast<const uint8_t*>(&DisabledClipCB), 0, sizeof(RenderingData::ClipPlanarReflectionConstBuffer));

	//이 Pass가 사용한 Depth/Stencil은 다음 사용 전에 깨끗이 지워둠 (다음 카메라/다음 프레임 캡처에 이전 깊이가 남지 않도록)
	for (const std::string& DepthStencilName : UsedDepthStencils)
	{
		FPDepthStencilData& UsedDSData = AssetManager->GetDepthStencilData(DepthStencilName);
		FPDepthStencilInfo& UsedDSInfo = AssetManager->HasDepthStencilInfoData(DepthStencilName) ? AssetManager->GetDepthStencilInfoData(DepthStencilName) : AssetManager->GetBuiltInDepthStencilInfoData(DepthStencilName);
		Device.ClearDepthStencilView(UsedDSData.DepthStencilView, UsedDSInfo.ClearDepth, (UINT8)UsedDSInfo.ClearStencil);
	}

	Device.OMSetBlendState(AssetManager->GetBlendStateData(FPDefaultAssetName::BlendState_Default).BlendStateData);
}

HRESULT Renderer::InitializeRenderer(HWND hwnd)
{
	HRESULT hr = CreateDeviceResources(hwnd);
	assert(SUCCEEDED(hr) && "Failed To Initialize Device Resources\n");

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

	//Device 복구로 재호출되어도 이전 Font가 누수되지 않도록 먼저 해제
	FontRelease();
	FontBatch = Device.CreateSpriteBatch();
	Font = Device.CreateSpriteFont();

	shaderFactory = &ShaderFactory::GetShaderFactory();


	//9232B의 ConstBuffer 생성
	Device.CreateVertexShaderConstBuffer(9232);
	Device.CreatePixelShaderConstBuffer(9232);

	//Cascade Shadow Map Layered Rendering 전용 Geometry Shader ConstBuffer 생성 (FPShadowCascadeConstBuffer : 528B)
	Device.CreateGeometryShaderConstBuffer(9232);

	return hr;
}

//Device 소유 객체 해제 (Font는 Device의 Context를 붙잡고 있으므로 Device보다 먼저 해제)
//Asset은 해제하지 않음 : FPAssetManager::ReleaseAllAssetData가 별도로 담당
void Renderer::ReleaseDeviceResources()
{
	FontRelease();
	Device.ReleaseDeviceResources();
}

//Device 소유 객체 재생성 : 성공하면 Device 소실 상태를 해제
HRESULT Renderer::RecreateDeviceResources(HWND hwnd)
{
	HRESULT hr = CreateDeviceResources(hwnd);
	if (FAILED(hr)) return hr;

	Device.ClearDeviceLost();

	return hr;
}

void Renderer::DrawSceneCaptureMeshItem(const RenderingData::MeshRenderItem& RenderItem, const RenderingData::SceneCaptureItem& CaptureItem, FPAssetManager* AssetManager, const std::string& DepthStencilState, const FPMatrix& ReflectionViewProj, float ReflectionWeight, float FresnelBias, const RenderingData::CascadeShadowConstBuffer& ShadowItem, unsigned int ShadowIndex)
{
	RenderingData::MVPConstBuffer MVPCB;

	//Skip Actors hidden from this Capture
	if (std::find(CaptureItem.HiddenActors.begin(), CaptureItem.HiddenActors.end(), RenderItem.ActorName) != CaptureItem.HiddenActors.end())
	{
		return;
	}

	//Fill/Cull mode Set
	SetRasterizerState(AssetManager, bFill, !(RenderItem.TwoSided));

	//Material이 지정한 DepthStencilState/BlendState 적용 (ZEnable이 꺼져 있으면 디버그용으로 깊이 테스트 끔)
	FPDepthStencilStateData& DepthStencilStateData = AssetManager->GetDepthStencilStateData(ZEnable ? DepthStencilState : FPDefaultAssetName::DepthStencilState_DepthOff);
	Device.OMSetDepthStencilState(DepthStencilStateData.DepthStencilData);

	FPBlendStateData& BlendStateData = AssetManager->GetBlendStateData(RenderItem.BlendState);
	Device.OMSetBlendState(BlendStateData.BlendStateData);

	std::tuple<void*, void*, void*> VertexShaderData = AssetManager->GetVertexShader(RenderItem.VertexShaderPath);
	std::pair<void*, void*> PixelShaderData = AssetManager->GetPixelShader(RenderItem.PixelShaderPath);

	//Input Layout Set
	Device.IASetInputLayout(std::get<2>(VertexShaderData));

	//Shader Set
	Device.VSSetShader(std::get<0>(VertexShaderData));
	Device.PSSetShader(std::get<0>(PixelShaderData));

	//Shader ConstBuffer Set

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

	//Texture Set
	const std::vector<FPReflectionResourceInfo>& Resources = RenderItem.Resources;

	for (const FPReflectionResourceInfo& TextureItem : Resources)
	{
		void* TextureData = nullptr;
		//Texture Resolve
		if (TextureItem.TextureType == Texture2D) { TextureData = AssetManager->GetTextureData(TextureItem.AssetName).ShaderResourceView; }
		if (TextureItem.TextureType == Texture2DArray) { TextureData = AssetManager->GetTextureArrayData(TextureItem.AssetName).TextureArraySRV; }
		if (TextureItem.TextureType == RenderTargetTexture2D) { TextureData = AssetManager->GetRenderTargetData(TextureItem.AssetName).ShaderResourceView; }
		if (TextureItem.TextureType == DepthStencilTexture2D) { TextureData = AssetManager->GetDepthStencilData(TextureItem.AssetName).ShaderResourceView; }
		if (TextureItem.TextureType == StencilTexture2D) { TextureData = AssetManager->GetDepthStencilData(TextureItem.AssetName).StencilShaderResourceView; }
		if (TextureItem.TextureType == CubeMap) { TextureData = AssetManager->GetTextureData(TextureItem.AssetName).ShaderResourceView; }

		Device.PSSetShaderResources(TextureItem.Slot, 1, TextureData);
	}
	//Texture Set End.

	//Sampler Set
	const std::vector<FPReflectionSamplerInfo>& Samplers = RenderItem.Samplers;

	for (const FPReflectionSamplerInfo& SamplerItem : Samplers)
	{
		Device.PSSetSamplers(SamplerItem.Slot, 1, AssetManager->GetSamplerStateData(SamplerItem.SamplerType).SamplerStateData);
	}
	//Sampler Set End.


	//SkyLight 환경맵 텍스처/샘플러 고정 바인딩 (EnvTex : t127, EnvSampler : s15)
	void* EnvTextureData = nullptr;
	if (!FPSkyLightList.empty() && AssetManager->HasTextureData(FPSkyLightList[0].SphereMap))
	{
		EnvTextureData = AssetManager->GetTextureData(FPSkyLightList[0].SphereMap).ShaderResourceView;
	}
	Device.PSSetShaderResources(127, 1, EnvTextureData);
	Device.PSSetSamplers(15, 1, AssetManager->GetSamplerStateData(FPDefaultAssetName::SamplerState_TriLinearSphereMap).SamplerStateData);

	//IBL IrradianceMap(t126) / PrefilteredMap(t125) : SphereMap으로부터 구워낸 결과, 없으면(아직 안 구움) null 바인딩
	void* IrradianceTextureData = nullptr;
	void* PrefilteredTextureData = nullptr;
	if (!FPSkyLightList.empty())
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

	//CSM 상수버퍼/그림자맵/샘플러 Set (b13, CascadeShadowMap : t123, ShadowSampler : s13)
	//Material의 Resources/Samplers 리플렉션 목록에는 CascadeShadowMap/ShadowSampler도 선언돼 있지만 AssetName이 비어 있어,
	//위 Texture/Sampler 바인딩 루프가 null로 덮어씀. EnvTex/EnvSampler와 동일하게 마지막에 다시 Set
	void* CSMTextureData = nullptr;
	if (ShadowIndex < CascadeShadowList.size() && AssetManager->HasDepthStencilArrayData(CascadeShadowList[ShadowIndex].CascadeShadowMapName))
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
	FPVertexBufferData PositionVB = AssetManager->GetPositionVertexBuffer(RenderItem.NodeName);
	FPVertexBufferData NormalVB = AssetManager->GetNormalVertexBuffer(RenderItem.NodeName);
	FPVertexBufferData ColorVB = AssetManager->GetColorVertexBuffer(RenderItem.NodeName);
	FPVertexBufferData UVVB = AssetManager->GetUVVertexBuffer(RenderItem.NodeName);
	FPIndexBufferData IndexB = AssetManager->GetIndexBuffer(RenderItem.NodeName);
	FPVertexBufferData TangentVB = AssetManager->GetTangentVertexBuffer(RenderItem.NodeName);

	//World/View/Proj 행렬 계산 (HLSL은 행 기준이므로 연산 순서는 HLSL과 반대로)
	MVPCB.WorldMatrix = ((RenderItem.Scale) * (RenderItem.Rotation) * (RenderItem.Location)).Matrix;
	MVPCB.InverseWorldMatrix = DirectX::XMMatrixInverse(nullptr, MVPCB.WorldMatrix);
	MVPCB.TranseposeWorldMatrix = DirectX::XMMatrixTranspose(MVPCB.WorldMatrix);
	MVPCB.InverseTranseposeWorldMatrix = DirectX::XMMatrixTranspose(MVPCB.InverseWorldMatrix);

	MVPCB.ViewMatrix = CaptureItem.View.Matrix;
	MVPCB.InverseViewMatrix = DirectX::XMMatrixInverse(nullptr, MVPCB.ViewMatrix);
	MVPCB.TranseposeViewMatrix = DirectX::XMMatrixTranspose(MVPCB.ViewMatrix);
	MVPCB.InverseTranseposeViewMatrix = DirectX::XMMatrixTranspose(MVPCB.InverseViewMatrix);

	MVPCB.ProjMatrix = CaptureItem.Projection.Matrix;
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

	//Object ConstBuffer Update
	Device.UpdateVertexShaderSubresource(0, reinterpret_cast<const uint8_t*>(&MVPCB), 0, 1280);
	RenderingData::ClipPlanarReflectionConstBuffer ClipCB;
	ClipCB.ReflectionViewProj = ReflectionViewProj;
	ClipCB.ReflectionWeight = ReflectionWeight;
	ClipCB.FresnelBias = FresnelBias;
	Device.UpdateVertexShaderSubresource(13, reinterpret_cast<const uint8_t*>(&ClipCB), 0, sizeof(RenderingData::ClipPlanarReflectionConstBuffer));

	//Specular IBL과 Planar Reflection을 섞는 가중치도 같은 버퍼(ClipPlanarReflectionConstBuffer)에 담겨 전달됨
	//(Pixel Shader는 CascadeShadowConstBuffer가 이미 b13을 쓰므로 PS에는 b12로 바인딩)
	Device.UpdatePixelShaderSubresource(12, reinterpret_cast<const uint8_t*>(&ClipCB), 0, sizeof(RenderingData::ClipPlanarReflectionConstBuffer));

	Device.UpdatePixelShaderSubresource(0, reinterpret_cast<const uint8_t*>(&MVPCB), 0, 1280);

	Device.IASetVertexBuffers(0, 1, PositionVB.VertexBuffer, &(PositionVB.Stride), &(PositionVB.Offset));
	Device.IASetVertexBuffers(1, 1, NormalVB.VertexBuffer, &(NormalVB.Stride), &(NormalVB.Offset));
	Device.IASetVertexBuffers(2, 1, ColorVB.VertexBuffer, &(ColorVB.Stride), &(ColorVB.Offset));
	Device.IASetVertexBuffers(3, 1, UVVB.VertexBuffer, &(UVVB.Stride), &(UVVB.Offset));
	Device.IASetVertexBuffers(4, 1, TangentVB.VertexBuffer, &(TangentVB.Stride), &(TangentVB.Offset));
	Device.IASetIndexBuffers(IndexB.IndexBuffer, IndexB.Offset);

	Device.DrawIndexed(IndexB.Index_Cnt, 0, 0);																//Draw Call
}

void Renderer::SceneCaptureRenderPass()
{
	//BackBuffer RenderTarget / DepthStencil Default Set
	FPDepthStencilData& BackBufferDepthStencilData = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager())->GetDepthStencilData(FPDefaultAssetName::DepthStencil_BackBuffer);
	Device.OMSetBackBufferRenderTargets(1, BackBufferDepthStencilData.DepthStencilView);

	//Constant Buffer Slot 14 Set
	for (int i = 0; i < 14; ++i)
	{
		Device.VSSetConstantBuffers(i, 1);
		Device.PSSetConstantBuffers(i, 1);
	}

	if (SceneCaptureList.empty()) return;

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

		PlanarReflectionRenderPass(CaptureCamItem);

		//Cascade Shadow Map 계산 및 Cascade별 RenderPass 호출
		UpdateCascadeShadowMaps(CaptureCamItem);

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

		Device.SetCurrentRenderPass(FPRenderPassName::SceneCaptureRenderPass);
		for (const RenderingData::MeshRenderItem& RenderItem : SkyBoxRenderList)
		{
			DrawSceneCaptureMeshItem(RenderItem, CaptureItem, AssetManager, FPDefaultAssetName::DepthStencilState_DepthWriteOff);
		}

		PlanarReflectionOpaqueSceneCaptureRenderPass(CaptureItem, CaptureCamItem, AssetManager);
		//SceneCapture Opaque : Front to Back
		Device.SetCurrentRenderPass(FPRenderPassName::SceneCaptureRenderPass);
		{
			std::vector<size_t> SortedIndex = SortMeshIndexByDepth(OpaqueRenderList, CaptureCamItem, true);
			for (size_t Index : SortedIndex)
			{
				DrawSceneCaptureMeshItem(OpaqueRenderList[Index], CaptureItem, AssetManager, FPDefaultAssetName::DepthStencilState_DepthOn);
			}
		}

		PlanarReflectionMaskedSceneCaptureRenderPass(CaptureItem, CaptureCamItem, AssetManager);
		//SceneCapture Masked : Front to Back
		Device.SetCurrentRenderPass(FPRenderPassName::SceneCaptureRenderPass);
		{
			std::vector<size_t> SortedIndex = SortMeshIndexByDepth(MaskedRenderList, CaptureCamItem, true);
			for (size_t Index : SortedIndex)
			{
				DrawSceneCaptureMeshItem(MaskedRenderList[Index], CaptureItem, AssetManager, FPDefaultAssetName::DepthStencilState_DepthOn);
			}
		}

		PlanarReflectionmTranslucentSceneCaptureRenderPass(CaptureItem, CaptureCamItem, AssetManager);
		//SceneCapture Translucent : Back to Front
		Device.SetCurrentRenderPass(FPRenderPassName::SceneCaptureRenderPass);
		{
			std::vector<size_t> SortedIndex = SortMeshIndexByDepth(TranslucentRenderList, CaptureCamItem, false);
			for (size_t Index : SortedIndex)
			{
				DrawSceneCaptureMeshItem(TranslucentRenderList[Index], CaptureItem, AssetManager, FPDefaultAssetName::DepthStencilState_DepthWriteOff);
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

void Renderer::DrawMeshRenderItem(const RenderingData::MeshRenderItem& RenderItem, const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager, const std::string& DepthStencilState, UINT StencilRef, bool bDisablePixelShader, bool bFlipCull, bool bClipPlaneEnabled, const FPVector4& ClipPlane, const FPMatrix& ReflectionViewProj, float ReflectionWeight, float FresnelBias, const RenderingData::CascadeShadowConstBuffer& ShadowItem, unsigned int ShadowIndex)
{
	RenderingData::MVPConstBuffer MVPCB;

	/*
	std::cout << RenderItem.MeshPath << "\n";
	std::cout << RenderItem.TextureList.size() << "\n";
	std::cout << RenderItem.VertexShaderPath << "\n";
	std::cout << RenderItem.PixelShaderPath << "\n";
	*/

	//렌더링 모드 전환
	SetRasterizerState(AssetManager, true, !(RenderItem.TwoSided), bFlipCull);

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
		Device.PSSetSamplers(SamplerItem.Slot, 1, AssetManager->GetSamplerStateData(SamplerItem.SamplerType).SamplerStateData);
	}

	//Sampler 셋팅 End.

	//SkyLight 환경맵 텍스처/샘플러 고정 바인딩 (EnvTex : t127, EnvSampler : s15)
	void* EnvTextureData = nullptr;
	if (!FPSkyLightList.empty() && AssetManager->HasTextureData(FPSkyLightList[0].SphereMap))
	{
		EnvTextureData = AssetManager->GetTextureData(FPSkyLightList[0].SphereMap).ShaderResourceView;
	}
	Device.PSSetShaderResources(127, 1, EnvTextureData);
	Device.PSSetSamplers(15, 1, AssetManager->GetSamplerStateData(FPDefaultAssetName::SamplerState_TriLinearSphereMap).SamplerStateData);

	//IBL IrradianceMap(t126) / PrefilteredMap(t125) : SphereMap으로부터 구워낸 결과, 없으면(아직 안 구움) null 바인딩
	void* IrradianceTextureData = nullptr;
	void* PrefilteredTextureData = nullptr;
	if (!FPSkyLightList.empty())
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

	//CSM 상수버퍼/그림자맵/샘플러 Set (b13, CascadeShadowMap : t123, ShadowSampler : s13)
	void* CSMTextureData = nullptr;
	if (ShadowIndex < CascadeShadowList.size() && AssetManager->HasDepthStencilArrayData(CascadeShadowList[ShadowIndex].CascadeShadowMapName))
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

	FPVertexBufferData PositionVB = AssetManager->GetPositionVertexBuffer(RenderItem.NodeName);
	FPVertexBufferData NormalVB = AssetManager->GetNormalVertexBuffer(RenderItem.NodeName);
	FPVertexBufferData ColorVB = AssetManager->GetColorVertexBuffer(RenderItem.NodeName);
	FPVertexBufferData UVVB = AssetManager->GetUVVertexBuffer(RenderItem.NodeName);
	FPIndexBufferData IndexB = AssetManager->GetIndexBuffer(RenderItem.NodeName);
	FPVertexBufferData TangentVB = AssetManager->GetTangentVertexBuffer(RenderItem.NodeName);
	/*
	std::cout << "<VB Size>" << "\n";
	std::cout << PositionVB.VB_Cnt << "\n";
	std::cout << NormalVB.VB_Cnt << "\n";
	std::cout << ColorVB.VB_Cnt << "\n";
	std::cout << UVVB.VB_Cnt << "\n";
	std::cout << IndexB.Index_Cnt << "\n";
	*/

	//Mesh에서 가져오는 정보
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
	ClipCB.GlobalClipPlane = ClipPlane;
	ClipCB.ClipPlaneEnabled = bClipPlaneEnabled ? 1 : 0;
	ClipCB.ReflectionViewProj = ReflectionViewProj;
	ClipCB.ReflectionWeight = ReflectionWeight;
	ClipCB.FresnelBias = FresnelBias;
	Device.UpdateVertexShaderSubresource(13, reinterpret_cast<const uint8_t*>(&ClipCB), 0, sizeof(RenderingData::ClipPlanarReflectionConstBuffer));

	//Specular IBL과 Planar Reflection을 섞는 가중치(ReflectionWeight, Material이 아니라 반사 컴포넌트가 공급)도
	//같은 버퍼(ClipPlanarReflectionConstBuffer)에 담겨 전달됨
	//(Pixel Shader는 CascadeShadowConstBuffer가 이미 b13을 쓰므로 PS에는 b12로 바인딩)
	Device.UpdatePixelShaderSubresource(12, reinterpret_cast<const uint8_t*>(&ClipCB), 0, sizeof(RenderingData::ClipPlanarReflectionConstBuffer));

	Device.UpdatePixelShaderSubresource(0, reinterpret_cast<const uint8_t*>(&MVPCB), 0, 1280);

	Device.IASetVertexBuffers(0, 1, PositionVB.VertexBuffer, &(PositionVB.Stride), &(PositionVB.Offset));
	Device.IASetVertexBuffers(1, 1, NormalVB.VertexBuffer, &(NormalVB.Stride), &(NormalVB.Offset));
	Device.IASetVertexBuffers(2, 1, ColorVB.VertexBuffer, &(ColorVB.Stride), &(ColorVB.Offset));
	Device.IASetVertexBuffers(3, 1, UVVB.VertexBuffer, &(UVVB.Stride), &(UVVB.Offset));
	Device.IASetVertexBuffers(4, 1, TangentVB.VertexBuffer, &(TangentVB.Stride), &(TangentVB.Offset));
	Device.IASetIndexBuffers(IndexB.IndexBuffer, IndexB.Offset);

	Device.DrawIndexed(IndexB.Index_Cnt, 0, 0);																//Draw Call
}

//MVPConstBuffer(World/View/Proj 및 파생 행렬) 계산 전용 함수 : DrawMeshRenderItem이 하던 계산(Scale*Rotation*Location)과 동일함
RenderingData::MVPConstBuffer Renderer::ComputeMVPConstBuffer(const FPMatrix& Location, const FPMatrix& Rotation, const FPMatrix& Scale, const RenderingData::CameraItem& CamItem)
{
	RenderingData::MVPConstBuffer MVPCB;

	MVPCB.WorldMatrix = ((Scale) * (Rotation) * (Location)).Matrix;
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
void Renderer::DrawIndexedInstancedMeshRenderItem(const RenderingData::MeshRenderItem& RenderItem, const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager, const std::vector<RenderingData::StructuredBufferBindingInfo>& VSInstanceBufferSRVs, const std::vector<RenderingData::StructuredBufferBindingInfo>& PSInstanceBufferSRVs, UINT InstanceCount, const std::string& DepthStencilState, UINT StencilRef, bool bDisablePixelShader, bool bFlipCull, bool bClipPlaneEnabled, const FPVector4& ClipPlane, const FPMatrix& ReflectionViewProj, float ReflectionWeight, float FresnelBias, const RenderingData::CascadeShadowConstBuffer& ShadowItem, unsigned int ShadowIndex)
{
	if (InstanceCount == 0) return;

	//렌더링 모드 전환
	SetRasterizerState(AssetManager, true, !(RenderItem.TwoSided), bFlipCull);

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
		Device.PSSetSamplers(SamplerItem.Slot, 1, AssetManager->GetSamplerStateData(SamplerItem.SamplerType).SamplerStateData);
	}
	//Sampler 셋팅 End.

	//SkyLight 환경맵 텍스처/샘플러 고정 바인딩 (EnvTex : t127, EnvSampler : s15)
	void* EnvTextureData = nullptr;
	if (!FPSkyLightList.empty() && AssetManager->HasTextureData(FPSkyLightList[0].SphereMap))
	{
		EnvTextureData = AssetManager->GetTextureData(FPSkyLightList[0].SphereMap).ShaderResourceView;
	}
	Device.PSSetShaderResources(127, 1, EnvTextureData);
	Device.PSSetSamplers(15, 1, AssetManager->GetSamplerStateData(FPDefaultAssetName::SamplerState_TriLinearSphereMap).SamplerStateData);

	//IBL IrradianceMap(t126) / PrefilteredMap(t125) : SphereMap으로부터 구워낸 결과, 없으면(아직 안 구움) null 바인딩
	void* IrradianceTextureData = nullptr;
	void* PrefilteredTextureData = nullptr;
	if (!FPSkyLightList.empty())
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

	//CSM 상수버퍼/그림자맵/샘플러 Set (b13, CascadeShadowMap : t123, ShadowSampler : s13)
	void* CSMTextureData = nullptr;
	if (ShadowIndex < CascadeShadowList.size() && AssetManager->HasDepthStencilArrayData(CascadeShadowList[ShadowIndex].CascadeShadowMapName))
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

//FPEffectRenderList로부터 이번 프레임에 제출된 Effect(빌보드) 렌더링 데이터를 그린다.
//EffectSystem의 내부 시뮬레이션 상태에는 접근하지 않고, 값 복사된 FPEffectRenderData만 사용한다.
//View 기준(Back to Front)으로 정렬한 뒤, 같은 Mesh/Material(EffectBatchingKey)이 연속으로 나오는 구간을 Instance Batching한다.
void Renderer::EffectRenderPass(const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager)
{
	Device.SetCurrentRenderPass(FPRenderPassName::EffectRenderPass);

	FPEffectRenderList* EffectRenderList = static_cast<FPEffectRenderList*>(FPGameInstance::Get().GetEffectRenderList());
	const std::vector<FPEffectRenderData>& EffectList = EffectRenderList->GetRenderList();

	if (EffectList.empty()) return;

	//Effect Billboard는 모두 같은 Quad Mesh(Plane_StaticMesh)를 공유한다 (판의 Vertex 위치는 Shader에서 재구성)
	FPStaticMesh* QuadMesh = AssetManager->GetStaticMesh(FPDefaultAssetName::StaticMesh_Plane);
	const std::string QuadNodeName = *(QuadMesh->GetNodeName());
	const std::string QuadMeshPath = *(QuadMesh->GetMeshPath());

	DirectX::XMVECTOR CamPos = CamItem.Location.Matrix.r[3];

	//한 Batch(=StructuredBuffer 하나)에 담을 수 있는 Instance 최대 개수. 다 차면 같은 Key라도 바로 Draw하고 새 Batch를 시작한다
	const size_t MaxEffectInstanceCount = 100;

	//투명 Billboard : 뒤에서 앞 순서로 그리도록 카메라 기준 거리로 정렬 (Back to Front)
	std::vector<size_t> SortedIndex(EffectList.size());
	for (size_t i = 0; i < EffectList.size(); ++i) SortedIndex[i] = i;

	std::sort(SortedIndex.begin(), SortedIndex.end(),
		[&](size_t Left, size_t Right)
		{
			DirectX::XMVECTOR LeftPos = DirectX::XMVectorSet(EffectList[Left].Position.x, EffectList[Left].Position.y, EffectList[Left].Position.z, 1.0f);
			DirectX::XMVECTOR RightPos = DirectX::XMVectorSet(EffectList[Right].Position.x, EffectList[Right].Position.y, EffectList[Right].Position.z, 1.0f);

			float LeftDistSq = DirectX::XMVectorGetX(DirectX::XMVector3LengthSq(DirectX::XMVectorSubtract(LeftPos, CamPos)));
			float RightDistSq = DirectX::XMVectorGetX(DirectX::XMVector3LengthSq(DirectX::XMVectorSubtract(RightPos, CamPos)));

			return LeftDistSq > RightDistSq;
		});

	//View 기준 정렬 순서를 유지한 채, 같은 Key(Mesh/Material 내용)가 연속으로 나오는 동안만 한 Batch로 누적한다 (Unordered Map 기반)
	//정렬 순서상 다른 Key가 나오면 그때까지 쌓인 Batch를 바로 Draw하고, 새 Key로 새 Batch를 시작한다
	//MVPCBBatchMap(MVPConstBuffer 배열)과 EffectBatchMap(FXInstanceItem : Axis/Size/Color 배열)을 Key별로 따로 두고, 같은 SV_InstanceID로 짝을 맞춰 쌓는다
	std::unordered_map<RenderingData::EffectBatchingKey, std::vector<RenderingData::MVPConstBuffer>, RenderingData::EffectBatchingKeyHash> MVPCBBatchMap;
	std::unordered_map<RenderingData::EffectBatchingKey, std::vector<RenderingData::FXInstanceItem>, RenderingData::EffectBatchingKeyHash> EffectBatchMap;
	RenderingData::EffectBatchingKey CurrentKey;
	RenderingData::MeshRenderItem BatchRenderItem;
	bool bHasBatch = false;

	for (size_t Index : SortedIndex)
	{
		const FPEffectRenderData& Data = EffectList[Index];
		if (Data.Material == nullptr) continue;

		//Mesh(Quad 고정)와 Material 내부 요소(Shader / BlendState / Detail / Texture 등)가 전부 같은지로 Batch 구분
		//Material 포인터만 비교하면, 서로 다른 Material 인스턴스가 내용이 같아도 Batching되지 못하므로 내용으로 비교함
		RenderingData::EffectBatchingKey NewKey;
		NewKey.NodeName = QuadNodeName;
		NewKey.VertexShaderPath = *(Data.Material->GetVertexShader());
		NewKey.PixelShaderPath = *(Data.Material->GetPixelShader());
		NewKey.BlendState = *(Data.Material->GetBlendState());
		NewKey.Detail = *(Data.Material->GetDetail());
		NewKey.TwoSided = *(Data.Material->GetTwoSided());
		NewKey.bIsSky = *(Data.Material->GetIsSky());
		NewKey.bUsePlanarForwardReflections = *(Data.Material->GetUsePlanarForwardReflections());
		NewKey.Resources = Data.Material->GetReflectionData()->Resources;
		NewKey.Samplers = Data.Material->GetReflectionData()->Samplers;

		//정렬 순서상 바로 앞과 Key가 다르거나, 같은 Key라도 Instance 개수가 한도(MaxEffectInstanceCount)에 닿았으면
		//그때까지 쌓인 Batch를 지금 바로 그린다
		if (bHasBatch && (!(NewKey == CurrentKey) || EffectBatchMap[CurrentKey].size() >= MaxEffectInstanceCount))
		{
			std::vector<RenderingData::MVPConstBuffer>& FinishedMVPCBs = MVPCBBatchMap[CurrentKey];
			std::vector<RenderingData::FXInstanceItem>& FinishedInstances = EffectBatchMap[CurrentKey];
			if (!FinishedInstances.empty())
			{
				AssetManager->MakeStructuredBuffer(FPDefaultAssetName::StructuredBuffer_FXEffectMVPCB, (void*)FinishedMVPCBs.data(), sizeof(RenderingData::MVPConstBuffer), static_cast<unsigned int>(FinishedMVPCBs.size()));
				FPStructuredBufferData& MVPCBBufferData = AssetManager->GetStructuredBufferData(FPDefaultAssetName::StructuredBuffer_FXEffectMVPCB);

				AssetManager->MakeStructuredBuffer(FPDefaultAssetName::StructuredBuffer_FXEffectInstance, (void*)FinishedInstances.data(), sizeof(RenderingData::FXInstanceItem), static_cast<unsigned int>(FinishedInstances.size()));
				FPStructuredBufferData& InstanceBufferData = AssetManager->GetStructuredBufferData(FPDefaultAssetName::StructuredBuffer_FXEffectInstance);

				//MVPConstBuffer 배열(Slot 0)과 FXInstanceItem 배열(Slot 10)을 VS/PS에 각각 따로 넘김 (지금은 둘 다 VS·PS 모두 필요해 같은 목록을 둘 다에 줌)
				std::vector<RenderingData::StructuredBufferBindingInfo> VSInstanceBufferSRVs;
				VSInstanceBufferSRVs.push_back({ MVPCBBufferData.ShaderResourceView, 0 });
				VSInstanceBufferSRVs.push_back({ InstanceBufferData.ShaderResourceView, 10 });

				std::vector<RenderingData::StructuredBufferBindingInfo> PSInstanceBufferSRVs;
				PSInstanceBufferSRVs.push_back({ MVPCBBufferData.ShaderResourceView, 0 });
				PSInstanceBufferSRVs.push_back({ InstanceBufferData.ShaderResourceView, 10 });

				DrawIndexedInstancedMeshRenderItem(BatchRenderItem, CamItem, AssetManager, VSInstanceBufferSRVs, PSInstanceBufferSRVs, static_cast<UINT>(FinishedInstances.size()), FPDefaultAssetName::DepthStencilState_DepthWriteOff);

				FinishedMVPCBs.clear();
				FinishedInstances.clear();
			}
			bHasBatch = false;
		}

		//새 Batch 시작 : 대표 RenderItem(Mesh/Material 관련 값)을 이번 Key로 다시 구성
		if (!bHasBatch)
		{
			CurrentKey = NewKey;

			BatchRenderItem = RenderingData::MeshRenderItem();
			BatchRenderItem.MeshPath = QuadMeshPath;
			BatchRenderItem.NodeName = QuadNodeName;

			BatchRenderItem.TwoSided = NewKey.TwoSided;
			BatchRenderItem.BlendState = NewKey.BlendState;
			BatchRenderItem.Detail = NewKey.Detail;
			BatchRenderItem.bIsSky = NewKey.bIsSky;
			BatchRenderItem.bUsePlanarForwardReflections = NewKey.bUsePlanarForwardReflections;
			BatchRenderItem.StencilRefValue = 0;
			BatchRenderItem.bCustomDepthStencil = false;
			BatchRenderItem.bCastShadow = false;

			//Instance별 World(MVPCB)는 별개의 StructuredBuffer(StructuredBuffer_FXEffectMVPCB)로 전달되고 DrawIndexedInstancedMeshRenderItem은
			//이 값을 더 이상 쓰지 않으므로 의미는 없지만, MeshRenderItem의 기본값 규약상 Identity로 둔다
			BatchRenderItem.Location = FPMatrix();
			BatchRenderItem.Rotation = FPMatrix();
			BatchRenderItem.Scale = FPMatrix();

			BatchRenderItem.VertexShaderPath = NewKey.VertexShaderPath;
			BatchRenderItem.PixelShaderPath = NewKey.PixelShaderPath;

			BatchRenderItem.Resources = NewKey.Resources;
			BatchRenderItem.Samplers = NewKey.Samplers;

			BatchRenderItem.VertexConstBuffer = *(Data.Material->GetVertexConstantBufferRenderData());
			BatchRenderItem.PixelConstBuffer = *(Data.Material->GetPixelConstantBufferRenderData());

			bHasBatch = true;
		}

		//이번 Effect 항목을 Instance 데이터로 변환해 현재 Batch에 쌓는다
		//Position을 Location으로 삼아 DrawMeshRenderItem과 동일한 방식(Scale*Rotation*Location)으로 Instance별 MVPCB를 계산
		RenderingData::MVPConstBuffer InstanceMVPCB = ComputeMVPConstBuffer(MatrtixTranslation(Data.Position), FPMatrix(), FPMatrix(), CamItem);

		RenderingData::FXInstanceItem Instance;
		Instance.Axis = Data.Axis;
		Instance.Size = Data.Size;
		Instance.Color = Data.Color;

		MVPCBBatchMap[CurrentKey].push_back(InstanceMVPCB);
		EffectBatchMap[CurrentKey].push_back(Instance);
	}

	//정렬이 끝난 뒤 마지막으로 쌓인 Batch는 반드시 Draw
	if (bHasBatch)
	{
		std::vector<RenderingData::MVPConstBuffer>& FinishedMVPCBs = MVPCBBatchMap[CurrentKey];
		std::vector<RenderingData::FXInstanceItem>& FinishedInstances = EffectBatchMap[CurrentKey];
		if (!FinishedInstances.empty())
		{
			AssetManager->MakeStructuredBuffer(FPDefaultAssetName::StructuredBuffer_FXEffectMVPCB, (void*)FinishedMVPCBs.data(), sizeof(RenderingData::MVPConstBuffer), static_cast<unsigned int>(FinishedMVPCBs.size()));
			FPStructuredBufferData& MVPCBBufferData = AssetManager->GetStructuredBufferData(FPDefaultAssetName::StructuredBuffer_FXEffectMVPCB);

			AssetManager->MakeStructuredBuffer(FPDefaultAssetName::StructuredBuffer_FXEffectInstance, (void*)FinishedInstances.data(), sizeof(RenderingData::FXInstanceItem), static_cast<unsigned int>(FinishedInstances.size()));
			FPStructuredBufferData& InstanceBufferData = AssetManager->GetStructuredBufferData(FPDefaultAssetName::StructuredBuffer_FXEffectInstance);

			//MVPConstBuffer 배열(Slot 0)과 FXInstanceItem 배열(Slot 10)을 VS/PS에 각각 따로 넘김 (지금은 둘 다 VS·PS 모두 필요해 같은 목록을 둘 다에 줌)
			std::vector<RenderingData::StructuredBufferBindingInfo> VSInstanceBufferSRVs;
			VSInstanceBufferSRVs.push_back({ MVPCBBufferData.ShaderResourceView, 0 });
			VSInstanceBufferSRVs.push_back({ InstanceBufferData.ShaderResourceView, 10 });

			std::vector<RenderingData::StructuredBufferBindingInfo> PSInstanceBufferSRVs;
			PSInstanceBufferSRVs.push_back({ MVPCBBufferData.ShaderResourceView, 0 });
			PSInstanceBufferSRVs.push_back({ InstanceBufferData.ShaderResourceView, 10 });

			DrawIndexedInstancedMeshRenderItem(BatchRenderItem, CamItem, AssetManager, VSInstanceBufferSRVs, PSInstanceBufferSRVs, static_cast<UINT>(FinishedInstances.size()), FPDefaultAssetName::DepthStencilState_DepthWriteOff);

			FinishedMVPCBs.clear();
			FinishedInstances.clear();
		}
	}
}

void Renderer::PreDepthStencilRenderPass()
{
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
	Device.SetCurrentRenderPass(FPRenderPassName::PreDepthStencilPass);

	FPDepthStencilData& CustomDepthStencilData = AssetManager->GetDepthStencilData(FPDefaultAssetName::DepthStencil_BackBuffer);
	Device.OMSetRenderTargets(0, nullptr, CustomDepthStencilData.DepthStencilView);

	//PreDepth : Front to Back
	std::vector<size_t> SortedIndex = SortMeshIndexByDepth(OpaqueRenderList, CamItem, true);
	for (size_t Index : SortedIndex)
	{
		DrawMeshRenderItem(OpaqueRenderList[Index], CamItem, AssetManager, FPDefaultAssetName::DepthStencilState_DepthOn, 0, true);
	}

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
	Device.SetCurrentRenderPass(FPRenderPassName::CustomDepthStencilPass);

	FPDepthStencilData& CustomDepthStencilData = AssetManager->GetDepthStencilData(FPDefaultAssetName::DepthStencil_Custom);
	Device.OMSetRenderTargets(0, nullptr, CustomDepthStencilData.DepthStencilView);

	for (const RenderingData::MeshRenderItem& RenderItem : OpaqueRenderList)
	{
		if (!RenderItem.bCustomDepthStencil || RenderItem.StencilRefValue == 1) continue;
		DrawMeshRenderItem(RenderItem, CamItem, AssetManager, FPDefaultAssetName::DepthStencilState_DepthOnStencilOn, (UINT)RenderItem.StencilRefValue, true);
	}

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
	Device.SetCurrentRenderPass(FPRenderPassName::SkyBoxRenderPass);

	for (const RenderingData::MeshRenderItem& RenderItem : SkyBoxRenderList)
	{
		DrawMeshRenderItem(RenderItem, CamItem, AssetManager, FPDefaultAssetName::DepthStencilState_DepthWriteOff);
	}
}

void Renderer::OpaqueRenderPass(const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager, const RenderingData::CascadeShadowConstBuffer& ShadowItem, unsigned int ShadowIndex)
{
	Device.SetCurrentRenderPass(FPRenderPassName::OpaqueRenderPass);

	//Opaque : Front to Back
	std::vector<size_t> SortedIndex = SortMeshIndexByDepth(OpaqueRenderList, CamItem, true);
	for (size_t Index : SortedIndex)
	{
		const RenderingData::MeshRenderItem& RenderItem = OpaqueRenderList[Index];

		if (RenderItem.bCustomDepthStencil)
		{
			DrawMeshRenderItem(RenderItem, CamItem, AssetManager, FPDefaultAssetName::DepthStencilState_DepthOnStencilOn, (UINT)RenderItem.StencilRefValue, false, false, false, FPVector4(), FPMatrix(), 0.0f, 0.0f, ShadowItem, ShadowIndex);
		}
		else
		{
			DrawMeshRenderItem(RenderItem, CamItem, AssetManager, FPDefaultAssetName::DepthStencilState_DepthOn, 0, false, false, false, FPVector4(), FPMatrix(), 0.0f, 0.0f, ShadowItem, ShadowIndex);
		}
	}
}

void Renderer::MaskedRenderPass(const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager, const RenderingData::CascadeShadowConstBuffer& ShadowItem, unsigned int ShadowIndex)
{
	Device.SetCurrentRenderPass(FPRenderPassName::MaskedRenderPass);

	//Masked : Front to Back
	std::vector<size_t> SortedIndex = SortMeshIndexByDepth(MaskedRenderList, CamItem, true);
	for (size_t Index : SortedIndex)
	{
		DrawMeshRenderItem(MaskedRenderList[Index], CamItem, AssetManager, FPDefaultAssetName::DepthStencilState_DepthOn, 0, false, false, false, FPVector4(), FPMatrix(), 0.0f, 0.0f, ShadowItem, ShadowIndex);
	}
}

void Renderer::TranslucentRenderPass(const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager, const RenderingData::CascadeShadowConstBuffer& ShadowItem, unsigned int ShadowIndex)
{
	Device.SetCurrentRenderPass(FPRenderPassName::TranslucentRenderPass);

	//Translucent : Back to Front
	std::vector<size_t> SortedIndex = SortMeshIndexByDepth(TranslucentRenderList, CamItem, false);
	for (size_t Index : SortedIndex)
	{
		DrawMeshRenderItem(TranslucentRenderList[Index], CamItem, AssetManager, FPDefaultAssetName::DepthStencilState_DepthWriteOff, 0, false, false, false, FPVector4(), FPMatrix(), 0.0f, 0.0f, ShadowItem, ShadowIndex);
	}
}

//MSAA가 켜진 프로젝트에서는 BackBuffer DepthStencil의 SRV가 Texture2DMS가 되어, Texture2D로 Scene Depth를 읽는
//DefaultDecalPixelShader가 Depth를 올바르게 읽지 못한다(바닥 Mesh의 삼각형 경계를 따라 Decal이 잘려 보이거나
//카메라에 따라 흔들리는 원인). 그래서 Decal을 그리기 직전, Sample 0번 값만 뽑아 1-Sample Render Target(R32F)에
//옮겨 담아 두고 Decal은 그 결과만 읽게 한다. RenderTarget은 최초 1회만 생성하고 이후에는 재사용한다.
void Renderer::ResolveDecalSceneDepth()
{
	//그릴 Decal이 하나도 없으면 Resolve할 필요가 없으므로 RT 생성/바인딩/Draw Call을 전혀 수행하지 않음
	if (DecalRenderList.empty()) { return; }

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

void Renderer::DrawDecalRenderItem(const RenderingData::DecalRenderItem& RenderItem, const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager, const FPRenderTargetData& SceneColor, const FPDepthStencilData& SceneDepth, float ViewportX, float ViewportY, float ViewportWidth, float ViewportHeight, bool bFlipCull, const RenderingData::CascadeShadowConstBuffer& ShadowItem, unsigned int ShadowIndex, bool bUseResolvedSceneDepth)
{
	RenderingData::MVPConstBuffer MVPCB;

	//World/View/Proj 행렬 계산 (기존 Object ConstBuffer 규약과 동일, World 역행렬은 여기서 계산)
	MVPCB.WorldMatrix = RenderItem.WorldMatrix.Matrix;
	MVPCB.InverseWorldMatrix = DirectX::XMMatrixInverse(nullptr, MVPCB.WorldMatrix);

	//Scale이 0이거나 World Matrix가 유효하지 않으면(역행렬이 NaN/Inf) Draw하지 않음
	if (DirectX::XMMatrixIsNaN(MVPCB.InverseWorldMatrix) || DirectX::XMMatrixIsInfinite(MVPCB.InverseWorldMatrix))
	{
		return;
	}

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
	Device.UpdatePixelShaderSubresource(0, reinterpret_cast<const uint8_t*>(&MVPCB), 0, 1280);

	//Decal 전용 Property / Viewport 정보 (PS b11)
	RenderingData::FPDecalConstantBuffer DecalCB;
	DecalCB.DecalColor = RenderItem.DecalColor;
	DecalCB.Viewport = FPVector4(ViewportX, ViewportY, ViewportWidth, ViewportHeight);
	DecalCB.Opacity = RenderItem.Opacity;
	DecalCB.MinFacing = RenderItem.MinFacing;
	DecalCB.MaxFacing = RenderItem.MaxFacing;
	Device.UpdatePixelShaderSubresource(11, reinterpret_cast<const uint8_t*>(&DecalCB), 0, sizeof(RenderingData::FPDecalConstantBuffer));

	//Shader 설정
	std::tuple<void*, void*, void*> VertexShaderData = AssetManager->GetVertexShader(RenderItem.VertexShaderPath);
	std::pair<void*, void*> PixelShaderData = AssetManager->GetPixelShader(RenderItem.PixelShaderPath);

	Device.IASetInputLayout(std::get<2>(VertexShaderData));
	Device.VSSetShader(std::get<0>(VertexShaderData));
	Device.PSSetShader(std::get<0>(PixelShaderData));

	//Material Const Buffer 갱신 (Decal은 Parameters를 쓰지 않으므로 보통 비어 있음)
	for (FPConstantBufferInfo ConstantBufferInfo : RenderItem.VertexConstBuffer.ConstantBuffers)
	{
		Device.UpdateVertexShaderSubresource(ConstantBufferInfo.Slot, RenderItem.VertexConstBuffer.Buffer.data(), static_cast<UINT>(ConstantBufferInfo.Offset), static_cast<UINT>(ConstantBufferInfo.Size));
	}
	for (FPConstantBufferInfo ConstantBufferInfo : RenderItem.PixelConstBuffer.ConstantBuffers)
	{
		Device.UpdatePixelShaderSubresource(ConstantBufferInfo.Slot, RenderItem.PixelConstBuffer.Buffer.data(), static_cast<UINT>(ConstantBufferInfo.Offset), static_cast<UINT>(ConstantBufferInfo.Size));
	}

	//Material Texture/Sampler Binding (BaseColorTexture 등)
	for (const FPReflectionResourceInfo& TextureItem : RenderItem.Resources)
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

	for (const FPReflectionSamplerInfo& SamplerItem : RenderItem.Samplers)
	{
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

	//CSM 상수버퍼/그림자맵/샘플러 Set (b13-PS, CascadeShadowMap : t123, ShadowSampler : s13) - DrawMeshRenderItem과 동일한 규약
	void* CSMTextureData = nullptr;
	if (ShadowIndex < CascadeShadowList.size() && AssetManager->HasDepthStencilArrayData(CascadeShadowList[ShadowIndex].CascadeShadowMapName))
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

	//SkyLight 환경맵 텍스처/샘플러 고정 바인딩 (EnvTex : t127, EnvSampler : s15) - IBL.hlsli의 EnvironmentMap은 실제로 사용하지 않지만 선언되어 있으므로 Null이 아니게 유지
	void* EnvTextureData = nullptr;
	if (!FPSkyLightList.empty() && AssetManager->HasTextureData(FPSkyLightList[0].SphereMap))
	{
		EnvTextureData = AssetManager->GetTextureData(FPSkyLightList[0].SphereMap).ShaderResourceView;
	}
	Device.PSSetShaderResources(127, 1, EnvTextureData);
	Device.PSSetSamplers(15, 1, AssetManager->GetSamplerStateData(FPDefaultAssetName::SamplerState_TriLinearSphereMap).SamplerStateData);

	//IBL IrradianceMap(t126) / PrefilteredMap(t125) : SphereMap으로부터 구워낸 결과, 없으면(아직 안 구움) null 바인딩
	void* IrradianceTextureData = nullptr;
	void* PrefilteredTextureData = nullptr;
	if (!FPSkyLightList.empty())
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

	//RasterizerState : CullMode FRONT 고정 (카메라가 Decal Volume 내부에 있어도 투영되도록 뒷면을 그림)
	//DepthClipEnable을 끈 전용 버전을 사용 : 카메라가 Decal Box에 가까워지거나 내부로 들어가면 Near Plane이
	//Box Mesh를 Clipping해 아무 Pixel도 그려지지 않는(Decal이 사라지는) 문제를 막기 위함
	std::string DecalRasterizerName = FPDefaultAssetName::RasterizerState_DecalCullFront;
	if (bFlipCull) DecalRasterizerName += FPDefaultAssetName::RasterizerState_FrontCounterClockwiseSuffix;
	FPRasterizerStateData& RasterizerStateData = AssetManager->GetRasterizerStateData(DecalRasterizerName);
	Device.RSSetState(RasterizerStateData.RasterizerStateData);

	//DepthStencilState : Depth Test/Write 모두 끔 (Decal은 실제 Geometry를 변경하지 않음)
	FPDepthStencilStateData& DepthStencilStateData = AssetManager->GetDepthStencilStateData(FPDefaultAssetName::DepthStencilState_DepthOff);
	Device.OMSetDepthStencilState(DepthStencilStateData.DepthStencilData);

	//BlendState : Decal 전용 Straight Alpha 고정 (Material이 지정한 BlendState를 사용하지 않음)
	FPBlendStateData& BlendStateData = AssetManager->GetBlendStateData(FPDefaultAssetName::BlendState_DecalAlpha);
	Device.OMSetBlendState(BlendStateData.BlendStateData);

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

	Device.DrawIndexed(IndexB.Index_Cnt, 0, 0);

	//Scene Depth SRV 해제 (바로 다음에 같은 Resource의 DSV가 다시 Bind되므로 SRV가 남아있으면 안 됨)
	Device.PSSetShaderResources(122, 1, nullptr);
}

void Renderer::DecalRenderPass(const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager, const FPRenderTargetData& SceneColor, const FPDepthStencilData& SceneDepth, float ViewportX, float ViewportY, float ViewportWidth, float ViewportHeight, bool bFlipCull, const RenderingData::CascadeShadowConstBuffer& ShadowItem, unsigned int ShadowIndex, const std::vector<std::string>* HiddenActors, bool bUseResolvedSceneDepth)
{
	//유효한 Decal이 없으면 Resource Binding 및 Draw Call을 전혀 수행하지 않음
	if (DecalRenderList.empty()) { return; }

	Device.SetCurrentRenderPass(FPRenderPassName::DecalRenderPass);

	//1. 기존 Scene Color RTV를 유지한 채 DSV만 해제 (Scene Depth를 SRV로 읽어야 하므로 DSV로 동시에 바인딩할 수 없음)
	Device.OMSetRenderTargets(1, SceneColor.RenderTargetView, nullptr);
	Device.SetViewPort(ViewportX, ViewportY, ViewportWidth, ViewportHeight, 0.0f, 1.0f);
	Device.IASetPrimitiveTopology(Topology::TRIANGLELIST);

	for (const RenderingData::DecalRenderItem& RenderItem : DecalRenderList)
	{
		//Reflection View에서는 HiddenActors에 포함된 Owner Actor의 Decal을 제외
		if (HiddenActors != nullptr && std::find(HiddenActors->begin(), HiddenActors->end(), RenderItem.ActorName) != HiddenActors->end())
		{
			continue;
		}

		DrawDecalRenderItem(RenderItem, CamItem, AssetManager, SceneColor, SceneDepth, ViewportX, ViewportY, ViewportWidth, ViewportHeight, bFlipCull, ShadowItem, ShadowIndex, bUseResolvedSceneDepth);
	}

	//기존 Scene Color RTV와 DSV를 복원 (다음 RenderPass, 특히 Translucent가 Depth Test를 사용함)
	Device.OMSetRenderTargets(1, SceneColor.RenderTargetView, SceneDepth.DepthStencilView);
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
	Device.SetCurrentRenderPass(FPRenderPassName::PlanarReflectionOpaqueRenderPass);

	//PlanarReflection Opaque : Front to Back
	std::vector<size_t> SortedIndex = SortMeshIndexByDepth(PlanarReflectionOpaqueRenderList, CamItem, true);
	for (size_t Index : SortedIndex)
	{
		const RenderingData::MeshRenderItem& RenderItem = PlanarReflectionOpaqueRenderList[Index];
		float ReflectionWeight = 0.0f;
		float FresnelBias = 0.0f;
		FPMatrix ReflectionViewProj = ComputePlanarReflectionViewProj(RenderItem.Resources, CamItem, AssetManager, ReflectionWeight, FresnelBias);

		if (RenderItem.bCustomDepthStencil)
		{
			DrawMeshRenderItem(RenderItem, CamItem, AssetManager, FPDefaultAssetName::DepthStencilState_DepthOnStencilOn, (UINT)RenderItem.StencilRefValue, false, false, false, FPVector4(), ReflectionViewProj, ReflectionWeight, FresnelBias, ShadowItem, ShadowIndex);
		}
		else
		{
			DrawMeshRenderItem(RenderItem, CamItem, AssetManager, FPDefaultAssetName::DepthStencilState_DepthOn, 0, false, false, false, FPVector4(), ReflectionViewProj, ReflectionWeight, FresnelBias, ShadowItem, ShadowIndex);
		}
	}
}

void Renderer::PlanarReflectionMaskedRenderPass(const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager, const RenderingData::CascadeShadowConstBuffer& ShadowItem, unsigned int ShadowIndex)
{
	Device.SetCurrentRenderPass(FPRenderPassName::PlanarReflectionMaskedRenderPass);

	//PlanarReflection Masked : Front to Back
	std::vector<size_t> SortedIndex = SortMeshIndexByDepth(PlanarReflectionMaskedRenderList, CamItem, true);
	for (size_t Index : SortedIndex)
	{
		const RenderingData::MeshRenderItem& RenderItem = PlanarReflectionMaskedRenderList[Index];
		float ReflectionWeight = 0.0f;
		float FresnelBias = 0.0f;
		FPMatrix ReflectionViewProj = ComputePlanarReflectionViewProj(RenderItem.Resources, CamItem, AssetManager, ReflectionWeight, FresnelBias);
		DrawMeshRenderItem(RenderItem, CamItem, AssetManager, FPDefaultAssetName::DepthStencilState_DepthOn, 0, false, false, false, FPVector4(), ReflectionViewProj, ReflectionWeight, FresnelBias, ShadowItem, ShadowIndex);
	}
}

void Renderer::PlanarReflectionmTranslucentRenderPass(const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager, const RenderingData::CascadeShadowConstBuffer& ShadowItem, unsigned int ShadowIndex)
{
	Device.SetCurrentRenderPass(FPRenderPassName::PlanarReflectionmTranslucentRenderPass);

	//PlanarReflection Translucent : Back to Front
	std::vector<size_t> SortedIndex = SortMeshIndexByDepth(PlanarReflectionmTranslucentRenderList, CamItem, false);
	for (size_t Index : SortedIndex)
	{
		const RenderingData::MeshRenderItem& RenderItem = PlanarReflectionmTranslucentRenderList[Index];
		float ReflectionWeight = 0.0f;
		float FresnelBias = 0.0f;
		FPMatrix ReflectionViewProj = ComputePlanarReflectionViewProj(RenderItem.Resources, CamItem, AssetManager, ReflectionWeight, FresnelBias);
		DrawMeshRenderItem(RenderItem, CamItem, AssetManager, FPDefaultAssetName::DepthStencilState_DepthWriteOff, 0, false, false, false, FPVector4(), ReflectionViewProj, ReflectionWeight, FresnelBias, ShadowItem, ShadowIndex);
	}
}

void Renderer::PlanarReflectionOpaqueSceneCaptureRenderPass(const RenderingData::SceneCaptureItem& CaptureItem, const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager)
{
	Device.SetCurrentRenderPass(FPRenderPassName::PlanarReflectionOpaqueSceneCaptureRenderPass);

	//PlanarReflection Opaque(SceneCapture) : Front to Back
	std::vector<size_t> SortedIndex = SortMeshIndexByDepth(PlanarReflectionOpaqueRenderList, CamItem, true);
	for (size_t Index : SortedIndex)
	{
		const RenderingData::MeshRenderItem& RenderItem = PlanarReflectionOpaqueRenderList[Index];
		float ReflectionWeight = 0.0f;
		float FresnelBias = 0.0f;
		FPMatrix ReflectionViewProj = ComputePlanarReflectionViewProj(RenderItem.Resources, CamItem, AssetManager, ReflectionWeight, FresnelBias);
		DrawSceneCaptureMeshItem(RenderItem, CaptureItem, AssetManager, FPDefaultAssetName::DepthStencilState_DepthOn, ReflectionViewProj, ReflectionWeight, FresnelBias);
	}
}

void Renderer::PlanarReflectionMaskedSceneCaptureRenderPass(const RenderingData::SceneCaptureItem& CaptureItem, const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager)
{
	Device.SetCurrentRenderPass(FPRenderPassName::PlanarReflectionMaskedSceneCaptureRenderPass);

	//PlanarReflection Masked(SceneCapture) : Front to Back
	std::vector<size_t> SortedIndex = SortMeshIndexByDepth(PlanarReflectionMaskedRenderList, CamItem, true);
	for (size_t Index : SortedIndex)
	{
		const RenderingData::MeshRenderItem& RenderItem = PlanarReflectionMaskedRenderList[Index];
		float ReflectionWeight = 0.0f;
		float FresnelBias = 0.0f;
		FPMatrix ReflectionViewProj = ComputePlanarReflectionViewProj(RenderItem.Resources, CamItem, AssetManager, ReflectionWeight, FresnelBias);
		DrawSceneCaptureMeshItem(RenderItem, CaptureItem, AssetManager, FPDefaultAssetName::DepthStencilState_DepthOn, ReflectionViewProj, ReflectionWeight, FresnelBias);
	}
}

void Renderer::PlanarReflectionmTranslucentSceneCaptureRenderPass(const RenderingData::SceneCaptureItem& CaptureItem, const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager)
{
	Device.SetCurrentRenderPass(FPRenderPassName::PlanarReflectionmTranslucentSceneCaptureRenderPass);

	//PlanarReflection Translucent(SceneCapture) : Back to Front
	std::vector<size_t> SortedIndex = SortMeshIndexByDepth(PlanarReflectionmTranslucentRenderList, CamItem, false);
	for (size_t Index : SortedIndex)
	{
		const RenderingData::MeshRenderItem& RenderItem = PlanarReflectionmTranslucentRenderList[Index];
		float ReflectionWeight = 0.0f;
		float FresnelBias = 0.0f;
		FPMatrix ReflectionViewProj = ComputePlanarReflectionViewProj(RenderItem.Resources, CamItem, AssetManager, ReflectionWeight, FresnelBias);
		DrawSceneCaptureMeshItem(RenderItem, CaptureItem, AssetManager, FPDefaultAssetName::DepthStencilState_DepthWriteOff, ReflectionViewProj, ReflectionWeight, FresnelBias);
	}
}

void Renderer::MeshRenderPass()
{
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
		std::vector<RenderingData::CascadeShadowConstBuffer> ShadowList = UpdateCascadeShadowMaps(CamItem);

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

		//Decal : View당 1회만, Masked 이후 Translucent 이전에 Scene Color에 합성
		//Decal은 View당 1회만 그려지므로, CSM Shadow는 첫 번째 Shadow 항목(Ocean과 동일한 방식)을 사용함
		//MSAA 프로젝트는 BackBuffer Depth가 Texture2DMS라 Decal이 그대로 읽으면 안 되므로, 먼저 1-Sample로 Resolve해 둠
		bool bDecalUseResolvedSceneDepth = static_cast<FPGameProjectSetting*>(FPGameInstance::Get().GetGameProjectSetting())->GetMSAA() > 1;
		if (bDecalUseResolvedSceneDepth)
		{
			ResolveDecalSceneDepth();
		}
		DecalRenderPass(CamItem, AssetManager, RTData, BackBufferDepthStencilData, ViewPortTopLeftX, ViewPortTopLeftY, ViewPortWidth, ViewPortHeight, false, ShadowList[0], 0, nullptr, bDecalUseResolvedSceneDepth);

		//ResolveDecalSceneDepth가 RT/Viewport/Topology를 Scene Color가 아닌 곳으로 바꿔 두는데, Decal이 하나도 없으면
		//DecalRenderPass가 맨 앞의 "return"으로 끝나 버려 복원하지 못한다. 그 상태로 Translucent/Ocean/Effect를 그리면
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

		//Ocean은 기존 Mesh들이 모두 그려진 뒤 1회만 수행 (PlanarReflectionRenderPass에서는 호출하지 않음)
		{
			RenderingData::CascadeShadowConstBuffer OceanShadowItem = ShadowList.empty() ? RenderingData::CascadeShadowConstBuffer() : ShadowList[0];
			OceanRenderPass(CamItem, AssetManager, OceanShadowItem, 0);
		}

		//Effect(빌보드) : 카메라당 1회만 수행 (Cascade/Shadow 당 중복 그리지 않음)
		EffectRenderPass(CamItem, AssetManager);

		Device.ResolveRenderTarget(RTInfo.RenderTragetFormat, RTData.Texture, RTData.ResolveTexture);

		ClearCascadeShadowMaps();
	}

	Quad2DRenderPass(MeshRenderPassRT);

	Device.OMSetBlendState(AssetManager->GetBlendStateData(FPDefaultAssetName::BlendState_Default).BlendStateData);
}


void Renderer::GizmoRenderPass()
{
	//그릴 Gizmo가 하나도 없으면 이전 Pass가 이미 BackBuffer에 그려 둔 결과가 그대로 최종 화면이므로
	//RT 바인딩/상태 설정/Resolve를 전혀 수행하지 않음 (Quad2DRenderPass 재호출도 불필요)
	if (GizmoRenderList.empty()) { return; }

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

//Ocean 전용 RenderItem 1개를 그림 (DrawMeshRenderItem과 동일한 패턴 + IBL/CSM Shadow까지 Set)
//PBR 라이팅을 쓰므로 SkyLight 환경맵/IBL(Irradiance, Prefiltered, BRDF_LUT)과 CSM Shadow를 Mesh와 동일하게 바인딩
void Renderer::DrawOceanRenderItem(const RenderingData::OceanRenderItem& RenderItem, const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager, const RenderingData::CascadeShadowConstBuffer& ShadowItem, unsigned int ShadowIndex)
{
	RenderingData::MVPConstBuffer MVPCB;

	//Material이 TwoSided가 아니면 Back Face Culling (Mesh와 동일한 규칙)
	SetRasterizerState(AssetManager, true, !(RenderItem.TwoSided));
	//SetRasterizerState(AssetManager, false, !(RenderItem.TwoSided));

	//Material이 정의한 DepthStencilState/BlendState 적용 (ZEnable이 꺼져있으면 디버그용으로 Depth Test 끔)
	FPDepthStencilStateData& DepthStencilStateData = AssetManager->GetDepthStencilStateData(ZEnable ? FPDefaultAssetName::DepthStencilState_DepthOn : FPDefaultAssetName::DepthStencilState_DepthOff);
	Device.OMSetDepthStencilState(DepthStencilStateData.DepthStencilData);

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
	if (!FPSkyLightList.empty() && AssetManager->HasTextureData(FPSkyLightList[0].SphereMap))
	{
		EnvTextureData = AssetManager->GetTextureData(FPSkyLightList[0].SphereMap).ShaderResourceView;
	}
	Device.PSSetShaderResources(127, 1, EnvTextureData);
	Device.PSSetSamplers(15, 1, AssetManager->GetSamplerStateData(FPDefaultAssetName::SamplerState_TriLinearSphereMap).SamplerStateData);

	//IBL IrradianceMap(t126) / PrefilteredMap(t125) : SphereMap으로부터 생성된 결과, 없으면(굽기 전) null 바인딩
	void* IrradianceTextureData = nullptr;
	void* PrefilteredTextureData = nullptr;
	if (!FPSkyLightList.empty())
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
	if (ShadowIndex < CascadeShadowList.size() && AssetManager->HasDepthStencilArrayData(CascadeShadowList[ShadowIndex].CascadeShadowMapName))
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

	//Object(WVP) 상수버퍼 : Mesh/Gizmo와 동일하게 b0에 직접 바인딩
	//HLSL이 열벡터 방식이므로 HLSL에서는 순서가 반대일 수 있음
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

	Device.UpdateVertexShaderSubresource(0, reinterpret_cast<const uint8_t*>(&MVPCB), 0, 1280);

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

	Device.UpdatePixelShaderSubresource(0, reinterpret_cast<const uint8_t*>(&MVPCB), 0, 1280);

	//Ocean 전용 Wave/WaterBump/DeltaTime 상수버퍼 (b4) : 추후 실제 Gerstner VS/PS 셰이더의 register(b4)와 맞춰야 함
	Device.UpdateVertexShaderSubresource(4, reinterpret_cast<const uint8_t*>(&(RenderItem.OceanBuffer)), 0, sizeof(OceanConstructBuffer));
	Device.UpdatePixelShaderSubresource(4, reinterpret_cast<const uint8_t*>(&(RenderItem.OceanBuffer)), 0, sizeof(OceanConstructBuffer));

	//MakeOceanGrid로 만들어진 격자 Mesh (Position + UV)
	FPVertexBufferData PositionVB = AssetManager->GetPositionVertexBuffer(RenderItem.MeshPath);
	FPVertexBufferData UVVB = AssetManager->GetUVVertexBuffer(RenderItem.MeshPath);
	FPIndexBufferData IndexB = AssetManager->GetIndexBuffer(RenderItem.MeshPath);

	Device.IASetVertexBuffers(0, 1, PositionVB.VertexBuffer, &(PositionVB.Stride), &(PositionVB.Offset));
	Device.IASetVertexBuffers(3, 1, UVVB.VertexBuffer, &(UVVB.Stride), &(UVVB.Offset));
	Device.IASetIndexBuffers(IndexB.IndexBuffer, IndexB.Offset);

	Device.DrawIndexed(IndexB.Index_Cnt, 0, 0);																//Draw Call
}

//Ocean RenderPass : MeshRenderPass / SceneCaptureRenderPass에서 기존 Mesh들을 모두 그린 뒤 1회만 호출됨
//PlanarReflectionRenderPass(Capture RT)에서는 호출하지 않음
void Renderer::OceanRenderPass(const RenderingData::CameraItem& CamItem, FPAssetManager* AssetManager, const RenderingData::CascadeShadowConstBuffer& ShadowItem, unsigned int ShadowIndex)
{
	Device.SetCurrentRenderPass(FPRenderPassName::OceanRenderPass);

	for (const RenderingData::OceanRenderItem& RenderItem : OceanRenderList)
	{
		DrawOceanRenderItem(RenderItem, CamItem, AssetManager, ShadowItem, ShadowIndex);
	}
}

void Renderer::NormalRenderPass()
{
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

	for (const RenderingData::WidgetTextDrawItem& TextItem : Canvas->GetTextDrawItems())
	{
		if (!TextItem.Active || TextItem.Text.empty()) continue;

		FontBatch->Begin();

		XMFLOAT4 TextColor = { TextItem.Color.x, TextItem.Color.y, TextItem.Color.z, TextItem.Color.w };
		XMFLOAT2 TextPosition = { TextItem.Position.x, TextItem.Position.y };
		XMFLOAT2 TextOrigin = { 0.0f, 0.0f };
		Font->DrawString(FontBatch, TextItem.Text.c_str(), TextPosition, XMLoadFloat4(&TextColor), 0.0f, TextOrigin, TextItem.Scale);

		FontBatch->End();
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
	Device.SetCurrentRenderPass(FPRenderPassName::ScreenSpaceCanvasRenderPass);

	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
	FPCanvasRenderProxyList* CanvasRenderList = static_cast<FPCanvasRenderProxyList*>(FPGameInstance::Get().GetCanvasRenderList());
	std::vector<FPCanvasPanel*>& CanvasList = CanvasRenderList->GetRenderList();

	if (CanvasList.empty()) return;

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
	Device.SetCurrentRenderPass(FPRenderPassName::WorldSpaceWidgetRenderPass);

	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
	FPWidgetComponentRenderProxyList* WidgetComponentRenderList = static_cast<FPWidgetComponentRenderProxyList*>(FPGameInstance::Get().GetWidgetComponentRenderList());
	std::vector<FPWidgetComponent*>& WidgetComponentList = WidgetComponentRenderList->GetRenderList();

	if (WidgetComponentList.empty()) return;
	if (CameraList.empty()) return;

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
	//Screen Space Canvas(Widget) 렌더 및 BackBuffer 합성 (서브 RenderPass)
	ScreenSpaceCanvasRenderPass();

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
	std::vector<size_t> SortedIndex = SortUIIndexByPriority(UIRenderList);
	for (size_t Index : SortedIndex)
	{
		const RenderingData::UIContextItem& UIData = UIRenderList[Index];

		FontBatch->Begin();

		XMFLOAT4 Color = { (UIData.color.x), (UIData.color.y), (UIData.color.z), (UIData.color.w) };
		XMFLOAT2 Position = { (float)((UIData.x)), (float)((UIData.y)) };
		Font->DrawString(FontBatch, UIData.msg.c_str(), Position, XMLoadFloat4(&Color));

		FontBatch->End();
	}

}


HRESULT Renderer::Finalize()
{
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

void Renderer::FontRelease()
{
	SafeDelete(FontBatch);
	SafeDelete(Font);
}

//RenderTarget 재생성 (임시)
void Renderer::ResizeRenderTarget()
{
	FPGameProjectSetting* GameProjectSetting = static_cast<FPGameProjectSetting*>(FPGameInstance::Get().GetGameProjectSetting());
	
	//기존 렌더 타겟 바인딩 해제
	Device.OMResetRenderTargets();

	//기존 RenderTargetView / Depth 관련 객체 해제
	Device.ResetRTVandDepthObj();

	//DisplayMode 재설정
	Device.DisplayModeSize(GameProjectSetting->GetDisplayWidth(), GameProjectSetting->GetDeisplayHeight());

	//Swapchain BackBuffer Resize
	Device.ResizeSwapChainBuffer(GameProjectSetting->GetDisplayWidth(), GameProjectSetting->GetDeisplayHeight());

	GameProjectSetting->SyncGameSettingData();

	//새 BackBuffer로 RTV 생성
	HRESULT hr = S_OK;
	hr = Device.CreateBackBufferRenderTarget();
	assert(SUCCEEDED(hr) && "백버퍼 - 렌더타겟 설정 실패\n");

	//새 Depth Buffer생성
	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	//BuiltIn Render Target / DepthStencil 전체 재생성 (BackBufferDepthStencil 포함)
	AssetManager->ResizeBuiltInRenderTargetAndDepthStencil();

	FPDepthStencilData& BackBufferDepthStencilData = AssetManager->GetDepthStencilData(FPDefaultAssetName::DepthStencil_BackBuffer);
	Device.OMSetBackBufferRenderTargets(1, BackBufferDepthStencilData.DepthStencilView);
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
	PostProcessList.clear();

	FPCameraRenderProxyList* CameraRenderList = static_cast<FPCameraRenderProxyList*>(FPGameInstance::Get().GetCameraList());
	auto& CamList = CameraRenderList->GetRenderList();

	for (const auto& CamItemPtr : CamList)
	{
		CameraProxy& CamItem = *CamItemPtr;

		if (!(*(CamItem.Active))) continue;
		if (CamItem.PostProcessMaterial == nullptr) continue;
		if (*(CamItem.PostProcessMaterial) == nullptr) continue;

		RenderingData::PostProcessItem PostProcessItem;
		PostProcessItem.Material = *(CamItem.PostProcessMaterial);

		PostProcessList.push_back(PostProcessItem);
	}
}

void Renderer::BakeBRDFLUT()
{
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
	AssetManager->MakeRenderTarget(RTInfo);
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
	AssetManager->AddLoadedBRDFLUT(RTInfo.Name);
}

void Renderer::BakeIrradianceMap(const std::string& SourceSphereMap, const std::string& OutputName)
{
	Device.SetCurrentRenderPass(FPRenderPassName::BakeIrradianceMap);

	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	if (!AssetManager->HasTextureData(SourceSphereMap))
	{
		std::cout << "[IBL] SphereMap 텍스처를 찾을 수 없습니다 : " << SourceSphereMap << "\n";
		return;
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
	AssetManager->MakeRenderTarget(RTInfo);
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
	AssetManager->AddLoadedIrradianceMap(OutputName, SourceSphereMap);

	//다음 Draw에서 t127이 그대로 남아있지 않도록 해제
	Device.PSSetShaderResources(127, 1, nullptr);
}

void Renderer::BakePrefilteredMap(const std::string& SourceSphereMap, const std::string& OutputName)
{
	Device.SetCurrentRenderPass(FPRenderPassName::BakePrefilteredMap);

	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	if (!AssetManager->HasTextureData(SourceSphereMap))
	{
		std::cout << "[IBL] SphereMap 텍스처를 찾을 수 없습니다 : " << SourceSphereMap << "\n";
		return;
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
	AssetManager->MakeMipChainRenderTarget(MipChainRTInfo);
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
	AssetManager->AddLoadedPrefilteredMap(OutputName, SourceSphereMap);

	Device.PSSetShaderResources(127, 1, nullptr);
}

void Renderer::IBLBakeRenderPass()
{
	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	std::vector<FPPendingIBLBakeRequest> Requests = AssetManager->ConsumePendingIBLBakeRequests();

	for (const FPPendingIBLBakeRequest& Request : Requests)
	{
		BakeIrradianceMap(Request.SourceSphereMap, Request.IrradianceMapName);
		BakePrefilteredMap(Request.SourceSphereMap, Request.PrefilteredMapName);
	}
}

//Bloom : Scene RT에서 밝은 부분 추출(Extract) -> 가우시안 블러(가로/세로 반복) -> Scene RT에 합성(Composite)
//BloomComponent의 설정값(BloomItem)을 상수 버퍼(b1)로 전달하고, 단계마다 출력 / 입력 / Pixel Shader / Step만 바꿔서 같은 Quad를 그린다
void Renderer::BloomRenderPass()
{
	//활성 카메라들이 같은 장면을 공유하므로 한 대일 때만 적용
	if (BloomList.empty() || CameraList.size() != 1) return;

	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
	const std::string& BloomRT = FPDefaultAssetName::RenderTarget_BloomRenderPass;
	if (!AssetManager->HasRenderTargetData(SceneRenderTarget) || !AssetManager->HasRenderTargetData(BloomRT)) return;

	const RenderingData::BloomItem& BloomItem = BloomList.front();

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
	if (PostProcessList.empty()) return;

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
