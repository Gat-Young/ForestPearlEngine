#pragma once

#include <Windows.h>
#include <wrl/client.h>
#include <tchar.h>
#include <vector>
#include <set>
#include <map>
#include <string>
#include <atomic>
#include <mutex>

#include <d3d11.h>
#include <dxgi1_6.h>
#pragma comment(lib, "D3D11")
#pragma comment(lib, "dxgi.lib")
#include <d3d11shader.h>
#include <d3dcompiler.h>
#pragma comment(lib, "d3dcompiler.lib")
#pragma comment(lib, "dxguid.lib")

#include <DirectXMath.h>
using namespace DirectX;
#include <WICTextureLoader.h>
#include <DDSTextureLoader.h>
#pragma comment(lib, "DirectXTK.lib")
#include "SpriteFont.h"
#include "SpriteBatch.h"
using namespace DirectX;

#include "FPRenderingCommon.h"

//GPU Device 의 상태. RenderingDevice 가 관리하고, 복구 순서는 ForestPearlEngine 이 제어한다
enum class EGPUDeviceState
{
	Uninitialized,			//Device 를 만들기 전
	Ready,					//일반 렌더링 가능
	Lost,					//Device 소실 감지 : 렌더링 · GPU Resource 작업 금지
	Releasing,				//이전 Device 의 GPU Resource 해제 중
	RecreatingDevice,		//Device · SwapChain 생성 중
	RecreatingResources,	//GPU Resource 생성 중 (초기화 · 복구에 필요한 GPU 작업만 수행)
	Failed,					//복구 실패 : 잠시 후 다시 시도
	Shutdown				//종료 중
};

const char* ToString(EGPUDeviceState State);

class RenderingDevice
{
	template<typename T>
	using ComPtr = Microsoft::WRL::ComPtr<T>;

	private:
		RenderingDevice();
		//D3D Factory
		ComPtr<IDXGIFactory2> Factory = NULL;

		//D3D 장치 인터페이스
		ComPtr<ID3D11Device> Device = NULL;
		ComPtr<ID3D11DeviceContext> DeviceContext = NULL;

		//////////////////////////////////////////
		//스왑체인 용 인터페이스는 Device에서 관리
		// 
		//D3D 스왑체인 인터페이스
		ComPtr<IDXGISwapChain1>			SwapChain = NULL;
		ComPtr<ID3D11RenderTargetView>	BackBufferRenderTargetView = NULL;
		//
		//
		////////////////////////////////////////


		DXGI_MODE_DESC1 DisplayMode;

		//해당 설정을 Project Setting 에서 할 수 있도록 변경
		//AA & AF Option
		DWORD dwAA = 4;				//AA off 는 1로, AA 적용시 배수 지정 (최대 8)
		DWORD dwAF = 8;				//Anisotropic Filter 배수. ( 최대 16 )
		BOOL IsMipMap = TRUE;

		//Device 상태 (Worker Thread 의 Texture 생성도 읽으므로 atomic)
		std::atomic<EGPUDeviceState> DeviceState{ EGPUDeviceState::Uninitialized };

		//아래 소실 정보의 갱신을 보호
		std::mutex DeviceLostMutex;

		//Device 소실 사유와 처음 감지한 함수 이름
		HRESULT DeviceLostReason = S_OK;
		std::string DeviceLostFunction;

		//가장 최근에 실패한 D3D 호출 설명 (복구 실패 Log 용)
		std::string LastFailureDescription;

		//새 Device 를 만들 때마다 1씩 증가
		unsigned int DeviceGeneration = 0;

		//Debug 전용 강제 복구 요청
		std::atomic<bool> bRecoveryRequested{ false };

		static bool IsDeviceLostResult(HRESULT Result);
		void MarkDeviceLost(HRESULT Reason, const char* FunctionName);

		//상수 버퍼 14개를 모두 새로 만든 뒤에만 기존 것을 교체
		HRESULT CreateConstBufferSet(std::vector<ID3D11Buffer*>& Buffers, UINT Size);
		//Map(WRITE_DISCARD) 후 복사. Map 이 실패하면 복사하지 않음
		HRESULT WriteDynamicBuffer(ID3D11Buffer* Buffer, const void* Data, UINT ByteSize, const char* FunctionName);

		//Frame당 DrawCall 횟수 : Draw/DrawIndexed/DrawInstanced가 호출될 때마다 1씩 증가, RenderTargetPresent에서 Log 후 0으로 초기화
		unsigned int DrawCallCount = 0;

		//DrawCall 호출 직전 Renderer가 SetCurrentRenderPass로 지정해 둔, 지금 DrawCall을 호출한 RenderPass 이름
		std::string CurrentRenderPassName = "Unknown";

		//Frame당 RenderPass별 DrawCall 횟수 : CurrentRenderPassName 기준으로 누적, RenderTargetPresent에서 Log 후 비움
		std::map<std::string, unsigned int> DrawCallCountByRenderPass;

		//D3D Feature Level 확인
		D3D_FEATURE_LEVEL FeatureLevels[2] = {
			D3D_FEATURE_LEVEL_11_1,
			D3D_FEATURE_LEVEL_11_0,
		};

		D3D_FEATURE_LEVEL ActualLevel;


		//현재 하드웨어 정보 관리 구조체
		struct DEVICEINFO
		{
			UINT Index;
			DXGI_ADAPTER_DESC1 AdapterDescription;		//어댑터 정보
			DXGI_QUERY_VIDEO_MEMORY_INFO VRAMInfo;		//어댑터의 VRAM 정보

			std::vector<DXGI_OUTPUT_DESC> OuputDesc;	//모니터 정보
		};
		std::vector<DEVICEINFO> DevInfo;				//다중 GPU를 위한 배열 처리

		//ConstBuffer
		DWORD MAX_BufferSize = 14;

		std::vector<ID3D11Buffer*> VertexShaderConstBuffer;
		std::vector<ID3D11Buffer*> PixelShaderConstBuffer;
		std::vector<ID3D11Buffer*> GeometryShaderConstBuffer;

		//VSync 여부
		bool IsVSync = true;

		//전체화면 여부
		bool IsFullScreen = false;

		//Refresh Rate(Hz)
		int RefreshRate = 60;

		//SwapChain BackBuffer Rect Size (0 = use DisplayMode size)
		int SwapChainWidth = 0;
		int SwapChainHeight = 0;

		const TCHAR* StrFeatureLevel = _T("N/A");

		XMFLOAT4 BackGroundColor = { 0, 1, 0, 1 };

		//DXGI Format Converter
		DXGI_FORMAT FPRenderTargetFormatToDXGI_FORMAT(FPRenderTargetFormat& RenderTargetFormat);
		DXGI_FORMAT FPDepthStencilFormatToDXGI_FORMAT(FPDepthStencilFormat& DepthStencilFormat);
		DXGI_FORMAT DSVFormatToTextureFormat(DXGI_FORMAT& DSVFormat);
		DXGI_FORMAT DSVFormatToSRVFormat(DXGI_FORMAT& DSVFormat);
		DXGI_FORMAT DSVFormatToStencilSRVFormat(DXGI_FORMAT& DSVFormat);

		D3D11_STENCIL_OP FPStencilOPToD3DStencilOP(FPStencilOP& StencilOP);
		D3D11_COMPARISON_FUNC FPCompraisionFuncToD3DComparisonFunc(FPCompraisonFunc& CompraisonFunc);
		D3D11_DEPTH_WRITE_MASK FPDepthWriteMaskToD3DDepthWriteMask(FPDepthWriteMask& DepthWriteMask);

		D3D11_BLEND FPBlendToD3DBlend(FPBlend& Blend);
		D3D11_BLEND_OP FPBlendOpToD3DBlendOp(FPBlendOp& BlendOp);
		UINT8 FPColorWriteMaskVectorToD3DColorWriteMask(std::vector<FPColorWriteMask>& WriteMask);
		D3D11_FILL_MODE FPFillModeToD3DFillMode(FPFillMode& FillMode);
		D3D11_CULL_MODE FPCullModeToD3DCullMode(FPCullMode& CullMode);
		D3D11_FILTER FPSamplerFilterTypeToD3DFilter(FPSamplerFilterType& FilterType);
		D3D11_TEXTURE_ADDRESS_MODE FPTextureAddressModeToD3DAddressMode(FPTextureAddressMode& AddressMode);
		
	public:
		static RenderingDevice& GetRenderingDevice();

		HRESULT SetDisplayMode(HWND hwnd);

		HRESULT SetMSAA(int MSAA);
		HRESULT SetAF(int AF);

		void SetVSync(bool VSync);
		void SetHz(int Hz);
		void SetSwapChainRect(int Width, int Height);

		//Device Resource 생성
		HRESULT CreateFactory();

		HRESULT CreateHighSpecDevice();
		HRESULT CreateDevice(IDXGIAdapter1* Adapter, UINT DeviceFlags);

		HRESULT CreateSwapChain(HWND hwnd);

		//Render Target Create
		HRESULT CreateRTTex(UINT SizeX, UINT SizeY, UINT MSAA, bool MipMap ,FPRenderTargetFormat& RenderTargetFormat,void** OutRTTex, void** OutResolveTexture);
		HRESULT CreateRTView(FPRenderTargetFormat& RenderTargetFormat, UINT MSAA, void* InRTTex , void** OutRTView, UINT MipSlice = 0);
		HRESULT CreateRTSRView(FPRenderTargetFormat& RenderTargetFormat, void* InRTRelsolveTex, void** OutSRVView);
		void ResolveRenderTarget(FPRenderTargetFormat& RenderTargetFormat, void* InRTTex, void* InResolveTex);		//MSAA RT -> SRV Resolve Texture Resolve

		//Mip Chain Render Target Create (IBL PrefilteredMap처럼 밉 레벨별로 직접 렌더링해야 하는 경우. MSAA/Resolve 없이 RT+SRV 겸용 Texture 하나로 밉 전체를 생성)
		HRESULT CreateMipChainRTTex(UINT SizeX, UINT SizeY, UINT MipCount, FPRenderTargetFormat& RenderTargetFormat, void** OutRTTex);

		//Depth Stencil Create
		HRESULT CreateDepthStencilTexture(UINT SizeX, UINT SizeY, UINT MSAA, bool ShaderResource ,FPDepthStencilFormat& DepthStencilFormat, void** OutDSTex);
		HRESULT CreateDepthStencilView(FPDepthStencilFormat& DepthStencilFormat, UINT MSAA, void* InDSTex, void** OutDSView);
		HRESULT CreateReadOnlyDepthStencilView(FPDepthStencilFormat& DepthStencilFormat, UINT MSAA, void* InDSTex, void** OutDSView);	//D3D11_DSV_READ_ONLY_DEPTH | D3D11_DSV_READ_ONLY_STENCIL
		HRESULT CreateDepthStencilSRView(FPDepthStencilFormat& DepthStencilFormat, bool ShaderResource, UINT MSAA, void* InDSTex, void** OutDSSRView);
		HRESULT CreateDepthStencilStencilSRView(FPDepthStencilFormat& DepthStencilFormat, bool ShaderResource, UINT MSAA, void* InDSTex, void** OutDSSRView);

		//Depth Stencil Array Create (Cascade Shadow Map 등 Texture2DArray용)
		HRESULT CreateDepthStencilArrayTexture(UINT SizeX, UINT SizeY, UINT ArraySize, UINT MSAA, bool ShaderResource, FPDepthStencilFormat& DepthStencilFormat, void** OutDSTex);
		HRESULT CreateDepthStencilArrayViews(FPDepthStencilFormat& DepthStencilFormat, UINT MSAA, UINT ArraySize, void* InDSTex, std::vector<void*>* OutDSViews);
		//Cascade별 개별 DSV(CreateDepthStencilArrayViews)와 달리, 전체 Array Slice를 한 번에 포함하는 DSV 1개를 생성 (Layered Rendering Binding용)
		HRESULT CreateDepthStencilArrayView(FPDepthStencilFormat& DepthStencilFormat, UINT MSAA, UINT ArraySize, void* InDSTex, void** OutDSView);
		HRESULT CreateDepthStencilArraySRView(FPDepthStencilFormat& DepthStencilFormat, bool ShaderResource, UINT MSAA, UINT ArraySize, void* InDSTex, void** OutDSSRView);
		HRESULT CreateDepthStencilArrayStencilSRView(FPDepthStencilFormat& DepthStencilFormat, bool ShaderResource, UINT MSAA, UINT ArraySize, void* InDSTex, void** OutDSSRView);

		//Depth Stencil State Create
		HRESULT CreateDepthStencilState(FPDepthStencilStateInfo& DepthStencilInfo, void** OutDSState);


		HRESULT CreateBackBufferRenderTarget();

		HRESULT OMSetBackBufferRenderTargets(UINT RenderTargetNum, void* InDepthStencilView);								//Back Buffer RenderTarget Setting
		HRESULT OMSetRenderTargets(UINT RenderTargetNum, void* InRenderTargetView, void* InDepthStencilView);				//지정된 RenderTarget Setting

		HRESULT OMResetRenderTargets();

		HRESULT SetViewPort(float TopLeftX, float TopLeftY, float Width, float Height, float MinDepth, float MaxDepth);

		//Background Color 변경
		HRESULT SetBackGroundColor(float R, float G, float B, float A);
		void ClearBackBuffer(void* InDepthStencilView, float ClearDepth = 1.0f, UINT8 ClearStencil = 0);
		void ClearRenderTargetView(void* InRenderTargetView, float* ClearColor);
		void ClearDepthStencilView(void* InDepthStencilView, float ClearDepth = 1.0f, UINT8 ClearStencil = 0);

		//Ready 상태에서만 Present
		HRESULT RenderTargetPresent();

		HRESULT DeviceFinalize();

		//////////////////////////////////////////
		// Device 소실(Device Lost) 대응
		// Device가 소유한 객체(Factory/Device/Context/SwapChain/BackBuffer RTV/상수 버퍼)만 다룬다.
		// Asset(GPU 리소스)의 해제/재생성은 FPAssetManager가 담당한다.

		//Device 소실 탐지 공통 함수 : D3D / DXGI 호출 결과는 모두 이 함수로 확인하며, 받은 Result 를 그대로 돌려줌
		//  실패하면 함수 이름 · HRESULT · DeviceRemovedReason · Device 상태 · Resource 정보를 Log 로 남기고, 소실 후보이면 상태를 Lost 로 바꿈
		//  여기서는 복구하지 않음 (복구는 Main Loop / AssetLoadingLoop 에서만 시작)
		//  잘못된 인자 · Asset 데이터 오류 · 메모리 부족은 Device 가 제거되지 않았다면 소실로 보지 않음
		HRESULT CheckDeviceResult(HRESULT Result, const char* FunctionName);

		//CheckDeviceResult 의 Log 에 함께 남길 Resource 이름 (Thread 별로 보관)
		static void SetResourceContext(const std::string& ResourceName);
		static const std::string& GetResourceContext();

		EGPUDeviceState GetDeviceState() const { return DeviceState.load(); }
		void SetDeviceState(EGPUDeviceState NewState);

		bool IsDeviceReady() const { return GetDeviceState() == EGPUDeviceState::Ready; }
		bool IsDeviceLost() const;		//Lost 또는 Failed : 복구가 필요
		bool IsRecovering() const;		//Releasing · RecreatingDevice · RecreatingResources
		bool CanUseDevice() const;		//Ready · RecreatingDevice · RecreatingResources : GPU 작업 가능

		//Device 소실 사유
		HRESULT GetDeviceLostReason() const { return DeviceLostReason; }
		const std::string& GetDeviceLostFunction() const { return DeviceLostFunction; }
		const std::string& GetLastFailureDescription() const { return LastFailureDescription; }
		unsigned int GetDeviceGeneration() const { return DeviceGeneration; }

		//Debug 전용 : 실제 GPU 오류를 내지 않고 전체 복구 과정을 실행하도록 요청 (Release 에서는 아무것도 하지 않음)
		void RequestDeviceRecovery();
		//요청이 있으면 Ready 상태를 Lost 로 바꾸고 true (Main Loop 에서 호출)
		bool ApplyRecoveryRequest();

		//Pipeline Binding을 모두 해제 (Asset 해제 전에 호출해서 Pipeline이 해제될 리소스를 붙잡고 있지 않도록 함)
		void ClearDeviceState();

		//Device 소유 객체를 모두 해제 (여러 번 호출해도 안전)
		void ReleaseDeviceResources();

		//지금부터 호출되는 DrawCall이 어느 RenderPass에서 발생했는지 기록 (각 RenderPass 함수 진입 시 호출)
		void SetCurrentRenderPass(const std::string& InRenderPassName);

		//Draw 함수
		HRESULT Draw(UINT VertexCount, UINT StartVertexLocation);
		HRESULT DrawIndexed(UINT IndexCount, UINT StartIndexLocation, INT BaseVertexLocation);
		//Normal이 사용
		HRESULT DrawInstanced(UINT VertexCountPerInstance, UINT InstanceCount, UINT StartVertexLocation, UINT StartInstanceLocation);
		HRESULT DrawIndexedInstanced(UINT IndexCountPerInstance, UINT InstanceCount, UINT StartIndexLocation, INT BaseVertexLocation, UINT StartInstanceLocation);

		//Texture용
		HRESULT CreateWICTextureFromFile(std::string& FilePath, void** TextureResourceView);
		HRESULT CreateDDSTextureFromFile(std::string& FilePath, void** TextureResourceView);

		//CubeMap Texture용
		HRESULT CreateWICCubeTextureFromFile(std::string& FilePath, void** TextureResourceView);
		HRESULT CreateDDSCubeTextureFromFile(std::string& FilePath, void** TextureResourceView);

		//Worker Thread 용 DDS Texture 생성 : CreateDDSTextureFromFile / CreateDDSCubeTextureFromFile 와 같은 옵션이지만 Immediate Context 를 쓰지 않음
		//  ID3D11Device 의 리소스 생성만 호출하므로 여러 Thread 에서 호출해도 안전 (Device 를 교체하는 Device 복구 중에는 호출하면 안 됨)
		//  Mip 자동 생성이 필요한 DDS 는 만들 수 없으므로 호출하는 쪽(FPAssetManager::CreateTextureOnWorker)이 DDS 헤더로 미리 걸러야 함
		//  실패해도 Log 를 출력하지 않음 (Worker 는 Console 에 쓰지 않음)
		HRESULT CreateDDSTextureFromFileNoContext(const std::string& FilePath, bool bCubeMap, void** TextureResourceView);

		HRESULT GetTextureDesc(void* TextureResourceView, void** Desc);

		//TextureArray용
		HRESULT CheckTextureArrayData(UINT Texture2DArrayWidth, UINT Texture2DArrayHeight, std::vector<void*>* CheckTexture, std::vector<UINT>* TextureMiplevels, std::vector<void*>* TextureSources, UINT* MinMiplevels, void** OutBaseDesc, void** OutBaseSRVDesc);
		HRESULT CreateTextureArray2D(UINT Width, UINT Height, UINT ArraySize, std::vector<void*>* TextureSources,std::vector<UINT>* SourceMipLevels,void* BaseDesc, void* BaseSRVDesc, UINT MinMiplevels, void** Texture2DArraySRV);

		HRESULT PSSetShaderResources(UINT Slot, UINT NumViews, void* ShaderResourceView);
		HRESULT VSSetShaderResources(UINT Slot, UINT NumViews, void* ShaderResourceView);
		HRESULT GSSetShaderResources(UINT Slot, UINT NumViews, void* ShaderResourceView);

		//VB 만들기
		HRESULT CreateVertexBuffer(void* VertexData, UINT Size, UINT Stride, void** OutBuffer);

		//IB 만들기
		HRESULT CreateIndexBuffer(void* IndexData, UINT Size, UINT stride, void** OutBuffer);

		//StructuredBuffer 만들기 (BufferData가 nullptr이면 초기화 없이 생성)
		HRESULT CreateStructuredBuffer(void* BufferData, UINT StructureByteStride, UINT ElementCount, void** OutBuffer);
		//StructuredBuffer SRV 만들기
		HRESULT CreateStructuredBufferSRV(void* InBuffer, UINT ElementCount, void** OutSRV);

		//StructuredBuffer 내용 갱신 (Dynamic Buffer 의 Map(WRITE_DISCARD)). 이전 Draw 가 참조 중인 내용은 Driver 가 새 메모리로 바꿔 주므로 덮어쓰이지 않음
		//ByteSize 는 Buffer 전체 크기(Capacity)를 넘으면 안 됨 : 실제 Instance 개수만큼만 복사하고 나머지는 갱신하지 않음
		HRESULT UpdateStructuredBuffer(void* InBuffer, const void* Data, UINT ByteSize);

		//Shader Asset 하나(VS 또는 PS)의 Resource Binding(Texture / Sampler / StructuredBuffer / ConstantBuffer 이름)을 분석 (Material ConstantBuffer 의 Parameter 는 분석하지 않음)
		//StructuredBuffer 의 Member Layout 은 여기서 알 수 없으므로 비워 두며, Engine 정의 또는 Shader Asset JSON 의 Layout 을 호출한 쪽이 합친다
		bool ReflectShaderResources(void* ShaderByteCode, FPShaderType Stage, FPShaderResourceLayout& OutLayout);

		//CB 만들기
		HRESULT CreateVertexShaderConstBuffer(UINT Size);
		HRESULT CreatePixelShaderConstBuffer(UINT Size);
		HRESULT CreateGeometryShaderConstBuffer(UINT Size);
		HRESULT CreateConstBuffer(UINT Size, ID3D11Buffer** ReturnConstBuffer);

		//CB 등록
		HRESULT VSSetConstantBuffers(UINT StartSlot, UINT NumBuffers);
		HRESULT PSSetConstantBuffers(UINT StartSlot, UINT NumBuffers);
		HRESULT GSSetConstantBuffers(UINT StartSlot, UINT NumBuffers);

		//CB 업데이트
		HRESULT UpdateVertexShaderSubresource(UINT Slot, const uint8_t* pSrcData, UINT Offset, UINT Size);
		HRESULT UpdatePixelShaderSubresource(UINT Slot, const uint8_t* pSrcData, UINT Offset, UINT Size);
		HRESULT UpdateGeometryShaderConstantBuffer(UINT Slot, const uint8_t* pSrcData, UINT Offset, UINT Size);

		//Shader Reflection
		HRESULT ReflectionShader(void* VScode, void* PScode, const std::set<std::pair<FPShaderType, std::string> >& ManagedCBs, FPShaderReflectionData* OutReflectionData, FPConstantBufferRenderData* OutVS, FPConstantBufferRenderData* OutPS);

		//Rendering Device에서만 호출 할 듯?
		HRESULT AppendMaterialParameter(ID3D11ShaderReflectionType* ReflectedType, const std::string& MemberName, size_t RelativeOffset, size_t ConstantBufferSize, size_t BufferStart, FPShaderType Stage, const std::string& ConstantBufferName, FPShaderReflectionData& Layout);
		//입력 레이아웃 생성
		HRESULT CreateInputLayout(D3D11_INPUT_ELEMENT_DESC* Ed, DWORD Num, ID3DBlob* InVSCode, ID3D11InputLayout** ReturnLayout);

		//깊이 스텐실 버퍼 상태 설정
		void OMSetDepthStencilState(void* InDepthStencilState, UINT StencilRef = 0);

		//SamplerState 상태 객체 생성
		HRESULT CreateSamplerState(FPSamplerStateInfo& SamplerStateInfo, void** OutSamplerState);

		//Sampler 상태 설정
		HRESULT PSSetSamplers(UINT Slot, UINT NumSamplers, void* InSamplerState);
		HRESULT GSSetSamplers(UINT Slot, UINT NumSamplers, void* InSamplerState);

		//BlendState 상태 객체 생성
		HRESULT CreateBlendState(FPBlendStateInfo& BlendStateInfo, void** OutBSState);

		//BlendState 상태 설정
		void OMSetBlendState(void* InBlendState);

		//GetDXDevice
		ID3D11Device* GetDXDevice() { return Device.Get(); };

		//GetDXDeviceContext
		ID3D11DeviceContext* GetDXDeviceContext() { return DeviceContext.Get(); };

		//폰트 생성 : 지정한 .sfont 파일(전체 경로)로 SpriteFont 를 만듦. 실패하면 nullptr (LineSpacing · DefaultCharacter 는 FPAssetManager 가 FPFontInfo 로 설정)
		SpriteFont* CreateSpriteFont(const std::wstring& FilePath);

		SpriteBatch* CreateSpriteBatch();

		//장치 정보 획득
		void GetDeviceInfo();

		//장치 기능레벨 확인
		void GetFeatureLevel();

		//GPU 정보 얻기
		HRESULT GetAdapterInfo();

		//모니터 정보 획득
		HRESULT GetDXMonitorInfo(IDXGIAdapter1* Adapter, DEVICEINFO& Di);

		//VRAM 정보 획득
		HRESULT GetDXVRAMInfo(IDXGIAdapter1* Adapter, DEVICEINFO& Di);

		//RasterizerState create object
		HRESULT CreateRasterizerState(FPRasterizerStateInfo& RasterizerStateInfo, void** OutRSState);

		//RasterizerState bind
		void RSSetState(void* InRasterizerState);

		//Geometry Shader 객체 생성 (컴파일된 바이너리로부터, ID3D11Device::CreateGeometryShader 사용)
		HRESULT CreateGeometryShader(const void* ShaderBytecode, SIZE_T BytecodeLength, void** OutGS);

		//셰이더 설정
		void VSSetShader(void* VS);
		void PSSetShader(void* PS);
		void GSSetShader(void* GS);

		//Geometry Shader Binding 해제 (Cascade Shadow Map Rendering 전용으로만 사용하므로, 사용 후 반드시 호출해 Pipeline State에 남지 않도록 함)
		void ResetGeometryShader();

		//정점 버퍼 설정
		void IASetVertexBuffers(UINT StartSlot, UINT NumBuffers, void* VertexBuffer, UINT* Strides, UINT* Offsets);

		//인덱스 버퍼 설정
		void IASetIndexBuffers(void* IndexBuffer, UINT Offset);
		
		//입력 레이아웃 설정
		void IASetInputLayout(void* InputLayout);

		//기하 위상 구조 설정
		void IASetPrimitiveTopology(enum class Topology topo);

		//장치 정보 반환 함수
		const TCHAR* GetAdapterDescription(int index) { return DevInfo[index].AdapterDescription.Description; };
		UINT GetAdapterVendorID(int index) { return DevInfo[index].AdapterDescription.VendorId; };
		UINT GetAdapterDeviceID(int index) { return DevInfo[index].AdapterDescription.DeviceId; };
		UINT GetAdapterSubSysID(int index) { return DevInfo[index].AdapterDescription.SubSysId; };
		UINT GetAdapterRevision(int index) { return DevInfo[index].AdapterDescription.Revision; };
	#define ToMB(a) (a/1024.0/1024.0)
		SIZE_T GetAdapterVideoMem(int index) { return static_cast<SIZE_T>(ToMB(DevInfo[index].AdapterDescription.DedicatedVideoMemory)); };
		SIZE_T GetAdapterSystemMem(int index) { return static_cast<SIZE_T>(ToMB(DevInfo[index].AdapterDescription.DedicatedSystemMemory)); };
		SIZE_T GetAdapterSharedSysMem(int index) { return static_cast<SIZE_T>(ToMB(DevInfo[index].AdapterDescription.SharedSystemMemory)); };
		LONG GetAdapterLuidHighPart(int index) { return DevInfo[index].AdapterDescription.AdapterLuid.HighPart; };
		DWORD GetAdapterLuidLowPart(int index) { return DevInfo[index].AdapterDescription.AdapterLuid.LowPart; };

		//모니터 정보 반환
		const TCHAR* GetMonitorName(int AdapterIndex, int MonitorIndex) { return DevInfo[AdapterIndex].OuputDesc[MonitorIndex].DeviceName; };
		RECT GetDesktopCoordinates(int AdapterIndex, int MonitorIndex) { return DevInfo[AdapterIndex].OuputDesc[MonitorIndex].DesktopCoordinates; };

		//VRAM 정보 반환
		double GetVRAMBudget(int AdapterIndex) { return (double)ToMB(DevInfo[AdapterIndex].VRAMInfo.Budget); }
		double GetVRAMCurrUsage(int AdapterIndex) { return (double)ToMB(DevInfo[AdapterIndex].VRAMInfo.CurrentUsage); }
		double GetVRAMAvailableForReservation(int AdapterIndex) { return (double)ToMB(DevInfo[AdapterIndex].VRAMInfo.AvailableForReservation); }
		double GetVRAMCurrReservation(int AdapterIndex) { return (double)ToMB(DevInfo[AdapterIndex].VRAMInfo.CurrentReservation); }

		//장치 개수 반환
		int GetAdapterSize() { return static_cast<int>(DevInfo.size()); };
		//장치의 모니터 개수 반환
		int GetAdapterMonitorSize(int index) { return static_cast<int>(DevInfo[index].OuputDesc.size()); };

		const TCHAR* GetSrtFeatureLevel() { return StrFeatureLevel; };
		UINT GetWidth() { return DisplayMode.Width; };
		UINT GetHeight() { return DisplayMode.Height; };


		//ReSize 관련 함수
		
		//RenderTargetView, Depth 관련 객체 해제
		void ResetRTVandDepthObj();

		//SwapChainBuffer 크기 재설정
		HRESULT ResizeSwapChainBuffer(int Width, int Height);

		void DisplayModeSize(int Width, int Height);
};