#include "RenderingDevice.h"
#include "../Utility/FPPathManager.h"
#include <assert.h>
#include <set>
#include <iostream>
#ifdef _DEBUG
#include <dxgidebug.h>
#endif

//객체 해제/제거 매크로()
#ifndef SafeRelease
template<typename T> void _SafeRelease(T*& ptr)
{
	if (ptr) { ptr->Release(); ptr = nullptr; }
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

//생성자
RenderingDevice::RenderingDevice()
{
	//상수 버퍼를 담을 공간의 크기를 MAX_BufferSize로 설정
	VertexShaderConstBuffer.resize(MAX_BufferSize);
	PixelShaderConstBuffer.resize(MAX_BufferSize);
	GeometryShaderConstBuffer.resize(MAX_BufferSize);
}

DXGI_FORMAT RenderingDevice::FPRenderTargetFormatToDXGI_FORMAT(FPRenderTargetFormat& RenderTargetFormat)
{
	static const std::unordered_map<FPRenderTargetFormat, DXGI_FORMAT> FormatMap =
	{
		{ FPRenderTargetFormat::R8,         DXGI_FORMAT_R8_UNORM },
		{ FPRenderTargetFormat::RG8,        DXGI_FORMAT_R8G8_UNORM },
		{ FPRenderTargetFormat::RGBA8,      DXGI_FORMAT_R8G8B8A8_UNORM },
		{ FPRenderTargetFormat::RGBA8_SRGB, DXGI_FORMAT_R8G8B8A8_UNORM_SRGB },
		{ FPRenderTargetFormat::R16F,       DXGI_FORMAT_R16_FLOAT },
		{ FPRenderTargetFormat::RGBA16F,    DXGI_FORMAT_R16G16B16A16_FLOAT },
		{ FPRenderTargetFormat::RG16F,      DXGI_FORMAT_R16G16_FLOAT },
		{ FPRenderTargetFormat::R32F,       DXGI_FORMAT_R32_FLOAT },
		{ FPRenderTargetFormat::RGBA32F,    DXGI_FORMAT_R32G32B32A32_FLOAT },
		{ FPRenderTargetFormat::RGBA10A2,   DXGI_FORMAT_R10G10B10A2_UNORM },
	};

	auto it = FormatMap.find(RenderTargetFormat);

	if (it != FormatMap.end())
	{
		return it->second;
	}

	//기본값으로 설정된 RGBA8
	return DXGI_FORMAT_R8G8B8A8_UNORM;
}

DXGI_FORMAT RenderingDevice::FPDepthStencilFormatToDXGI_FORMAT(FPDepthStencilFormat& DepthStencilFormat)
{
	static const std::unordered_map<FPDepthStencilFormat, DXGI_FORMAT> FormatMap =
	{
		{ FPDepthStencilFormat::D16,            DXGI_FORMAT_D16_UNORM },
		{ FPDepthStencilFormat::D24_S8_UINT,     DXGI_FORMAT_D24_UNORM_S8_UINT },
		{ FPDepthStencilFormat::D32F,            DXGI_FORMAT_D32_FLOAT },
		{ FPDepthStencilFormat::D32F_S8X24_UINT, DXGI_FORMAT_D32_FLOAT_S8X24_UINT },
	};

	auto it = FormatMap.find(DepthStencilFormat);

	if (it != FormatMap.end())
	{
		return it->second;
	}

	//기본값으로 설정된 D24_S8_UINT
	return DXGI_FORMAT_D24_UNORM_S8_UINT;
}

DXGI_FORMAT RenderingDevice::DSVFormatToTextureFormat(DXGI_FORMAT& DSVFormat)
{
	static const std::unordered_map<DXGI_FORMAT, DXGI_FORMAT> FormatMap =
	{
		{ DXGI_FORMAT_D16_UNORM,            DXGI_FORMAT_R16_TYPELESS },
		{ DXGI_FORMAT_D24_UNORM_S8_UINT,    DXGI_FORMAT_R24G8_TYPELESS },
		{ DXGI_FORMAT_D32_FLOAT,            DXGI_FORMAT_R32_TYPELESS },
		{ DXGI_FORMAT_D32_FLOAT_S8X24_UINT, DXGI_FORMAT_R32G8X24_TYPELESS },
	};

	auto it = FormatMap.find(DSVFormat);

	if (it != FormatMap.end())
	{
		return it->second;
	}

	return DSVFormat;
}

DXGI_FORMAT RenderingDevice::DSVFormatToSRVFormat(DXGI_FORMAT& DSVFormat)
{
	static const std::unordered_map<DXGI_FORMAT, DXGI_FORMAT> FormatMap =
	{
		{ DXGI_FORMAT_D16_UNORM,            DXGI_FORMAT_R16_UNORM },
		{ DXGI_FORMAT_D24_UNORM_S8_UINT,    DXGI_FORMAT_R24_UNORM_X8_TYPELESS },
		{ DXGI_FORMAT_D32_FLOAT,            DXGI_FORMAT_R32_FLOAT },
		{ DXGI_FORMAT_D32_FLOAT_S8X24_UINT, DXGI_FORMAT_R32_FLOAT_X8X24_TYPELESS },
	};

	auto it = FormatMap.find(DSVFormat);

	if (it != FormatMap.end())
	{
		return it->second;
	}

	return DSVFormat;
}

DXGI_FORMAT RenderingDevice::DSVFormatToStencilSRVFormat(DXGI_FORMAT& DSVFormat)
{
	static const std::unordered_map<DXGI_FORMAT, DXGI_FORMAT> FormatMap =
	{
		{ DXGI_FORMAT_D24_UNORM_S8_UINT,    DXGI_FORMAT_X24_TYPELESS_G8_UINT },
		{ DXGI_FORMAT_D32_FLOAT_S8X24_UINT, DXGI_FORMAT_X32_TYPELESS_G8X24_UINT },
	};

	auto it = FormatMap.find(DSVFormat);

	if (it != FormatMap.end())
	{
		return it->second;
	}

	//No stencil channel for this format (D16, D32F, etc.) : stencil SRV not valid
	return DXGI_FORMAT_UNKNOWN;
}

D3D11_STENCIL_OP RenderingDevice::FPStencilOPToD3DStencilOP(FPStencilOP& StencilOP)
{
	static const std::unordered_map<FPStencilOP, D3D11_STENCIL_OP> FormatMap =
	{
		{ FPStencilOP::KEEP,     D3D11_STENCIL_OP_KEEP },
		{ FPStencilOP::ZERO,     D3D11_STENCIL_OP_ZERO },
		{ FPStencilOP::REPLACE,  D3D11_STENCIL_OP_REPLACE },
		{ FPStencilOP::INCR_SAT, D3D11_STENCIL_OP_INCR_SAT },
		{ FPStencilOP::DECR_SAT, D3D11_STENCIL_OP_DECR_SAT },
		{ FPStencilOP::INVERT,   D3D11_STENCIL_OP_INVERT },
		{ FPStencilOP::INCR,     D3D11_STENCIL_OP_INCR },
		{ FPStencilOP::DECR,     D3D11_STENCIL_OP_DECR },
	};

	auto it = FormatMap.find(StencilOP);

	if (it != FormatMap.end())
	{
		return it->second;
	}

	//Default : KEEP
	return D3D11_STENCIL_OP_KEEP;
}

D3D11_COMPARISON_FUNC RenderingDevice::FPCompraisionFuncToD3DComparisonFunc(FPCompraisonFunc& CompraisonFunc)
{
	static const std::unordered_map<FPCompraisonFunc, D3D11_COMPARISON_FUNC> FormatMap =
	{
		{ FPCompraisonFunc::NERVER,        D3D11_COMPARISON_NEVER },
		{ FPCompraisonFunc::LESS,          D3D11_COMPARISON_LESS },
		{ FPCompraisonFunc::EQUAL,         D3D11_COMPARISON_EQUAL },
		{ FPCompraisonFunc::LESS_EQUAL,    D3D11_COMPARISON_LESS_EQUAL },
		{ FPCompraisonFunc::GREATER,       D3D11_COMPARISON_GREATER },
		{ FPCompraisonFunc::NOT_EQUAL,     D3D11_COMPARISON_NOT_EQUAL },
		{ FPCompraisonFunc::GREATER_EQUAL, D3D11_COMPARISON_GREATER_EQUAL },
		{ FPCompraisonFunc::ALWAYS,        D3D11_COMPARISON_ALWAYS },
	};

	auto it = FormatMap.find(CompraisonFunc);

	if (it != FormatMap.end())
	{
		return it->second;
	}

	//Default : ALWAYS
	return D3D11_COMPARISON_ALWAYS;
}

D3D11_DEPTH_WRITE_MASK RenderingDevice::FPDepthWriteMaskToD3DDepthWriteMask(FPDepthWriteMask& DepthWriteMask)
{
	static const std::unordered_map<FPDepthWriteMask, D3D11_DEPTH_WRITE_MASK> FormatMap =
	{
		{ FPDepthWriteMask::ZERO, D3D11_DEPTH_WRITE_MASK_ZERO },
		{ FPDepthWriteMask::ALL,  D3D11_DEPTH_WRITE_MASK_ALL },
	};

	auto it = FormatMap.find(DepthWriteMask);

	if (it != FormatMap.end())
	{
		return it->second;
	}

	//Default : ALL
	return D3D11_DEPTH_WRITE_MASK_ALL;
}

D3D11_BLEND RenderingDevice::FPBlendToD3DBlend(FPBlend& Blend)
{
	static const std::unordered_map<FPBlend, D3D11_BLEND> FormatMap =
	{
		{ FPBlend::ZERO,             D3D11_BLEND_ZERO },
		{ FPBlend::ONE,              D3D11_BLEND_ONE },
		{ FPBlend::SRC_COLOR,        D3D11_BLEND_SRC_COLOR },
		{ FPBlend::INV_SRC_COLOR,    D3D11_BLEND_INV_SRC_COLOR },
		{ FPBlend::SRC_ALPHA,        D3D11_BLEND_SRC_ALPHA },
		{ FPBlend::INV_SRC_ALPHA,    D3D11_BLEND_INV_SRC_ALPHA },
		{ FPBlend::DEST_ALPHA,       D3D11_BLEND_DEST_ALPHA },
		{ FPBlend::INV_DEST_ALPHA,   D3D11_BLEND_INV_DEST_ALPHA },
		{ FPBlend::DEST_COLOR,       D3D11_BLEND_DEST_COLOR },
		{ FPBlend::INV_DEST_COLOR,   D3D11_BLEND_INV_DEST_COLOR },
		{ FPBlend::SRC_ALPHA_SAT,    D3D11_BLEND_SRC_ALPHA_SAT },
		{ FPBlend::BLEND_FACTOR,     D3D11_BLEND_BLEND_FACTOR },
		{ FPBlend::INV_BLEND_FACTOR, D3D11_BLEND_INV_BLEND_FACTOR },
		{ FPBlend::SRC1_COLOR,       D3D11_BLEND_SRC1_COLOR },
		{ FPBlend::INV_SRC1_COLOR,   D3D11_BLEND_INV_SRC1_COLOR },
		{ FPBlend::SRC1_ALPHA,       D3D11_BLEND_SRC1_ALPHA },
		{ FPBlend::INV_SRC1_ALPHA,   D3D11_BLEND_INV_SRC1_ALPHA },
	};

	auto it = FormatMap.find(Blend);

	if (it != FormatMap.end())
	{
		return it->second;
	}

	//Default : ONE
	return D3D11_BLEND_ONE;
}

D3D11_BLEND_OP RenderingDevice::FPBlendOpToD3DBlendOp(FPBlendOp& BlendOp)
{
	static const std::unordered_map<FPBlendOp, D3D11_BLEND_OP> FormatMap =
	{
		{ FPBlendOp::ADD,          D3D11_BLEND_OP_ADD },
		{ FPBlendOp::SUBTRACT,     D3D11_BLEND_OP_SUBTRACT },
		{ FPBlendOp::REV_SUBTRACT, D3D11_BLEND_OP_REV_SUBTRACT },
		{ FPBlendOp::MIN,          D3D11_BLEND_OP_MIN },
		{ FPBlendOp::MAX,          D3D11_BLEND_OP_MAX },
	};

	auto it = FormatMap.find(BlendOp);

	if (it != FormatMap.end())
	{
		return it->second;
	}

	//Default : ADD
	return D3D11_BLEND_OP_ADD;
}

UINT8 RenderingDevice::FPColorWriteMaskVectorToD3DColorWriteMask(std::vector<FPColorWriteMask>& WriteMask)
{
	static const std::unordered_map<FPColorWriteMask, UINT8> FormatMap =
	{
		{ FPColorWriteMask::RED,   D3D11_COLOR_WRITE_ENABLE_RED },
		{ FPColorWriteMask::GREEN, D3D11_COLOR_WRITE_ENABLE_GREEN },
		{ FPColorWriteMask::BLUE,  D3D11_COLOR_WRITE_ENABLE_BLUE },
		{ FPColorWriteMask::ALPHA, D3D11_COLOR_WRITE_ENABLE_ALPHA },
	};

	UINT8 Mask = 0;

	for (FPColorWriteMask& Write : WriteMask)
	{
		auto it = FormatMap.find(Write);

		if (it != FormatMap.end())
		{
			Mask |= it->second;
		}
	}

	return Mask;
}

D3D11_FILL_MODE RenderingDevice::FPFillModeToD3DFillMode(FPFillMode& FillMode)
{
	static const std::unordered_map<FPFillMode, D3D11_FILL_MODE> FormatMap =
	{
		{ FPFillMode::SOLID,     D3D11_FILL_SOLID },
		{ FPFillMode::WIREFRAME, D3D11_FILL_WIREFRAME },
	};

	auto it = FormatMap.find(FillMode);

	if (it != FormatMap.end())
	{
		return it->second;
	}

	//Default : SOLID
	return D3D11_FILL_SOLID;
}

D3D11_CULL_MODE RenderingDevice::FPCullModeToD3DCullMode(FPCullMode& CullMode)
{
	static const std::unordered_map<FPCullMode, D3D11_CULL_MODE> FormatMap =
	{
		{ FPCullMode::NONE,  D3D11_CULL_NONE },
		{ FPCullMode::FRONT, D3D11_CULL_FRONT },
		{ FPCullMode::BACK,  D3D11_CULL_BACK },
	};

	auto it = FormatMap.find(CullMode);

	if (it != FormatMap.end())
	{
		return it->second;
	}

	//Default : NONE
	return D3D11_CULL_NONE;
}

D3D11_FILTER RenderingDevice::FPSamplerFilterTypeToD3DFilter(FPSamplerFilterType& FilterType)
{
	static const std::unordered_map<FPSamplerFilterType, D3D11_FILTER> FilterMap =
	{
		{ FPSamplerFilterType::Point,              D3D11_FILTER_MIN_MAG_MIP_POINT },
		{ FPSamplerFilterType::BiLinear,           D3D11_FILTER_MIN_MAG_LINEAR_MIP_POINT },
		{ FPSamplerFilterType::TriLinear,          D3D11_FILTER_MIN_MAG_MIP_LINEAR },
		{ FPSamplerFilterType::Anisotropic,        D3D11_FILTER_ANISOTROPIC },
		{ FPSamplerFilterType::ComparisonBiLinear, D3D11_FILTER_COMPARISON_MIN_MAG_LINEAR_MIP_POINT },
	};

	auto it = FilterMap.find(FilterType);

	if (it != FilterMap.end())
	{
		return it->second;
	}

	//Default : TriLinear
	return D3D11_FILTER_MIN_MAG_MIP_LINEAR;
}

D3D11_TEXTURE_ADDRESS_MODE RenderingDevice::FPTextureAddressModeToD3DAddressMode(FPTextureAddressMode& AddressMode)
{
	static const std::unordered_map<FPTextureAddressMode, D3D11_TEXTURE_ADDRESS_MODE> AddressMap =
	{
		{ FPTextureAddressMode::CLAMP,       D3D11_TEXTURE_ADDRESS_CLAMP },
		{ FPTextureAddressMode::WRAP,        D3D11_TEXTURE_ADDRESS_WRAP },
		{ FPTextureAddressMode::MIRROR,      D3D11_TEXTURE_ADDRESS_MIRROR },
		{ FPTextureAddressMode::MIRROR_ONCE, D3D11_TEXTURE_ADDRESS_MIRROR_ONCE },
		{ FPTextureAddressMode::BORDER,      D3D11_TEXTURE_ADDRESS_BORDER },
	};

	auto it = AddressMap.find(AddressMode);

	if (it != AddressMap.end())
	{
		return it->second;
	}

	//Default : CLAMP
	return D3D11_TEXTURE_ADDRESS_CLAMP;
}


//싱글톤 렌더링 디바이스 객체 가져오기
RenderingDevice& RenderingDevice::GetRenderingDevice()
{
	static RenderingDevice RenderingDeviceSingleton;

	return RenderingDeviceSingleton;
}

HRESULT RenderingDevice::SetMSAA(int MSAA) { this->dwAA = MSAA; return S_OK; }
HRESULT RenderingDevice::SetAF(int AF) { this->dwAF = AF; return S_OK; }

void RenderingDevice::SetVSync(bool VSync) { this->IsVSync = VSync; }
void RenderingDevice::SetHz(int Hz) { this->RefreshRate = Hz; }
void RenderingDevice::SetSwapChainRect(int Width, int Height) { this->SwapChainWidth = Width; this->SwapChainHeight = Height; }


// DisplayMode 설정
HRESULT RenderingDevice::SetDisplayMode(HWND hwnd)
{
	HRESULT hr = S_OK;

	//DXGI Display 모드 설정
	RECT rect;
	GetClientRect(hwnd, &rect);
	int BackBufferWidth = rect.right - rect.left;
	int BackBufferHeight = rect.bottom - rect.top;

	//최소화 상태(크기 0)에서 복구하는 경우에는 마지막으로 요청받은 크기를 사용
	DisplayMode.Width = BackBufferWidth > 0 ? BackBufferWidth : SwapChainWidth;
	DisplayMode.Height = BackBufferHeight > 0 ? BackBufferHeight : SwapChainHeight;
	DisplayMode.RefreshRate = { 0, 1 };
	DisplayMode.Format = DXGI_FORMAT_R8G8B8A8_UNORM;

	return hr;
}

// Factory생성
const char* ToString(EGPUDeviceState State)
{
	switch (State)
	{
		case EGPUDeviceState::Uninitialized:		return "Uninitialized";
		case EGPUDeviceState::Ready:				return "Ready";
		case EGPUDeviceState::Lost:					return "Lost";
		case EGPUDeviceState::Releasing:			return "Releasing";
		case EGPUDeviceState::RecreatingDevice:		return "RecreatingDevice";
		case EGPUDeviceState::RecreatingResources:	return "RecreatingResources";
		case EGPUDeviceState::Failed:				return "Failed";
		case EGPUDeviceState::Shutdown:				return "Shutdown";
	}
	return "Unknown";
}

namespace
{
	//CheckDeviceResult Log 에 남길 Resource 이름 (Worker Thread 와 섞이지 않도록 Thread 별)
	thread_local std::string GResourceContext;
}

void RenderingDevice::SetResourceContext(const std::string& ResourceName) { GResourceContext = ResourceName; }
const std::string& RenderingDevice::GetResourceContext() { return GResourceContext; }

bool RenderingDevice::IsDeviceLostResult(HRESULT Result)
{
	return Result == DXGI_ERROR_DEVICE_REMOVED
		|| Result == DXGI_ERROR_DEVICE_RESET
		|| Result == DXGI_ERROR_DEVICE_HUNG
		|| Result == DXGI_ERROR_DRIVER_INTERNAL_ERROR;
}

//Device 소실 탐지 공통 함수
HRESULT RenderingDevice::CheckDeviceResult(HRESULT Result, const char* FunctionName)
{
	if (SUCCEEDED(Result)) return Result;

	//Device 가 제거된 뒤에는 다른 오류 코드가 돌아올 수 있으므로 제거 사유를 함께 확인
	const HRESULT RemovedReason = (Device != nullptr) ? Device->GetDeviceRemovedReason() : S_OK;
	const bool bLost = IsDeviceLostResult(Result) || FAILED(RemovedReason);

	char Codes[96] = {};
	sprintf_s(Codes, "HRESULT = 0x%08lX, DeviceRemovedReason = 0x%08lX", static_cast<unsigned long>(Result), static_cast<unsigned long>(RemovedReason));

	std::string Description = std::string(FunctionName) + " 실패 : " + Codes
		+ ", State = " + ToString(GetDeviceState())
		+ ", Resource = " + (GResourceContext.empty() ? std::string("-") : GResourceContext);

	std::cout << "[RenderingDevice] " << Description << "\n";

	{
		std::lock_guard<std::mutex> Lock(DeviceLostMutex);
		LastFailureDescription = std::move(Description);
	}

	if (bLost) MarkDeviceLost(FAILED(RemovedReason) ? RemovedReason : Result, FunctionName);

	return Result;
}

void RenderingDevice::MarkDeviceLost(HRESULT Reason, const char* FunctionName)
{
	std::lock_guard<std::mutex> Lock(DeviceLostMutex);

	//이미 소실 처리 중이거나, 해제 · 종료 중에 나오는 오류는 새 소실로 보지 않음
	const EGPUDeviceState State = DeviceState.load();
	if (State == EGPUDeviceState::Lost || State == EGPUDeviceState::Releasing || State == EGPUDeviceState::Failed || State == EGPUDeviceState::Shutdown) return;

	DeviceLostReason = Reason;
	DeviceLostFunction = FunctionName;
	DeviceState.store(EGPUDeviceState::Lost);

	char Code[32] = {};
	sprintf_s(Code, "0x%08lX", static_cast<unsigned long>(Reason));
	std::cout << "[RenderingDevice] Device 소실 감지 : " << FunctionName << " (Reason = " << Code << ", 이전 상태 = " << ToString(State) << ")" << "\n";
}

void RenderingDevice::SetDeviceState(EGPUDeviceState NewState)
{
	std::lock_guard<std::mutex> Lock(DeviceLostMutex);

	const EGPUDeviceState OldState = DeviceState.exchange(NewState);
	if (OldState == NewState) return;

	if (NewState == EGPUDeviceState::Ready)
	{
		DeviceLostReason = S_OK;
		DeviceLostFunction.clear();
	}

	std::cout << "[RenderingDevice] Device 상태 : " << ToString(OldState) << " -> " << ToString(NewState) << "\n";
}

bool RenderingDevice::IsDeviceLost() const
{
	const EGPUDeviceState State = GetDeviceState();
	return State == EGPUDeviceState::Lost || State == EGPUDeviceState::Failed;
}

bool RenderingDevice::IsRecovering() const
{
	const EGPUDeviceState State = GetDeviceState();
	return State == EGPUDeviceState::Releasing || State == EGPUDeviceState::RecreatingDevice || State == EGPUDeviceState::RecreatingResources;
}

bool RenderingDevice::CanUseDevice() const
{
	const EGPUDeviceState State = GetDeviceState();
	return State == EGPUDeviceState::Ready || State == EGPUDeviceState::RecreatingDevice || State == EGPUDeviceState::RecreatingResources;
}

void RenderingDevice::RequestDeviceRecovery()
{
#ifdef _DEBUG
	bRecoveryRequested.store(true);
#endif
}

bool RenderingDevice::ApplyRecoveryRequest()
{
	if (!bRecoveryRequested.exchange(false) || !IsDeviceReady()) return false;

	MarkDeviceLost(DXGI_ERROR_DEVICE_RESET, "RequestDeviceRecovery (Debug)");
	return true;
}

HRESULT RenderingDevice::CreateFactory()
{
	HRESULT hr = S_OK;

	//DXGI Factory 생성
	UINT DXGIFactoryFlags = 0;
#if defined(_DEBUG) || !defined(NDEBUG)
	DXGIFactoryFlags |= DXGI_CREATE_FACTORY_DEBUG;
#endif
	hr = CheckDeviceResult(CreateDXGIFactory2(DXGIFactoryFlags, IID_PPV_ARGS(Factory.ReleaseAndGetAddressOf())), "CreateDXGIFactory2");

	return hr;
}

// VRAM이 큰 Adapter를 찾아서 디바이스를 생성
HRESULT RenderingDevice::CreateHighSpecDevice()
{
	HRESULT hr = S_OK;

	//현재 사용중인 Adapter(GPU)를 찾고 D3D11을 지원하는 지 확인
	//Adapter 는 ComPtr 로 해제하지 않음 (의도적으로 남겨 둠)
	//  AppInit_DLLs 로 주입되는 MaestroNet Agent(SoApInit.dll) 가 있는 PC 에서는 EnumAdapters1 이 다른 Index 에
	//  같은 Adapter 객체를 참조 수 없이 또 돌려줌 → 해제하면 공유 객체가 먼저 사라져 Factory · Adapter 호출이 크래시남
	//  (Factory.As(IDXGIFactory6) 도 같은 문제). 참조를 안 놓으면 Adapter 몇 개만큼 남지만 실행은 안전함
	IDXGIAdapter1* Adapter = nullptr;
	IDXGIAdapter1* SelectedAdapter = nullptr;
	SIZE_T MaxDedicatedMemory = 0;

	if (Factory == nullptr) return E_ABORT;

	for (UINT i = 0; Factory->EnumAdapters1(i, &Adapter) != DXGI_ERROR_NOT_FOUND; ++i)
	{
		DXGI_ADAPTER_DESC1 Desc;
		Adapter->GetDesc1(&Desc);

		//CPU 기반 소프트웨어 렌더러라면 무시
		if (Desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) continue;

		//Adapter가 DX11을 지원하는지 확인
		if (SUCCEEDED(D3D11CreateDevice(
			Adapter,
			D3D_DRIVER_TYPE_UNKNOWN,
			nullptr,
			0,
			nullptr,
			0,
			D3D11_SDK_VERSION,
			nullptr,
			nullptr,
			nullptr)))
		{
			//가장 비디오 메모리가 큰 Adapter로 선택
			if (Desc.DedicatedVideoMemory > MaxDedicatedMemory)
			{
				MaxDedicatedMemory = Desc.DedicatedVideoMemory;
				SelectedAdapter = Adapter;
			}
		}
	}

	//Device 복구 중에는 Adapter가 아직 준비되지 않았을 수 있으므로 실패를 돌려줘서 다시 시도할 수 있게 함
	if (SelectedAdapter == nullptr) return CheckDeviceResult(DXGI_ERROR_NOT_FOUND, "EnumAdapters1 (사용 가능한 DX11 Adapter 없음)");

	//색상 Format 설정
	UINT DeviceFlags = D3D11_CREATE_DEVICE_BGRA_SUPPORT;
#if defined(_DEBUG) || !defined(NDEBUG)
	DeviceFlags |= D3D11_CREATE_DEVICE_DEBUG;
#endif

	hr = CreateDevice(SelectedAdapter, DeviceFlags);

	return hr;
}

//디바이스 생성
HRESULT RenderingDevice::CreateDevice(IDXGIAdapter1* Adapter, UINT DeviceFlags)
{
	HRESULT hr = S_OK;
	//D3D Device 생성
	hr = D3D11CreateDevice(
		Adapter,					//비디오 어댑터 포인터 (기본장치는 NULL)
		D3D_DRIVER_TYPE_UNKNOWN,	//어댑터를 작접 고른 경우 UNKNOWN
		nullptr,					//SW Resterizer DLL 핸들, HW 가속시에는 NULL
		DeviceFlags,				//디바이스 생성 플래그. (기본값)
		FeatureLevels,				//(생성할) 디바이스 기능 레벨(Feature Level) 배열
		_countof(FeatureLevels),	//(생성할) 디바이스 기능 레벨(Feature Level) 배열 크기
		D3D11_SDK_VERSION,			//DX SDK 버전.
		Device.ReleaseAndGetAddressOf(),	//[출력] 디바이스 인터페이스 얻기 (Device 복구로 재호출되어도 이전 Device가 누수되지 않도록 ReleaseAndGetAddressOf 사용)
		&ActualLevel,				//[출력] (생성된) 디바이스 기능 레벨. 필요없다면 NULL 설정.
		nullptr						//[출력] 디바이스 컨텍스트 얻기. 필요없다면 NULL 설정.
	);
	//생성에 실패하면 nullptr 접근을 막고 호출한 쪽이 재시도할 수 있게 함
	if (SUCCEEDED(hr) && Device == nullptr) hr = E_FAIL;
	if (FAILED(CheckDeviceResult(hr, "D3D11CreateDevice"))) return hr;

	Device->GetImmediateContext(DeviceContext.ReleaseAndGetAddressOf());	//현재 디바이스 컨텐스트 얻기
	++DeviceGeneration;

	return hr;
}

//SwapChain 생성
HRESULT RenderingDevice::CreateSwapChain(HWND hwnd)
{
	HRESULT hr = S_OK;
	if (Factory == nullptr || Device == nullptr) return E_ABORT;

	//Swap Chain 생성
	DXGI_SWAP_CHAIN_DESC1 SwapChainDesc = {};
	ZeroMemory(&SwapChainDesc, sizeof(SwapChainDesc));

	int BackBufferWidth = (SwapChainWidth > 0) ? SwapChainWidth : DisplayMode.Width;
	int BackBufferHeight = (SwapChainHeight > 0) ? SwapChainHeight : DisplayMode.Height;
	SwapChainDesc.Width = BackBufferWidth;						//해상도 결정(백버퍼 크기)
	SwapChainDesc.Height = BackBufferHeight;
	SwapChainDesc.Format = DisplayMode.Format;						//백버퍼 색상규격
	SwapChainDesc.Stereo = FALSE;									//스테레오 3D렌더링 옵션
	SwapChainDesc.SampleDesc = { dwAA, 0 };							//멀티 샘플링 설정 {Count, Quality} AA 설정 "MSAA"
	SwapChainDesc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;	//용도 설정 : 렌더 타겟
	SwapChainDesc.BufferCount = 1;									//백버퍼 개수
	SwapChainDesc.Scaling = DXGI_SCALING_STRETCH;					//출력 화면 크기가 모니터의 실제 해상도와 다를 때 어떻게 스케일링 할지 여부
	SwapChainDesc.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;			//Present() 이후 백버퍼가 어떻게 처리되는지, 그리고 화면에 표시하는 방식이 무엇인지 정한다.
	SwapChainDesc.AlphaMode = DXGI_ALPHA_MODE_IGNORE;				//알파 처리 방식
	SwapChainDesc.Flags = 0;										//동작 옵션 플랙그

	//전체화면 모드 정보
	DXGI_SWAP_CHAIN_FULLSCREEN_DESC FsDesc = {};
	ZeroMemory(&FsDesc, sizeof(FsDesc));
	FsDesc.RefreshRate.Numerator = IsVSync ? RefreshRate : 0;				//버퍼 갱신율. (수직동기화 VSync 활성화시 표준갱신율 적용 : 60hz)
	FsDesc.RefreshRate.Denominator = IsVSync ? 1 : 0;
	FsDesc.ScanlineOrdering = DXGI_MODE_SCANLINE_ORDER_UNSPECIFIED;
	FsDesc.Scaling = DXGI_MODE_SCALING_UNSPECIFIED;
	FsDesc.Windowed = IsFullScreen ? FALSE : TRUE;

	hr = Factory->CreateSwapChainForHwnd(
		Device.Get(),
		hwnd,
		&SwapChainDesc,
		&FsDesc,
		nullptr,
		SwapChain.ReleaseAndGetAddressOf());

	CheckDeviceResult(hr, "CreateSwapChainForHwnd");

	return hr;
}

HRESULT RenderingDevice::CreateRTTex(UINT SizeX, UINT SizeY, UINT MSAA, bool MipMap, FPRenderTargetFormat& RenderTargetFormat, void** OutRTTex, void** OutResolveTexture)
{
	if (!CanUseDevice()) return E_ABORT;
	HRESULT hr = S_OK;
	//텍스처 정보 구성

	//RenderTarget용 Texture
	D3D11_TEXTURE2D_DESC TextureDesc = {};
	TextureDesc.Width = SizeX;
	TextureDesc.Height = SizeY;
	TextureDesc.MipLevels = 1;					//MSAA를 사용하는 경우 MipLevels를 1로 설정
	TextureDesc.ArraySize = 1;					//추후 다른 Type의 RT Tex를 만들때 변경 필요
	TextureDesc.Format = FPRenderTargetFormatToDXGI_FORMAT(RenderTargetFormat);
	TextureDesc.SampleDesc.Count = MSAA;		//기본 설정은 1이나 MSAA가 사용될 수 있으므로 SRV Texture는 Resolve함
	TextureDesc.Usage = D3D11_USAGE_DEFAULT;
	TextureDesc.BindFlags = D3D11_BIND_RENDER_TARGET;	//용도 RT
	TextureDesc.CPUAccessFlags = 0;
	TextureDesc.MiscFlags = 0;

	ComPtr<ID3D11Texture2D> RTTex;
	hr = CheckDeviceResult(Device->CreateTexture2D(&TextureDesc, NULL, RTTex.GetAddressOf()), "CreateRTTex (RenderTarget Texture2D)");
	if (FAILED(hr)) return hr;

	//SRV용 Texture
	//RenderTarget용 Texture와 구성은 같으나 일부 설정이 다름
	TextureDesc.SampleDesc.Count = 1;		//Texture2D Sample 및 MipMap 생성을 위해서 MSAA 설정을 끈 Texture 생성
	TextureDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE;	//용도 Shader Resource
	//자동 MipMap 설정을 킨 경우
	if (MipMap)
	{
		TextureDesc.MipLevels = 0;	//전체 MipMap 생성
		TextureDesc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;	//용도 RT + SRV, MipMap 자동 생성을 위해
		TextureDesc.MiscFlags = D3D11_RESOURCE_MISC_GENERATE_MIPS;
	}


	ComPtr<ID3D11Texture2D> SRVTex;
	hr = CheckDeviceResult(Device->CreateTexture2D(&TextureDesc, NULL, SRVTex.GetAddressOf()), "CreateRTTex (Resolve Texture2D)");
	if (FAILED(hr)) return hr;

	//둘 다 만들어진 경우에만 외부로 Return
	*OutRTTex = RTTex.Detach();
	*OutResolveTexture = SRVTex.Detach();

	return hr;
}

HRESULT RenderingDevice::CreateRTView(FPRenderTargetFormat& RenderTargetFormat, UINT MSAA, void* InRTTex, void** OutRTView, UINT MipSlice)
{
	if (!CanUseDevice()) return E_ABORT;
	D3D11_RENDER_TARGET_VIEW_DESC  RTVDesc = {};

	RTVDesc.Format = FPRenderTargetFormatToDXGI_FORMAT(RenderTargetFormat);		//Texture 와 동일 Format  유지
	RTVDesc.ViewDimension = D3D11_RTV_DIMENSION_TEXTURE2D;						//2D RT
	RTVDesc.Texture2D.MipSlice = MipSlice;												//2D RT 용 추가 설정 : 밉맵 분할용 밉맵레벨 인덱스

	//MSAA 설정 사용
	if (MSAA > 1)
	{
		RTVDesc.ViewDimension = D3D11_RTV_DIMENSION_TEXTURE2DMS;
		RTVDesc.Texture2DMS.UnusedField_NothingToDefine = 0;
	}

	//렌더타겟 뷰 생성
	ID3D11RenderTargetView* RTView = nullptr;
	ID3D11Texture2D* InTex = static_cast<ID3D11Texture2D*>(InRTTex);
	HRESULT hr = CheckDeviceResult(Device->CreateRenderTargetView(InTex, &RTVDesc, &RTView), "CreateRenderTargetView");
	if (FAILED(hr)) { std::cout << "RTV 생성 실패" << "\n"; return hr; }

	//외부 리턴
	*OutRTView = RTView;

	return hr;
}

HRESULT RenderingDevice::CreateRTSRView(FPRenderTargetFormat& RenderTargetFormat, void* InRTRelsolveTex, void** OutSRVView)
{
	if (!CanUseDevice()) return E_ABORT;
	
	D3D11_SHADER_RESOURCE_VIEW_DESC  SRVVDesc = {};

	SRVVDesc.Format = FPRenderTargetFormatToDXGI_FORMAT(RenderTargetFormat);		//Texture 와 동일 Format  유지
	SRVVDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;							//2D RT
	SRVVDesc.Texture2D.MipLevels = -1;												//2D SRV용 추가 설정 : 밉맵 분할용 밉맵레벨 인덱스
	SRVVDesc.Texture2D.MostDetailedMip = 0;
	//MSAA 설정은 필요시 진행
	

	//렌더타겟 뷰 생성
	ID3D11ShaderResourceView* SRVView = nullptr;
	ID3D11Texture2D* InTex = static_cast<ID3D11Texture2D*>(InRTRelsolveTex);
	HRESULT hr = CheckDeviceResult(Device->CreateShaderResourceView(InTex, &SRVVDesc, &SRVView), "CreateShaderResourceView");
	if (FAILED(hr)) { std::cout << "RTSRV 생성 실패" << "\n"; return hr; }

	//외부 리턴
	*OutSRVView = SRVView;

	return hr;
}

HRESULT RenderingDevice::CreateMipChainRTTex(UINT SizeX, UINT SizeY, UINT MipCount, FPRenderTargetFormat& RenderTargetFormat, void** OutRTTex)
{
	if (!CanUseDevice()) return E_ABORT;
	//RT + SRV 겸용 Texture 하나에 밉 레벨 전체를 직접 담음 (MSAA 없음, 자동 밉 생성도 사용하지 않음 : 밉마다 직접 렌더링해서 채움)
	D3D11_TEXTURE2D_DESC TextureDesc = {};
	TextureDesc.Width = SizeX;
	TextureDesc.Height = SizeY;
	TextureDesc.MipLevels = MipCount;
	TextureDesc.ArraySize = 1;
	TextureDesc.Format = FPRenderTargetFormatToDXGI_FORMAT(RenderTargetFormat);
	TextureDesc.SampleDesc.Count = 1;
	TextureDesc.SampleDesc.Quality = 0;
	TextureDesc.Usage = D3D11_USAGE_DEFAULT;
	TextureDesc.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
	TextureDesc.CPUAccessFlags = 0;
	TextureDesc.MiscFlags = 0;

	ID3D11Texture2D* RTTex = nullptr;
	HRESULT hr = CheckDeviceResult(Device->CreateTexture2D(&TextureDesc, NULL, &RTTex), "CreateTexture2D");
	if (FAILED(hr)) { std::cout << "Mip Chain RT Tex 생성 실패" << "\n"; return hr; }

	*OutRTTex = RTTex;

	return hr;
}

void RenderingDevice::ResolveRenderTarget(FPRenderTargetFormat& RenderTargetFormat, void* InRTTex, void* InResolveTex)
{
	if (!CanUseDevice()) return;
	// MSAA RT를 SRV용 Resolve Texture로 옮겨야 하므로(서로 다른 GPU 리소스) MSAA==1이어도 호출은 필요함
	ID3D11Texture2D* RTTex = static_cast<ID3D11Texture2D*>(InRTTex);
	ID3D11Texture2D* ResolveTex = static_cast<ID3D11Texture2D*>(InResolveTex);
	if (RTTex == nullptr || ResolveTex == nullptr) return;

	//실제 Sample Count를 확인해서, MSAA가 아니면(1) ResolveSubresource 대신 더 가벼운 CopyResource로 분기
	D3D11_TEXTURE2D_DESC RTTexDesc = {};
	RTTex->GetDesc(&RTTexDesc);

	if (RTTexDesc.SampleDesc.Count > 1)
	{
		DeviceContext->ResolveSubresource(ResolveTex, 0, RTTex, 0, FPRenderTargetFormatToDXGI_FORMAT(RenderTargetFormat));
	}
	else
	{
		DeviceContext->CopyResource(ResolveTex, RTTex);
	}
}

HRESULT RenderingDevice::CreateDepthStencilTexture(UINT SizeX, UINT SizeY, UINT MSAA, bool ShaderResource, FPDepthStencilFormat& DepthStencilFormat, void** OutDSTex)
{
	if (!CanUseDevice()) return E_ABORT;
	HRESULT hr = S_OK;

	//깊이 - 스텐실 버퍼용 정보 구성
	D3D11_TEXTURE2D_DESC TextureDesc;
	TextureDesc.Width = SizeX;
	TextureDesc.Height = SizeY;
	TextureDesc.MipLevels = 1;
	TextureDesc.ArraySize = 1;
	TextureDesc.Format = FPDepthStencilFormatToDXGI_FORMAT(DepthStencilFormat);						//깊이 버퍼 Format
	TextureDesc.SampleDesc = { MSAA, 0 };				//MSAA 설정
	TextureDesc.Usage = D3D11_USAGE_DEFAULT;
	TextureDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL;	//깊이-스텐실 버퍼용으로 설정
	TextureDesc.CPUAccessFlags = 0;
	TextureDesc.MiscFlags = 0;

	if (ShaderResource)
	{
		TextureDesc.Format = DSVFormatToTextureFormat(TextureDesc.Format);			//ShaderResource로도 사용된다면 해당 해당 타입으로 변환
		TextureDesc.BindFlags |= D3D11_BIND_SHADER_RESOURCE;						//ShaderResource Binding 추가
	}

	ID3D11Texture2D* Texture;
	hr = CheckDeviceResult(Device->CreateTexture2D(&TextureDesc, NULL, &Texture), "CreateTexture2D");
	if (FAILED(hr)) { std::cout << "DepthStencil Texture Create Fail!" << "\n"; return hr; }
	*OutDSTex = Texture;

	return hr;
}

HRESULT RenderingDevice::CreateDepthStencilView(FPDepthStencilFormat& DepthStencilFormat, UINT MSAA, void* InDSTex, void** OutDSView)
{
	if (!CanUseDevice()) return E_ABORT;
	HRESULT hr = S_OK;

	D3D11_DEPTH_STENCIL_VIEW_DESC DSVDesc = {};
	DSVDesc.Format = FPDepthStencilFormatToDXGI_FORMAT(DepthStencilFormat);
	DSVDesc.Flags = 0;
	DSVDesc.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;
	DSVDesc.Texture2D.MipSlice = 0;

	if (MSAA > 1)
	{
		DSVDesc.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2DMS;
		DSVDesc.Texture2DMS.UnusedField_NothingToDefine = 0;
	}
	
	ID3D11DepthStencilView* DSV;
	ID3D11Texture2D* DSTex = static_cast<ID3D11Texture2D*>(InDSTex);

	hr = CheckDeviceResult(Device->CreateDepthStencilView(DSTex, &DSVDesc, &DSV), "CreateDepthStencilView");
	if (FAILED(hr)) { std::cout << "DSV Create Fail!" << "\n"; return hr; }
	
	*OutDSView = DSV;
	return hr;
}

HRESULT RenderingDevice::CreateReadOnlyDepthStencilView(FPDepthStencilFormat& DepthStencilFormat, UINT MSAA, void* InDSTex, void** OutDSView)
{
	if (!CanUseDevice()) return E_ABORT;
	HRESULT hr = S_OK;

	D3D11_DEPTH_STENCIL_VIEW_DESC DSVDesc = {};
	DSVDesc.Format = FPDepthStencilFormatToDXGI_FORMAT(DepthStencilFormat);
	DSVDesc.Flags = D3D11_DSV_READ_ONLY_DEPTH | D3D11_DSV_READ_ONLY_STENCIL;
	DSVDesc.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;
	DSVDesc.Texture2D.MipSlice = 0;

	if (MSAA > 1)
	{
		DSVDesc.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2DMS;
		DSVDesc.Texture2DMS.UnusedField_NothingToDefine = 0;
	}

	ID3D11DepthStencilView* DSV = nullptr;
	ID3D11Texture2D* DSTex = static_cast<ID3D11Texture2D*>(InDSTex);

	hr = CheckDeviceResult(Device->CreateDepthStencilView(DSTex, &DSVDesc, &DSV), "CreateDepthStencilView");
	if (FAILED(hr)) { std::cout << "ReadOnly DSV Create Fail!" << "\n"; return hr; }

	*OutDSView = DSV;
	return hr;
}

HRESULT RenderingDevice::CreateDepthStencilSRView(FPDepthStencilFormat& DepthStencilFormat, bool ShaderResource, UINT MSAA, void* InDSTex, void** OutDSSRView)
{
	if (!CanUseDevice()) return E_ABORT;
	HRESULT hr = S_OK;
	if (!ShaderResource) return hr;

	D3D11_SHADER_RESOURCE_VIEW_DESC SRVDesc = {};
	DXGI_FORMAT DSVFormat = FPDepthStencilFormatToDXGI_FORMAT(DepthStencilFormat);
	SRVDesc.Format = DSVFormatToSRVFormat(DSVFormat);
	SRVDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
	SRVDesc.Texture2D.MostDetailedMip = 0;
	SRVDesc.Texture2D.MipLevels = 1;
	if (MSAA > 1)
	{
		SRVDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2DMS;
		SRVDesc.Texture2DMS.UnusedField_NothingToDefine = 0;
	}

	ID3D11ShaderResourceView* DSSRV;
	ID3D11Texture2D* DSTex = static_cast<ID3D11Texture2D*>(InDSTex);

	hr = CheckDeviceResult(Device->CreateShaderResourceView(DSTex, &SRVDesc, &DSSRV), "CreateShaderResourceView");
	if (FAILED(hr)) { std::cout << "DSSRV Create Fail!" << "\n"; return hr; }

	*OutDSSRView = DSSRV;
	return hr;
}

HRESULT RenderingDevice::CreateDepthStencilStencilSRView(FPDepthStencilFormat& DepthStencilFormat, bool ShaderResource, UINT MSAA, void* InDSTex, void** OutDSSRView)
{
	if (!CanUseDevice()) return E_ABORT;
	HRESULT hr = S_OK;
	if (!ShaderResource) return hr;

	DXGI_FORMAT DSVFormat = FPDepthStencilFormatToDXGI_FORMAT(DepthStencilFormat);
	DXGI_FORMAT StencilSRVFormat = DSVFormatToStencilSRVFormat(DSVFormat);

	//No stencil channel for this format (D16, D32F, etc.) : skip SRV creation
	if (StencilSRVFormat == DXGI_FORMAT_UNKNOWN) return hr;

	D3D11_SHADER_RESOURCE_VIEW_DESC SRVDesc = {};
	SRVDesc.Format = StencilSRVFormat;
	SRVDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
	SRVDesc.Texture2D.MostDetailedMip = 0;
	SRVDesc.Texture2D.MipLevels = 1;
	if (MSAA > 1)
	{
		SRVDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2DMS;
		SRVDesc.Texture2DMS.UnusedField_NothingToDefine = 0;
	}

	ID3D11ShaderResourceView* DSSRV;
	ID3D11Texture2D* DSTex = static_cast<ID3D11Texture2D*>(InDSTex);

	hr = CheckDeviceResult(Device->CreateShaderResourceView(DSTex, &SRVDesc, &DSSRV), "CreateShaderResourceView");
	if (FAILED(hr)) { std::cout << "Stencil DSSRV Create Fail!" << "\n"; return hr; }

	*OutDSSRView = DSSRV;
	return hr;
}

HRESULT RenderingDevice::CreateDepthStencilArrayTexture(UINT SizeX, UINT SizeY, UINT ArraySize, UINT MSAA, bool ShaderResource, FPDepthStencilFormat& DepthStencilFormat, void** OutDSTex)
{
	if (!CanUseDevice()) return E_ABORT;
	HRESULT hr = S_OK;

	//Cascade Shadow Map 등 Depth-Stencil Texture2DArray용 정보 구성
	D3D11_TEXTURE2D_DESC TextureDesc;
	TextureDesc.Width = SizeX;
	TextureDesc.Height = SizeY;
	TextureDesc.MipLevels = 1;
	TextureDesc.ArraySize = ArraySize;
	TextureDesc.Format = FPDepthStencilFormatToDXGI_FORMAT(DepthStencilFormat);						//깊이 버퍼 Format
	TextureDesc.SampleDesc = { MSAA, 0 };				//MSAA 설정
	TextureDesc.Usage = D3D11_USAGE_DEFAULT;
	TextureDesc.BindFlags = D3D11_BIND_DEPTH_STENCIL;	//깊이-스텐실 버퍼용으로 설정
	TextureDesc.CPUAccessFlags = 0;
	TextureDesc.MiscFlags = 0;

	if (ShaderResource)
	{
		TextureDesc.Format = DSVFormatToTextureFormat(TextureDesc.Format);			//ShaderResource로도 사용된다면 해당 해당 타입으로 변환
		TextureDesc.BindFlags |= D3D11_BIND_SHADER_RESOURCE;						//ShaderResource Binding 추가
	}

	ID3D11Texture2D* Texture;
	hr = CheckDeviceResult(Device->CreateTexture2D(&TextureDesc, NULL, &Texture), "CreateTexture2D");
	if (FAILED(hr)) { std::cout << "DepthStencil Array Texture Create Fail!" << "\n"; return hr; }
	*OutDSTex = Texture;

	return hr;
}

HRESULT RenderingDevice::CreateDepthStencilArrayViews(FPDepthStencilFormat& DepthStencilFormat, UINT MSAA, UINT ArraySize, void* InDSTex, std::vector<void*>* OutDSViews)
{
	if (!CanUseDevice()) return E_ABORT;
	HRESULT hr = S_OK;

	ID3D11Texture2D* DSTex = static_cast<ID3D11Texture2D*>(InDSTex);
	OutDSViews->clear();
	OutDSViews->reserve(ArraySize);

	//Cascade마다 1개씩, Array Slice별 DSV 생성
	for (UINT i = 0; i < ArraySize; i++)
	{
		D3D11_DEPTH_STENCIL_VIEW_DESC DSVDesc = {};
		DSVDesc.Format = FPDepthStencilFormatToDXGI_FORMAT(DepthStencilFormat);
		DSVDesc.Flags = 0;

		if (MSAA > 1)
		{
			DSVDesc.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2DMSARRAY;
			DSVDesc.Texture2DMSArray.FirstArraySlice = i;
			DSVDesc.Texture2DMSArray.ArraySize = 1;
		}
		else
		{
			DSVDesc.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2DARRAY;
			DSVDesc.Texture2DArray.MipSlice = 0;
			DSVDesc.Texture2DArray.FirstArraySlice = i;
			DSVDesc.Texture2DArray.ArraySize = 1;
		}

		ID3D11DepthStencilView* DSV;
		hr = CheckDeviceResult(Device->CreateDepthStencilView(DSTex, &DSVDesc, &DSV), "CreateDepthStencilView");
		if (FAILED(hr))
		{
			for (void* Created : *OutDSViews) static_cast<ID3D11DepthStencilView*>(Created)->Release();
			OutDSViews->clear();
			return hr;
		}

		OutDSViews->push_back(DSV);
	}

	return hr;
}

//전체 Cascade Slice를 포함하는 DSV 1개 생성 (Directional Light당 1회만 Binding하는 Layered Rendering용. Cascade별 개별 DSV는 CreateDepthStencilArrayViews가 그대로 생성)
HRESULT RenderingDevice::CreateDepthStencilArrayView(FPDepthStencilFormat& DepthStencilFormat, UINT MSAA, UINT ArraySize, void* InDSTex, void** OutDSView)
{
	if (!CanUseDevice()) return E_ABORT;
	HRESULT hr = S_OK;

	ID3D11Texture2D* DSTex = static_cast<ID3D11Texture2D*>(InDSTex);

	D3D11_DEPTH_STENCIL_VIEW_DESC DSVDesc = {};
	DSVDesc.Format = FPDepthStencilFormatToDXGI_FORMAT(DepthStencilFormat);
	DSVDesc.Flags = 0;

	if (MSAA > 1)
	{
		DSVDesc.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2DMSARRAY;
		DSVDesc.Texture2DMSArray.FirstArraySlice = 0;
		DSVDesc.Texture2DMSArray.ArraySize = ArraySize;
	}
	else
	{
		DSVDesc.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2DARRAY;
		DSVDesc.Texture2DArray.MipSlice = 0;
		DSVDesc.Texture2DArray.FirstArraySlice = 0;
		DSVDesc.Texture2DArray.ArraySize = ArraySize;
	}

	ID3D11DepthStencilView* DSV;
	hr = CheckDeviceResult(Device->CreateDepthStencilView(DSTex, &DSVDesc, &DSV), "CreateDepthStencilView");
	if (FAILED(hr)) { std::cout << "DepthStencil Array(전체 Slice) DSV Create Fail!" << "\n"; return hr; }

	*OutDSView = DSV;
	return hr;
}

HRESULT RenderingDevice::CreateDepthStencilArraySRView(FPDepthStencilFormat& DepthStencilFormat, bool ShaderResource, UINT MSAA, UINT ArraySize, void* InDSTex, void** OutDSSRView)
{
	if (!CanUseDevice()) return E_ABORT;
	HRESULT hr = S_OK;
	if (!ShaderResource) return hr;

	D3D11_SHADER_RESOURCE_VIEW_DESC SRVDesc = {};
	DXGI_FORMAT DSVFormat = FPDepthStencilFormatToDXGI_FORMAT(DepthStencilFormat);
	SRVDesc.Format = DSVFormatToSRVFormat(DSVFormat);

	if (MSAA > 1)
	{
		SRVDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2DMSARRAY;
		SRVDesc.Texture2DMSArray.FirstArraySlice = 0;
		SRVDesc.Texture2DMSArray.ArraySize = ArraySize;
	}
	else
	{
		SRVDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2DARRAY;
		SRVDesc.Texture2DArray.MostDetailedMip = 0;
		SRVDesc.Texture2DArray.MipLevels = 1;
		SRVDesc.Texture2DArray.FirstArraySlice = 0;
		SRVDesc.Texture2DArray.ArraySize = ArraySize;
	}

	ID3D11ShaderResourceView* DSSRV;
	ID3D11Texture2D* DSTex = static_cast<ID3D11Texture2D*>(InDSTex);

	hr = CheckDeviceResult(Device->CreateShaderResourceView(DSTex, &SRVDesc, &DSSRV), "CreateShaderResourceView");
	if (FAILED(hr)) { std::cout << "DepthStencil Array DSSRV Create Fail!" << "\n"; return hr; }

	*OutDSSRView = DSSRV;
	return hr;
}

HRESULT RenderingDevice::CreateDepthStencilArrayStencilSRView(FPDepthStencilFormat& DepthStencilFormat, bool ShaderResource, UINT MSAA, UINT ArraySize, void* InDSTex, void** OutDSSRView)
{
	if (!CanUseDevice()) return E_ABORT;
	HRESULT hr = S_OK;
	if (!ShaderResource) return hr;

	DXGI_FORMAT DSVFormat = FPDepthStencilFormatToDXGI_FORMAT(DepthStencilFormat);
	DXGI_FORMAT StencilSRVFormat = DSVFormatToStencilSRVFormat(DSVFormat);

	//No stencil channel for this format (D16, D32F, etc.) : skip SRV creation
	if (StencilSRVFormat == DXGI_FORMAT_UNKNOWN) return hr;

	D3D11_SHADER_RESOURCE_VIEW_DESC SRVDesc = {};
	SRVDesc.Format = StencilSRVFormat;

	if (MSAA > 1)
	{
		SRVDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2DMSARRAY;
		SRVDesc.Texture2DMSArray.FirstArraySlice = 0;
		SRVDesc.Texture2DMSArray.ArraySize = ArraySize;
	}
	else
	{
		SRVDesc.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2DARRAY;
		SRVDesc.Texture2DArray.MostDetailedMip = 0;
		SRVDesc.Texture2DArray.MipLevels = 1;
		SRVDesc.Texture2DArray.FirstArraySlice = 0;
		SRVDesc.Texture2DArray.ArraySize = ArraySize;
	}

	ID3D11ShaderResourceView* DSSRV;
	ID3D11Texture2D* DSTex = static_cast<ID3D11Texture2D*>(InDSTex);

	hr = CheckDeviceResult(Device->CreateShaderResourceView(DSTex, &SRVDesc, &DSSRV), "CreateShaderResourceView");
	if (FAILED(hr)) { std::cout << "Stencil DepthStencil Array DSSRV Create Fail!" << "\n"; return hr; }

	*OutDSSRView = DSSRV;
	return hr;
}

HRESULT RenderingDevice::CreateDepthStencilState(FPDepthStencilStateInfo& DepthStencilInfo, void** OutDSState)
{
	if (!CanUseDevice()) return E_ABORT;
	HRESULT hr = S_OK;
	D3D11_DEPTH_STENCIL_DESC Desc = {};

	//Depth 설정
	Desc.DepthEnable = DepthStencilInfo.DepthEnable ? TRUE : FALSE;
	Desc.DepthWriteMask = FPDepthWriteMaskToD3DDepthWriteMask(DepthStencilInfo.DepthWriteMask);
	Desc.DepthFunc = FPCompraisionFuncToD3DComparisonFunc(DepthStencilInfo.DepthFunc);

	// Stencil 설정
	Desc.StencilEnable = DepthStencilInfo.StencilEnable ? TRUE : FALSE;
	Desc.StencilReadMask = static_cast<UINT8>(DepthStencilInfo.StencilReadMask);
	Desc.StencilWriteMask = static_cast<UINT8>(DepthStencilInfo.StencilWriteMask);

	// 앞면 Stencil 연산
	Desc.FrontFace.StencilFailOp = FPStencilOPToD3DStencilOP(DepthStencilInfo.FrontFaceStencilFailOp);
	Desc.FrontFace.StencilDepthFailOp = FPStencilOPToD3DStencilOP(DepthStencilInfo.FrontStencilDepthFailOp);
	Desc.FrontFace.StencilPassOp = FPStencilOPToD3DStencilOP(DepthStencilInfo.FrontStencilPassOp);
	Desc.FrontFace.StencilFunc = FPCompraisionFuncToD3DComparisonFunc(DepthStencilInfo.FrontStencilFunc);

	// 뒷면 Stencil 연산
	Desc.BackFace.StencilFailOp = FPStencilOPToD3DStencilOP(DepthStencilInfo.BackFaceStencilFailOp);
	Desc.BackFace.StencilDepthFailOp = FPStencilOPToD3DStencilOP(DepthStencilInfo.BackStencilDepthFailOp);
	Desc.BackFace.StencilPassOp = FPStencilOPToD3DStencilOP(DepthStencilInfo.BackStencilPassOp);
	Desc.BackFace.StencilFunc = FPCompraisionFuncToD3DComparisonFunc(DepthStencilInfo.BackStencilFunc);

	ID3D11DepthStencilState* State;
	hr = CheckDeviceResult(Device->CreateDepthStencilState(&Desc, &State), "CreateDepthStencilState");
	if (FAILED(hr)) { std::cout << "DepthStencil State Create Fail!" << "\n"; return hr; }

	*OutDSState = State;
	return hr;
}

//BackBuffer를 가져온 후 RenderTargetView 생성
HRESULT RenderingDevice::CreateBackBufferRenderTarget()
{
	if (!CanUseDevice()) return E_ABORT;
	HRESULT hr = S_OK;
	if (SwapChain == nullptr) return E_ABORT;

	//렌더 타겟(백버퍼) 획득
	ComPtr<ID3D11Texture2D> BackBuffer;
	hr = CheckDeviceResult(SwapChain->GetBuffer(0, IID_PPV_ARGS(BackBuffer.GetAddressOf())), "IDXGISwapChain::GetBuffer");
	if (FAILED(hr)) return hr;

	//획득한 백버퍼에 렌더타겟 뷰 생성(렌더타겟 "형"으로 설정함)
	hr = CheckDeviceResult(Device->CreateRenderTargetView(BackBuffer.Get(), NULL, BackBufferRenderTargetView.ReleaseAndGetAddressOf()), "CreateBackBufferRenderTarget");

	return hr;
}

//BackBufferRenderTarget Setting
HRESULT RenderingDevice::OMSetBackBufferRenderTargets(UINT RenderTargetNum, void* InDepthStencilView)
{
	if (!CanUseDevice()) return E_ABORT;
	HRESULT hr = S_OK;

	ID3D11DepthStencilView* DepthStencilView = static_cast<ID3D11DepthStencilView*>(InDepthStencilView);
	DeviceContext->OMSetRenderTargets(RenderTargetNum, BackBufferRenderTargetView.GetAddressOf(), DepthStencilView);

	return hr;
}

HRESULT RenderingDevice::OMSetRenderTargets(UINT RenderTargetNum, void* InRenderTargetView, void* InDepthStencilView)
{
	if (!CanUseDevice()) return E_ABORT;
	HRESULT hr = S_OK;

	ID3D11RenderTargetView* RenderTargetView = static_cast<ID3D11RenderTargetView*>(InRenderTargetView);
	ID3D11DepthStencilView* DepthStencilView = static_cast<ID3D11DepthStencilView*>(InDepthStencilView);

	DeviceContext->OMSetRenderTargets(RenderTargetNum, &RenderTargetView, DepthStencilView);

	return hr;
}

HRESULT RenderingDevice::OMResetRenderTargets()
{
	if (!CanUseDevice()) return E_ABORT;
	HRESULT hr = S_OK;

	DeviceContext->OMSetRenderTargets(0, nullptr, nullptr);

	return hr;
}

//ViewPort 설정
HRESULT RenderingDevice::SetViewPort(float TopLeftX, float TopLeftY, float Width, float Height, float MinDepth, float MaxDepth)
{
	if (!CanUseDevice()) return E_ABORT;
	HRESULT hr = S_OK;

	// 뷰포트 설정
	D3D11_VIEWPORT ViewPort;
	ZeroMemory(&ViewPort, sizeof(ViewPort));
	ViewPort.TopLeftX = TopLeftX;
	ViewPort.TopLeftY = TopLeftY;
	ViewPort.Width = Width;
	ViewPort.Height = Height;
	ViewPort.MinDepth = MinDepth;
	ViewPort.MaxDepth = MaxDepth;
	DeviceContext->RSSetViewports(1, &ViewPort);

	return hr;
}

HRESULT RenderingDevice::SetBackGroundColor(float R, float G, float B, float A)
{
	BackGroundColor.x = R;
	BackGroundColor.y = G;
	BackGroundColor.z = B;
	BackGroundColor.w = A;

	return S_OK;
}

void RenderingDevice::ClearBackBuffer(void* InDepthStencilView, float ClearDepth, UINT8 ClearStencil)
{
	if (!CanUseDevice()) return;
	ID3D11DepthStencilView* DepthStencilView = static_cast<ID3D11DepthStencilView*>(InDepthStencilView);

	DeviceContext->ClearRenderTargetView(BackBufferRenderTargetView.Get(), (float*)&BackGroundColor);
	DeviceContext->ClearDepthStencilView(DepthStencilView, D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, ClearDepth, ClearStencil);
}

void RenderingDevice::ClearRenderTargetView(void* InRenderTargetView, float* ClearColor)
{
	if (!CanUseDevice() || InRenderTargetView == nullptr) return;
	ID3D11RenderTargetView* RenderTargetView = static_cast<ID3D11RenderTargetView*>(InRenderTargetView);
	DeviceContext->ClearRenderTargetView(RenderTargetView, ClearColor);
}

void RenderingDevice::ClearDepthStencilView(void* InDepthStencilView, float ClearDepth, UINT8 ClearStencil)
{
	if (!CanUseDevice() || InDepthStencilView == nullptr) return;
	ID3D11DepthStencilView* DepthStencilView = static_cast<ID3D11DepthStencilView*>(InDepthStencilView);
	DeviceContext->ClearDepthStencilView(DepthStencilView, D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, ClearDepth, ClearStencil);
}

HRESULT RenderingDevice::RenderTargetPresent()
{
	if (!IsDeviceReady() || SwapChain == nullptr) return E_ABORT;

	//Present시 첫번째 인자 SyncInterval이 VSync 여부 ( 0 : 끔 , 1 : 켬(모니터 주사율에 맞춤) , 2 : 수직동기마다 출력)
	const HRESULT PresentResult = CheckDeviceResult(SwapChain->Present(IsVSync ? 1 : 0, 0), "IDXGISwapChain::Present");

	//Present 가 성공해도 Device 가 제거 사유를 가지고 있으면 소실
	if (SUCCEEDED(PresentResult)) CheckDeviceResult(Device->GetDeviceRemovedReason(), "ID3D11Device::GetDeviceRemovedReason");

	//이번 Frame의 DrawCall 횟수 Log (매 Frame 출력되어 콘솔을 가득 채우므로 주석 처리. 필요할 때만 주석을 해제해서 사용)
	//std::cout << "[RenderingDevice] Frame DrawCall Count = " << DrawCallCount << "\n";

	//RenderPass별 DrawCall 횟수 Log (위와 같은 이유로 주석 처리)
	//for (const std::pair<const std::string, unsigned int>& Pair : DrawCallCountByRenderPass)
	//{
	//	std::cout << "[RenderingDevice]   - " << Pair.first << " = " << Pair.second << "\n";
	//}

	//Log를 출력하지 않아도 다음 Frame을 위해 집계는 매 Frame 비움
	DrawCallCountByRenderPass.clear();

	DrawCallCount = 0;

	return PresentResult;
}

//
// [DX 버퍼의 종류]
// 
// D3D11_BUFFER_DESC.Usage
// 
//	1. 기본 버퍼 : Default , GPU의 읽기/쓰기. 통상정인 버퍼 사용. 내용을 갱신할때는 UpdateSubResource 사용 (VRAM)
//  2. 동적 버퍼 : Dynamic , CPU (쓰기) GPU (읽기), 빈번한 내용 변화시, 내용을 갱신할때는 Map / Unmap 사용 (RAM의 공유 메모리)
//  3. 기타 :	Immutable	: GPU(읽기 전용), CPU 접근 불가, 내용 변경 불가 (VRAM)
//				Staging		: GPU에서 CPU로 복사 가능.	 (RAM의 공유 메모리 중에서도 GPU Write에 최적화된 메모리)
//



//VertexBuffer 생성
//
// DX10 부터 버퍼 자원의 규격이 통합
// 버퍼 생성시 그 용도(VB, IB..)를 결정
// 
// param		VertexData		정점 데이터포인터
// param		Size			정점 데이터크기
// param		Stride			정점 데이터 하나의 크기
//
HRESULT RenderingDevice::CreateVertexBuffer(void* VertexData, UINT Size, UINT Stride, void** OutBuffer)
{
	if (OutBuffer == nullptr || VertexData == nullptr || Size == 0 || Stride == 0) return E_INVALIDARG;
	if (!CanUseDevice()) return E_ABORT;

	// 정점 버퍼 정보 구성
	D3D11_BUFFER_DESC Bd = {};
	ZeroMemory(&Bd, sizeof(Bd));
	Bd.Usage			= D3D11_USAGE_DEFAULT;		//버퍼 사용방식
	Bd.ByteWidth		= Size * Stride;						//버퍼 크기
	Bd.BindFlags		= D3D11_BIND_VERTEX_BUFFER;	//버퍼 용도 : 정점 버퍼
	Bd.CPUAccessFlags	= 0;

	D3D11_SUBRESOURCE_DATA Rd;
	ZeroMemory(&Rd, sizeof(Rd));
	Rd.pSysMem = VertexData;						//버퍼에 저장될 데이터 : "정점들"

	//정점 버퍼 생성
	ID3D11Buffer* VertexBuffer = nullptr;

	const HRESULT hr = CheckDeviceResult(Device->CreateBuffer(&Bd, &Rd, &VertexBuffer), "CreateVertexBuffer");
	if (FAILED(hr)) return hr;

	*OutBuffer = VertexBuffer;
	return hr;
}

HRESULT RenderingDevice::CreateIndexBuffer(void* IndexData, UINT Size, UINT Stride, void** OutBuffer)
{
	if (OutBuffer == nullptr || IndexData == nullptr || Size == 0 || Stride == 0) return E_INVALIDARG;
	if (!CanUseDevice()) return E_ABORT;

	// 정점 버퍼 정보 구성
	D3D11_BUFFER_DESC Bd = {};
	ZeroMemory(&Bd, sizeof(Bd));
	Bd.Usage = D3D11_USAGE_DEFAULT;		//버퍼 사용방식
	Bd.ByteWidth = Size * Stride;			//버퍼 크기
	Bd.BindFlags = D3D11_BIND_INDEX_BUFFER;	//버퍼 용도 : 색인 버퍼
	Bd.CPUAccessFlags = 0;

	D3D11_SUBRESOURCE_DATA Rd;
	ZeroMemory(&Rd, sizeof(Rd));
	Rd.pSysMem = IndexData;						//버퍼에 저장될 데이터 : "정점들"

	//정점 버퍼 생성
	ID3D11Buffer* IndexBuffer = nullptr;

	const HRESULT hr = CheckDeviceResult(Device->CreateBuffer(&Bd, &Rd, &IndexBuffer), "CreateIndexBuffer");
	if (FAILED(hr)) return hr;

	*OutBuffer = IndexBuffer;
	return hr;
}

// StructuredBuffer 생성
//
// param		BufferData			초기화 데이터 포인터 (nullptr이면 초기화 없이 생성)
// param		StructureByteStride	Struct 하나의 크기 (Byte)
// param		ElementCount		버퍼가 담는 전체 Struct 개수 (용량)
//
HRESULT RenderingDevice::CreateStructuredBuffer(void* BufferData, UINT StructureByteStride, UINT ElementCount, void** OutBuffer)
{
	if (!CanUseDevice()) return E_ABORT;
	HRESULT hr = S_OK;

	D3D11_BUFFER_DESC Bd = {};
	ZeroMemory(&Bd, sizeof(Bd));
	//Dynamic : 같은 Buffer 를 Batch / Frame 마다 Map(WRITE_DISCARD) 로 다시 채워 재사용 (Buffer 를 매번 만들고 해제하지 않기 위함)
	Bd.Usage				= D3D11_USAGE_DYNAMIC;								//버퍼 사용방식
	Bd.ByteWidth			= StructureByteStride * ElementCount;				//버퍼 전체 크기
	Bd.BindFlags			= D3D11_BIND_SHADER_RESOURCE;						//버퍼 용도 : Shader Resource
	Bd.CPUAccessFlags		= D3D11_CPU_ACCESS_WRITE;
	Bd.MiscFlags			= D3D11_RESOURCE_MISC_BUFFER_STRUCTURED;			//StructuredBuffer 플래그
	Bd.StructureByteStride	= StructureByteStride;

	ID3D11Buffer* StructuredBuffer = nullptr;

	if (BufferData != nullptr)
	{
		D3D11_SUBRESOURCE_DATA Rd = {};
		ZeroMemory(&Rd, sizeof(Rd));
		Rd.pSysMem = BufferData;

		hr = Device->CreateBuffer(&Bd, &Rd, &StructuredBuffer);
	}
	else
	{
		hr = Device->CreateBuffer(&Bd, nullptr, &StructuredBuffer);
	}

	if (FAILED(CheckDeviceResult(hr, "CreateStructuredBuffer"))) return hr;

	*OutBuffer = StructuredBuffer;

	return hr;
}

//StructuredBuffer 내용 갱신 (Dynamic Buffer)
HRESULT RenderingDevice::UpdateStructuredBuffer(void* InBuffer, const void* Data, UINT ByteSize)
{
	if (InBuffer == nullptr || Data == nullptr || ByteSize == 0) return E_INVALIDARG;

	return WriteDynamicBuffer(static_cast<ID3D11Buffer*>(InBuffer), Data, ByteSize, "UpdateStructuredBuffer (Map)");
}

//Dynamic Buffer 갱신 공통 처리 : Map 이 실패하면 memcpy 하지 않음
HRESULT RenderingDevice::WriteDynamicBuffer(ID3D11Buffer* Buffer, const void* Data, UINT ByteSize, const char* FunctionName)
{
	if (Buffer == nullptr || Data == nullptr) return E_INVALIDARG;
	if (!CanUseDevice()) return E_ABORT;

	D3D11_MAPPED_SUBRESOURCE Mapped{};
	const HRESULT hr = CheckDeviceResult(DeviceContext->Map(Buffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &Mapped), FunctionName);
	if (FAILED(hr)) return hr;

	if (Mapped.pData != nullptr) memcpy(Mapped.pData, Data, ByteSize);
	DeviceContext->Unmap(Buffer, 0);

	return hr;
}

//Shader Asset 하나의 Resource Binding 분석
bool RenderingDevice::ReflectShaderResources(void* ShaderByteCode, FPShaderType Stage, FPShaderResourceLayout& OutLayout)
{
	OutLayout = FPShaderResourceLayout{};
	if (ShaderByteCode == nullptr) return false;

	ID3DBlob* ByteCode = static_cast<ID3DBlob*>(ShaderByteCode);

	ID3D11ShaderReflection* Reflection = nullptr;
	if (FAILED(D3DReflect(ByteCode->GetBufferPointer(), ByteCode->GetBufferSize(), IID_ID3D11ShaderReflection, reinterpret_cast<void**>(&Reflection))) || Reflection == nullptr)
	{
		std::cout << "Shader Resource Reflection Fail!" << "\n";
		return false;
	}

	D3D11_SHADER_DESC ShaderDesc = {};
	if (FAILED(Reflection->GetDesc(&ShaderDesc)))
	{
		Reflection->Release();
		return false;
	}

	bool bResult = true;
	for (UINT Index = 0; Index < ShaderDesc.BoundResources && bResult; ++Index)
	{
		D3D11_SHADER_INPUT_BIND_DESC Binding = {};
		if (FAILED(Reflection->GetResourceBindingDesc(Index, &Binding))) continue;

		const std::string Name = Binding.Name;

		if (Binding.Type == D3D_SIT_CBUFFER)
		{
			OutLayout.ConstantBuffers.push_back({ Name, Binding.BindPoint });
		}
		else if (Binding.Type == D3D_SIT_STRUCTURED)
		{
			//StructuredBuffer 는 NumSamples 에 Element 크기(Stride) 가 담김. Member Layout 은 합치는 쪽에서 채움
			std::shared_ptr<FPStructuredBufferLayout> Buffer = std::make_shared<FPStructuredBufferLayout>();
			Buffer->Name = Name;
			Buffer->ShaderType = Stage;
			Buffer->Slot = Binding.BindPoint;
			Buffer->StructureByteStride = Binding.NumSamples;
			OutLayout.StructuredBuffers.push_back(Buffer);
		}
		else if (Binding.Type == D3D_SIT_TEXTURE || Binding.Type == D3D_SIT_SAMPLER)
		{
			// 배열은 BindPoint에서 시작하여 BindCount개의 연속 슬롯을 점유
			const unsigned int Limit = Binding.Type == D3D_SIT_TEXTURE ? 128u : 16u;
			if (Binding.BindCount == 0 || Binding.BindPoint >= Limit || Binding.BindCount > Limit - Binding.BindPoint)
			{
				std::cout << "셰이더 리소스의 슬롯 범위가 유효하지 않음: " + Name << "\n";
				bResult = false;
				break;
			}

			if (Binding.Type == D3D_SIT_SAMPLER)
			{
				for (unsigned int ArrayIndex = 0; ArrayIndex < Binding.BindCount; ++ArrayIndex)
				{
					FPReflectionSamplerInfo Entry;
					Entry.Name = Binding.BindCount > 1 ? Name + "[" + std::to_string(ArrayIndex) + "]" : Name;
					Entry.Slot = Binding.BindPoint + ArrayIndex;
					Entry.BindCount = Binding.BindCount;
					OutLayout.Samplers.push_back(Entry);
				}
			}
			else
			{
				FPTextureType TextureType = Texture2D;
				if (Binding.Dimension == D3D_SRV_DIMENSION_TEXTURE2D) { TextureType = Texture2D; }
				else if (Binding.Dimension == D3D_SRV_DIMENSION_TEXTURE2DARRAY) { TextureType = Texture2DArray; }
				else if (Binding.Dimension == D3D_SRV_DIMENSION_TEXTURECUBE) { TextureType = CubeMap; }
				else if (Binding.Dimension == D3D_SRV_DIMENSION_TEXTURE2DMS) { TextureType = Texture2DMS; }
				else { std::cout << "지원하지 않는 텍스처 차원: " + Name << "\n"; bResult = false; break; }

				// 배열 요소마다 AssetName을 개별 관리할 수 있도록 항목을 나눔
				for (unsigned int ArrayIndex = 0; ArrayIndex < Binding.BindCount; ++ArrayIndex)
				{
					FPReflectionResourceInfo Entry;
					Entry.Name = Binding.BindCount > 1 ? Name + "[" + std::to_string(ArrayIndex) + "]" : Name;
					Entry.TextureType = TextureType;
					Entry.Slot = Binding.BindPoint + ArrayIndex;
					Entry.BindCount = Binding.BindCount;
					OutLayout.Resources.push_back(Entry);
				}
			}
		}
	}

	Reflection->Release();
	OutLayout.bReflected = bResult;
	return bResult;
}

// StructuredBuffer SRV 생성
//
// param		InBuffer		SRV를 생성할 StructuredBuffer
// param		ElementCount	버퍼가 담는 전체 Struct 개수 (용량)
//
HRESULT RenderingDevice::CreateStructuredBufferSRV(void* InBuffer, UINT ElementCount, void** OutSRV)
{
	if (!CanUseDevice()) return E_ABORT;
	HRESULT hr = S_OK;

	D3D11_SHADER_RESOURCE_VIEW_DESC SRVDesc = {};
	ZeroMemory(&SRVDesc, sizeof(SRVDesc));
	SRVDesc.Format					= DXGI_FORMAT_UNKNOWN;			//StructuredBuffer는 Format을 사용하지 않음
	SRVDesc.ViewDimension			= D3D11_SRV_DIMENSION_BUFFER;
	SRVDesc.Buffer.FirstElement		= 0;
	SRVDesc.Buffer.NumElements		= ElementCount;

	ID3D11ShaderResourceView* SRV = nullptr;

	hr = Device->CreateShaderResourceView(static_cast<ID3D11Buffer*>(InBuffer), &SRVDesc, &SRV);
	if (FAILED(CheckDeviceResult(hr, "CreateStructuredBufferSRV"))) return hr;

	*OutSRV = SRV;

	return hr;
}

// 상수 버퍼 생성
//
// 14개 등록 가능. 다른 셰이더와 혼용 가능.
// 셰이더 소스에 임의 지정 가능. register(b#)으로 지정, 약어 b = 상수버퍼
//

HRESULT RenderingDevice::CreateVertexShaderConstBuffer(UINT Size)
{
	return CreateConstBufferSet(VertexShaderConstBuffer, Size);
}

HRESULT RenderingDevice::CreatePixelShaderConstBuffer(UINT Size)
{
	return CreateConstBufferSet(PixelShaderConstBuffer, Size);
}

HRESULT RenderingDevice::CreateGeometryShaderConstBuffer(UINT Size)
{
	return CreateConstBufferSet(GeometryShaderConstBuffer, Size);
}

HRESULT RenderingDevice::CreateConstBufferSet(std::vector<ID3D11Buffer*>& Buffers, UINT Size)
{
	//새 버퍼를 모두 만든 뒤에만 교체 (중간에 실패하면 임시 버퍼는 ComPtr 이 해제)
	std::vector<ComPtr<ID3D11Buffer>> NewBuffers(Buffers.size());
	for (ComPtr<ID3D11Buffer>& NewBuffer : NewBuffers)
	{
		const HRESULT hr = CreateConstBuffer(Size, NewBuffer.GetAddressOf());
		if (FAILED(hr)) return hr;
	}

	for (size_t i = 0; i < Buffers.size(); ++i)
	{
		if (Buffers[i] != nullptr) Buffers[i]->Release();
		Buffers[i] = NewBuffers[i].Detach();
	}

	return S_OK;
}

HRESULT RenderingDevice::CreateConstBuffer(UINT Size, ID3D11Buffer** ReturnConstBuffer)
{
	if (ReturnConstBuffer == nullptr || Size == 0) return E_INVALIDARG;
	if (!CanUseDevice()) return E_ABORT;

	D3D11_BUFFER_DESC BufferDesc = {};
	ZeroMemory(&BufferDesc, sizeof(BufferDesc));
	BufferDesc.Usage = D3D11_USAGE_DYNAMIC;
	BufferDesc.ByteWidth = Size;
	BufferDesc.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
	BufferDesc.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;

	//상수 버퍼 생성
	ID3D11Buffer* pConstBuffer = nullptr;
	const HRESULT hr = CheckDeviceResult(Device->CreateBuffer(&BufferDesc, nullptr, &pConstBuffer), "CreateConstBuffer");
	if (FAILED(hr)) return hr;

	*ReturnConstBuffer = pConstBuffer;

	return hr;
}

HRESULT RenderingDevice::VSSetConstantBuffers(UINT StartSlot, UINT NumBuffers)
{
	if (!CanUseDevice()) return E_ABORT;
	HRESULT hr = S_OK;
	DeviceContext->VSSetConstantBuffers(StartSlot, NumBuffers, &VertexShaderConstBuffer[StartSlot]);
	return hr;
}

HRESULT RenderingDevice::PSSetConstantBuffers(UINT StartSlot, UINT NumBuffers)
{
	if (!CanUseDevice()) return E_ABORT;
	HRESULT hr = S_OK;
	DeviceContext->PSSetConstantBuffers(StartSlot, NumBuffers, &PixelShaderConstBuffer[StartSlot]);
	return hr;
}

HRESULT RenderingDevice::GSSetConstantBuffers(UINT StartSlot, UINT NumBuffers)
{
	if (!CanUseDevice()) return E_ABORT;
	HRESULT hr = S_OK;
	DeviceContext->GSSetConstantBuffers(StartSlot, NumBuffers, &GeometryShaderConstBuffer[StartSlot]);
	return hr;
}

HRESULT RenderingDevice::UpdateVertexShaderSubresource(UINT Slot, const uint8_t* pSrcData, UINT Offset, UINT Size)
{
	if (pSrcData == nullptr || Slot >= VertexShaderConstBuffer.size()) return E_INVALIDARG;

	//memcpy 형식 : 고정 크기 상수 버퍼보다 작은 가변 크기 사용자 상수 버퍼를 대응하기 위함
	return WriteDynamicBuffer(VertexShaderConstBuffer[Slot], pSrcData + Offset, Size, "UpdateVertexShaderSubresource (Map)");
}

HRESULT RenderingDevice::UpdatePixelShaderSubresource(UINT Slot, const uint8_t* pSrcData, UINT Offset, UINT Size)
{
	if (pSrcData == nullptr || Slot >= PixelShaderConstBuffer.size()) return E_INVALIDARG;

	return WriteDynamicBuffer(PixelShaderConstBuffer[Slot], pSrcData + Offset, Size, "UpdatePixelShaderSubresource (Map)");
}

HRESULT RenderingDevice::UpdateGeometryShaderConstantBuffer(UINT Slot, const uint8_t* pSrcData, UINT Offset, UINT Size)
{
	if (pSrcData == nullptr || Slot >= GeometryShaderConstBuffer.size()) return E_INVALIDARG;

	return WriteDynamicBuffer(GeometryShaderConstBuffer[Slot], pSrcData + Offset, Size, "UpdateGeometryShaderConstantBuffer (Map)");
}

HRESULT RenderingDevice::ReflectionShader(void* VScode, void* PScode, const std::set<std::pair<FPShaderType, std::string> >& ManagedCBs, FPShaderReflectionData* OutReflectionData, FPConstantBufferRenderData* OutVS, FPConstantBufferRenderData* OutPS)
{
	HRESULT hr = S_OK;
	std::set<std::pair<FPShaderType, std::string> > FoundCBs;
	FPShaderReflectionData NextLayout;
	FPConstantBufferRenderData NextVS;
	FPConstantBufferRenderData NextPS;

	//Pass 0 : VS, Pass 1 : PS
	for (unsigned int Pass = 0; Pass < 2; ++Pass)
	{
		const FPShaderType Stage = Pass == 0 ? FPShaderType::VS : FPShaderType::PS;
		FPConstantBufferRenderData& Destination = Pass == 0 ? NextVS : NextPS;
		ID3DBlob* ByteCode = Pass == 0 ? static_cast<ID3DBlob*>(VScode) : static_cast<ID3DBlob*>(PScode);

		//셰이더 리플렉션 정보를 받아옴
		ID3D11ShaderReflection* Reflection = nullptr;
		hr = D3DReflect(ByteCode->GetBufferPointer(), ByteCode->GetBufferSize(), IID_ID3D11ShaderReflection, reinterpret_cast<void**>(&Reflection));
		if (FAILED(hr) || Reflection == nullptr) { std::cout << "Shader Reflection Fail!" << "\n"; return E_FAIL; }

		D3D11_SHADER_DESC ShaderDesc = {};
		hr = Reflection->GetDesc(&ShaderDesc);
		if (FAILED(hr)) { std::cout << "Shader 메타데이터 조회 실패!" << "\n"; return E_FAIL; }

		for (UINT Index = 0; Index < ShaderDesc.BoundResources; ++Index)
		{
			D3D11_SHADER_INPUT_BIND_DESC Binding = {};
			hr = Reflection->GetResourceBindingDesc(Index, &Binding);
			if (FAILED(hr)) continue;

			const std::string Name = Binding.Name;

			//바인딩 타입이 상수버퍼인경우
			if (Binding.Type == D3D_SIT_CBUFFER)
			{
				// JSON에 없는 CB들 (ex: Light/Object/Viewport )등은 내부 정보도 조회하지 않음
				if (ManagedCBs.count(std::make_pair(Stage, Name)) == 0) continue;

				//상수버퍼 정보를 가져옴
				ID3D11ShaderReflectionConstantBuffer* CB = Reflection->GetConstantBufferByName(Name.c_str());
				D3D11_SHADER_BUFFER_DESC CBDesc = {};
				hr = CB->GetDesc(&CBDesc);
				if (CB == nullptr || FAILED(hr) || CBDesc.Size == 0 || CBDesc.Size % 16 != 0 || CBDesc.Size > 9232)
				{
					std::cout << "상수 버퍼 메타데이터 또는 크기가 유효하지 않음 : " + Name << "\n";
					return E_FAIL;
				}

				// CPU 버퍼는 VS, PS별 연속 메모리로 확보하고 개별 CB의 위치를 기록
				const size_t CBStart = Destination.Buffer.size();
				Destination.Buffer.resize(CBStart + CBDesc.Size, 0);
				Destination.ConstantBuffers.push_back({ Binding.BindPoint, CBStart, CBDesc.Size });
				FoundCBs.insert(std::make_pair(Stage, Name));

				const size_t OldCount = NextLayout.Parameters.size();
				for (UINT VariableIndex = 0; VariableIndex < CBDesc.Variables; ++VariableIndex)
				{
					//각 버퍼의 데이터를 가져옴
					ID3D11ShaderReflectionVariable* Variable = CB->GetVariableByIndex(VariableIndex);
					D3D11_SHADER_VARIABLE_DESC VarDesc = {};
					hr = Variable->GetDesc(&VarDesc);
					if (FAILED(hr) || VarDesc.Name == nullptr) continue;
					if (VarDesc.StartOffset > CBDesc.Size || VarDesc.Size > CBDesc.Size - VarDesc.StartOffset)
					{
						std::cout << "상수 버퍼 변수 범위를 벗어남: " + Name << "\n";
						return E_FAIL;
					}

					//AppendMaterialParameter (각 버퍼의 데이터 등록)
					hr = AppendMaterialParameter(Variable->GetType(), VarDesc.Name, VarDesc.StartOffset, CBDesc.Size, CBStart, Stage, Name, NextLayout);
					if (FAILED(hr))
					{
						std::cout << "구조체 분석 실패: " + Name << "\n";
						return E_FAIL;
					}
				}

				if (NextLayout.Parameters.size() == OldCount)
				{
					std::cout << "MaterialConstBuffer에서 지원하는 Parameter가 없음" + Name << "\n";
					return E_FAIL;
				}
			}
			else if (Stage == FPShaderType::PS && (Binding.Type == D3D_SIT_TEXTURE || Binding.Type == D3D_SIT_SAMPLER)) //PS 이면서, Texture, Sampler 처리
			{
				// 배열은 BindPoint에서 시작하여 BindCount개의 연속 슬롯을 점유
				const unsigned int Limit = Binding.Type == D3D_SIT_TEXTURE ? 128u : 16u;
				if (Binding.BindCount == 0 || Binding.BindPoint >= Limit || Binding.BindCount > Limit - Binding.BindPoint)
				{
					std::cout << "셰이더 리소스의 슬롯 범위가 유효하지 않음: " + Name << "\n";
					return E_FAIL;
				}

				if (Binding.Type == D3D_SIT_SAMPLER)
				{
					// 샘플러 배열도 원소마다 독립된 상태와 실제 슬롯을 보관
					for (unsigned int ArrayIndex = 0; ArrayIndex < Binding.BindCount; ++ArrayIndex)
					{
						FPReflectionSamplerInfo Entry;
						Entry.Name = Binding.BindCount > 1 ? Name + "[" + std::to_string(ArrayIndex) + "]" : Name;
						Entry.Slot = Binding.BindPoint + ArrayIndex;
						Entry.BindCount = Binding.BindCount;

						for (size_t Index = 0; Index < NextLayout.Samplers.size(); ++Index)
						{
							if (NextLayout.Samplers[Index].Name == Entry.Name || NextLayout.Samplers[Index].Slot == Entry.Slot)
							{
								std::cout << "Sampler 이름 또는 슬롯이 중복됨: " + Name << "\n";
								return E_FAIL;
							}
						}
						NextLayout.Samplers.push_back(Entry);
					}
				}

				if (Binding.Type == D3D_SIT_TEXTURE)
				{
					FPTextureType TextureType = Texture2D;
					if (Binding.Dimension == D3D_SRV_DIMENSION_TEXTURE2D) { TextureType = Texture2D; }
					else if (Binding.Dimension == D3D_SRV_DIMENSION_TEXTURE2DARRAY) { TextureType = Texture2DArray; }
					else if (Binding.Dimension == D3D_SRV_DIMENSION_TEXTURECUBE) { TextureType = CubeMap; }
					else if (Binding.Dimension == D3D_SRV_DIMENSION_TEXTURE2DMS) { TextureType = Texture2DMS; }
					else { std::cout <<  "지원하지 않는 텍스처 차원: " + Name << "\n"; return E_FAIL; }

					FPReflectionResourceInfo Entry;
					Entry.Name = Name;
					Entry.Slot = Binding.BindPoint;
					Entry.BindCount = Binding.BindCount;
					// 배열 요소마다 AssetName을 개별 관리할 수 있도록 항목을 나눔
					for (unsigned int ArrayIndex = 0; ArrayIndex < Binding.BindCount; ++ArrayIndex)
					{
						FPReflectionResourceInfo Entry;
						Entry.Name = Binding.BindCount > 1 ? Name + "[" + std::to_string(ArrayIndex) + "]" : Name;
						Entry.TextureType = TextureType;
						Entry.Slot = Binding.BindPoint + ArrayIndex;
						Entry.BindCount = Binding.BindCount;

						for (size_t Index = 0; Index < NextLayout.Resources.size(); ++Index)
						{
							if (NextLayout.Resources[Index].Name == Entry.Name || NextLayout.Resources[Index].Slot == Entry.Slot)
							{
								std::cout << "Texture 이름 또는 슬롯이 중복됨: " + Entry.Name << "\n";
								return E_FAIL;
							}
						}
						NextLayout.Resources.push_back(Entry);
					}
				}
			}
		}
	}

	// JSON이 요청한 CB가 최적화로 제거되었거나 다른 Stage에 있으면 오류
	for (std::set < std::pair<FPShaderType, std::string> >::const_iterator It = ManagedCBs.begin(); It != ManagedCBs.end(); ++It)
	{
		if (FoundCBs.count(*It) == 0)
		{
			std::cout << "컴파일된 셰이더에서 찾지 못한 상수 버퍼: " + It->second << "\n";
			return E_FAIL;

		}
	}

	*(OutReflectionData) = std::move(NextLayout);
	*(OutVS) = std::move(NextVS);
	*(OutPS) = std::move(NextPS);

	return hr;
}

HRESULT RenderingDevice::AppendMaterialParameter(ID3D11ShaderReflectionType* ReflectedType, const std::string& MemberName, size_t RelativeOffset, size_t ConstantBufferSize, size_t BufferStart, FPShaderType Stage, const std::string& ConstantBufferName, FPShaderReflectionData& Layout)
{
	if (ReflectedType == nullptr) return E_FAIL;
	HRESULT hr = S_OK;

	D3D11_SHADER_TYPE_DESC TypeDesc = {};
	hr = ReflectedType->GetDesc(&TypeDesc);
	if (FAILED(hr)) return E_FAIL;

	//구조체인 경우
	if (TypeDesc.Class == D3D_SVC_STRUCT)
	{
		// 구조체 배열은 별도 패킹 규칙이 필요하므로 이번 지원 대상에서 제외
		if (TypeDesc.Elements != 0)
		{
			return E_FAIL;
		}

		for (UINT MemberIndex = 0; MemberIndex < TypeDesc.Members; ++MemberIndex)
		{
			ID3D11ShaderReflectionType* ChildType = ReflectedType->GetMemberTypeByIndex(MemberIndex);
			const char* ChildName = ReflectedType->GetMemberTypeName(MemberIndex);
			if (ChildType == nullptr || ChildName == nullptr) return E_FAIL;

			D3D11_SHADER_TYPE_DESC ChildDesc = {};
			hr = ChildType->GetDesc(&ChildDesc);
			if (FAILED(hr)) return E_FAIL;

			if (RelativeOffset > ConstantBufferSize || ChildDesc.Offset > ConstantBufferSize - RelativeOffset)
			{
				std::cout << "구조체 멤버 오프셋이 상수 버퍼 범위를 벗어남: " + MemberName << "\n";
				return E_FAIL;
			}

			//재귀를 통해 구조체 안에 각 요소를 등록
			hr = AppendMaterialParameter(ChildType, MemberName + "." + ChildName, RelativeOffset + ChildDesc.Offset, ConstantBufferSize, BufferStart, Stage, ConstantBufferName, Layout);
			if (FAILED(hr))
			{
				return E_FAIL;
			}
		}
		return S_OK;
	}

	//flot , float2 , float3, floa4 형식외의 형식은 넘어감
	if ((TypeDesc.Class != D3D_SVC_SCALAR && TypeDesc.Class != D3D_SVC_VECTOR) || TypeDesc.Type != D3D_SVT_FLOAT || TypeDesc.Rows != 1 || TypeDesc.Columns == 0 || TypeDesc.Columns > 4)
	{
		std::cout << "MaterialConstBuffer에서 지원하지 않는 Parameter: " + MemberName << "\n";
		return E_FAIL;
	}

	// HLSL의 float 계열 배열은 각 원소가 16바이트 경계에서 시작함
	const size_t DataSize = sizeof(float) * TypeDesc.Columns;
	const unsigned int ArrayCount = TypeDesc.Elements == 0 ? 1u : TypeDesc.Elements;
	const size_t ArrayStride = TypeDesc.Elements == 0 ? 0u : 16u;

	if (RelativeOffset > ConstantBufferSize || DataSize > ConstantBufferSize - RelativeOffset)
	{
		std::cout << "Parameter가 상수 버퍼 크기를 초과함 " + MemberName << "\n";
		return E_FAIL;
	}

	//배열인 경우
	if (TypeDesc.Elements != 0)
	{
		// 첫 원소 이외의 모든 원소도 상수 버퍼 범위 안인지 확인
		const size_t Remaining = ConstantBufferSize - RelativeOffset - DataSize;
		if (static_cast<size_t>(ArrayCount - 1) > Remaining / ArrayStride)
		{
			std::cout << "배열 Parameter가 상수 버퍼 크기를 초과함: " + MemberName << "\n";
			return E_FAIL;
		}
	}

	for (size_t Index = 0; Index < Layout.Parameters.size(); ++Index)
	{
		const FPReflectionParameterInfo& Existing = Layout.Parameters[Index];
		if (Existing.Type == Stage && Existing.ConstantBufferName == ConstantBufferName && Existing.ParameterName == MemberName)
		{
			std::cout << "중복 Parameter: " + ConstantBufferName + "." + MemberName << "\n";
			return E_FAIL;
		}
	}

	FPReflectionParameterInfo Entry;
	Entry.Type = Stage;
	Entry.ConstantBufferName = ConstantBufferName;
	Entry.ParameterName = MemberName;
	Entry.BufferOffset = BufferStart + RelativeOffset;
	Entry.Components = TypeDesc.Columns;
	Entry.ArrayCount = ArrayCount;
	Entry.ArrayStride = ArrayStride;
	Layout.Parameters.push_back(Entry);

	return hr;
}

HRESULT RenderingDevice::CreateInputLayout(D3D11_INPUT_ELEMENT_DESC* Ed, DWORD Num, ID3DBlob* InVSCode, ID3D11InputLayout** ReturnLayout)
{
	if (!CanUseDevice()) return E_ABORT;

	HRESULT hr = S_OK;

	//정점 입력구조 객체 생성
	//함께 사용될 셰이더(컴파일된 바이너리 코드)가 필요

	hr = Device->CreateInputLayout(Ed, Num, InVSCode->GetBufferPointer(), InVSCode->GetBufferSize(), ReturnLayout);
	return CheckDeviceResult(hr, "CreateInputLayout");
}

void RenderingDevice::OMSetDepthStencilState(void* InDepthStencilState, UINT StencilRef)
{
	if (!CanUseDevice()) return;
	ID3D11DepthStencilState* DepthStencilState = static_cast<ID3D11DepthStencilState*>(InDepthStencilState);
	DeviceContext->OMSetDepthStencilState(DepthStencilState, StencilRef);
}

HRESULT RenderingDevice::CreateSamplerState(FPSamplerStateInfo& SamplerStateInfo, void** OutSamplerState)
{
	if (!CanUseDevice()) return E_ABORT;
	HRESULT hr = S_OK;

	D3D11_SAMPLER_DESC Desc = {};
	Desc.Filter = FPSamplerFilterTypeToD3DFilter(SamplerStateInfo.Filter);
	Desc.AddressU = FPTextureAddressModeToD3DAddressMode(SamplerStateInfo.AddressU);
	Desc.AddressV = FPTextureAddressModeToD3DAddressMode(SamplerStateInfo.AddressV);
	Desc.AddressW = FPTextureAddressModeToD3DAddressMode(SamplerStateInfo.AddressW);
	Desc.ComparisonFunc = FPCompraisionFuncToD3DComparisonFunc(SamplerStateInfo.ComparisonFunc);
	Desc.BorderColor[0] = SamplerStateInfo.BorderColor.x;
	Desc.BorderColor[1] = SamplerStateInfo.BorderColor.y;
	Desc.BorderColor[2] = SamplerStateInfo.BorderColor.z;
	Desc.BorderColor[3] = SamplerStateInfo.BorderColor.w;
	Desc.MaxAnisotropy = SamplerStateInfo.MaxAnisotropy;
	Desc.MinLOD = SamplerStateInfo.MinLOD;
	Desc.MaxLOD = SamplerStateInfo.MaxLOD;
	Desc.MipLODBias = SamplerStateInfo.MipLODBias;

	ID3D11SamplerState* State;
	hr = CheckDeviceResult(Device->CreateSamplerState(&Desc, &State), "CreateSamplerState");
	if (FAILED(hr)) { std::cout << "SamplerState Create Fail!" << "\n"; return hr; }

	*OutSamplerState = State;
	return hr;
}

HRESULT RenderingDevice::PSSetSamplers(UINT Slot, UINT NumSamplers, void* InSamplerState)
{
	if (!CanUseDevice()) return E_ABORT;
	ID3D11SamplerState* pSamplerState = static_cast<ID3D11SamplerState*>(InSamplerState);
	ID3D11SamplerState* const* ppSamplerState = &pSamplerState;
	DeviceContext->PSSetSamplers(Slot, NumSamplers, ppSamplerState);
	return S_OK;
}

HRESULT RenderingDevice::GSSetSamplers(UINT Slot, UINT NumSamplers, void* InSamplerState)
{
	if (!CanUseDevice()) return E_ABORT;
	ID3D11SamplerState* pSamplerState = static_cast<ID3D11SamplerState*>(InSamplerState);
	ID3D11SamplerState* const* ppSamplerState = &pSamplerState;
	DeviceContext->GSSetSamplers(Slot, NumSamplers, ppSamplerState);
	return S_OK;
}

///////////////////////////////////
//
// 블렌드 상태 객체 생성
//
HRESULT RenderingDevice::CreateBlendState(FPBlendStateInfo& BlendStateInfo, void** OutBSState)
{
	if (!CanUseDevice()) return E_ABORT;
	HRESULT hr = S_OK;
	D3D11_BLEND_DESC Desc = {};

	Desc.AlphaToCoverageEnable = BlendStateInfo.AlphaToCoverageEnable ? TRUE : FALSE;
	Desc.IndependentBlendEnable = BlendStateInfo.IndependentBlendEnable ? TRUE : FALSE;

	UINT RenderTargetCount = static_cast<UINT>(BlendStateInfo.RenderTargets.size());
	if (RenderTargetCount > D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT)
	{
		RenderTargetCount = D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT;
	}

	for (UINT i = 0; i < RenderTargetCount; ++i)
	{
		FPRenderTargetBlendDesc& RTBlend = BlendStateInfo.RenderTargets[i];

		D3D11_RENDER_TARGET_BLEND_DESC& RTDesc = Desc.RenderTarget[i];
		RTDesc.BlendEnable = RTBlend.BlendEnable ? TRUE : FALSE;
		RTDesc.SrcBlend = FPBlendToD3DBlend(RTBlend.SrcBlend);
		RTDesc.DestBlend = FPBlendToD3DBlend(RTBlend.DestBlend);
		RTDesc.BlendOp = FPBlendOpToD3DBlendOp(RTBlend.BlendOp);

		RTDesc.SrcBlendAlpha = FPBlendToD3DBlend(RTBlend.SrcBlendAlpha);
		RTDesc.DestBlendAlpha = FPBlendToD3DBlend(RTBlend.DestBlendAlpha);
		RTDesc.BlendOpAlpha = FPBlendOpToD3DBlendOp(RTBlend.BlendOpAlpha);

		RTDesc.RenderTargetWriteMask = FPColorWriteMaskVectorToD3DColorWriteMask(RTBlend.RenderTargetWriteMask);

		//IndependentBlendEnable이 false면 RenderTarget[0] 설정이 전체 슬롯에 적용됨
		if (!BlendStateInfo.IndependentBlendEnable)
		{
			break;
		}
	}

	ID3D11BlendState* State;
	hr = CheckDeviceResult(Device->CreateBlendState(&Desc, &State), "CreateBlendState");
	if (FAILED(hr)) { std::cout << "BlendState Create Fail!" << "\n"; return hr; }

	*OutBSState = State;
	return hr;
}

void RenderingDevice::OMSetBlendState(void* InBlendState)
{
	if (!CanUseDevice()) return;
	ID3D11BlendState* BlendState = static_cast<ID3D11BlendState*>(InBlendState);
	DeviceContext->OMSetBlendState(BlendState, NULL, 0xFFFFFFFF);
}



//Font Create
//지정한 .sfont 로 SpriteFont 를 만듦 (DirectXTK). 경로 · LineSpacing · DefaultCharacter 는 하드코딩하지 않고 호출한 쪽(FPAssetManager::MakeFont)이 정함
SpriteFont* RenderingDevice::CreateSpriteFont(const std::wstring& FilePath)
{
	if (Device == nullptr || !CanUseDevice())
	{
		std::wcout << L"폰트 생성 실패 : Device 가 없습니다 : " << FilePath << L"\n";
		return nullptr;
	}

	//파일 유효성 확인 (없는 파일을 열려 해서 DirectXTK 가 예외를 던지기 전에 알림)
	std::error_code Error;
	if (FilePath.empty() || !std::filesystem::is_regular_file(std::filesystem::path(FilePath), Error))
	{
		std::wcout << L"폰트 생성 실패 : 파일이 없습니다 : " << FilePath << L"\n";
		return nullptr;
	}

	try
	{
		return new SpriteFont(Device.Get(), FilePath.c_str());
	}
	catch (std::exception& e)
	{
		//잘못된 .sfont 형식 등
		std::wcout << L"폰트 생성 실패 : " << FilePath << L" : ";
		std::cout << e.what() << "\n";
		CheckDeviceResult(Device->GetDeviceRemovedReason(), "CreateSpriteFont");
	}

	return nullptr;
}

//Font Batch Create
SpriteBatch* RenderingDevice::CreateSpriteBatch()
{
	if (Device == nullptr || !CanUseDevice()) return nullptr;

	//장치 목록 획득
	ComPtr<ID3D11DeviceContext> DC;
	Device->GetImmediateContext(DC.GetAddressOf());

	try
	{
		return new SpriteBatch(DC.Get());
	}
	catch (std::exception& e)
	{
		std::cout << "[RenderingDevice] SpriteBatch 생성 실패 : " << e.what() << "\n";
		CheckDeviceResult(Device->GetDeviceRemovedReason(), "CreateSpriteBatch");
	}

	return nullptr;
}

//Device 정보 얻기
void RenderingDevice::GetDeviceInfo()
{
	//장치 기능레벨 확인
	GetFeatureLevel();

	//GPU 정보 얻기
	GetAdapterInfo();
}

//DX 기능 레벨 구하기
void RenderingDevice::GetFeatureLevel()
{
	static const TCHAR* StrFeature[4][5] =
	{
		{ L"DX9",   L"DX9.1",  L"DX9.2", L"DX9.3", L"N/A"	},
		{ L"DX10",  L"DX10.1", L"N/A",   L"N/A",   L"N/A"	},
		{ L"DX11",  L"DX11.1", L"DX11.2",L"DX11.3",L"DX11.4"},
		{ L"DX12",  L"DX12.1"  L"DX12.2",L"N/A",   L"N/A"	}
	};

	UINT Feat = ActualLevel;
	UINT Ver = 0;
	UINT Sub = 0;

#define OFFSET 0x9;

	Ver = ((Feat & 0xf000) >> 12) - OFFSET;	//메인 버전 산출
	Sub = ((Feat & 0x0f00) >> 8);			//하위 버전 산출

	StrFeatureLevel = StrFeature[Ver][Sub];
}

HRESULT RenderingDevice::GetAdapterInfo()
{
	IDXGIAdapter1* Adapter = nullptr;

	//Device 복구로 재호출되어도 Adapter 정보가 중복으로 쌓이지 않도록 비움
	DevInfo.clear();

	for (UINT i = 0; Factory->EnumAdapters1(i, &Adapter) != DXGI_ERROR_NOT_FOUND; ++i)
	{
		DEVICEINFO Di;
		ZeroMemory(&Di, sizeof(Di));
		Di.Index = i;
		Adapter->GetDesc1(&Di.AdapterDescription);				//어뎁터 정보 획득.
		GetDXMonitorInfo(Adapter, Di);
		GetDXVRAMInfo(Adapter, Di);
		DevInfo.push_back(Di);

		SafeRelease(Adapter);
	}

	//정보 취득후, 접근한 인터페이스를 해제 (메모리 누수 방지
	SafeRelease(Adapter);

	return S_OK;
}

HRESULT RenderingDevice::GetDXMonitorInfo(IDXGIAdapter1* Adapter, DEVICEINFO& Di)
{
	IDXGIOutput* Output;
	DXGI_OUTPUT_DESC od;
	HRESULT hr = S_OK;

	for (UINT i = 0; Adapter->EnumOutputs(i, &Output) != DXGI_ERROR_NOT_FOUND; ++i)
	{
		Output->GetDesc(&od); //정보 획득
		Di.OuputDesc.push_back(od);

		SafeRelease(Output);
	}

	return hr;
}

HRESULT RenderingDevice::GetDXVRAMInfo(IDXGIAdapter1* Adapter, DEVICEINFO& Di)
{
	IDXGIAdapter4* Adapter4 = nullptr;

	HRESULT hr = Adapter->QueryInterface(__uuidof(IDXGIAdapter4), reinterpret_cast<void**>(&Adapter4));

	ZeroMemory(&Di.VRAMInfo, sizeof(Di.VRAMInfo));
	if (FAILED(hr) || Adapter4 == nullptr) return hr;

	//Adapter4 참조는 일부러 해제하지 않음 : CreateHighSpecDevice 의 MaestroNet Agent 문제와 겹칠 수 있어 별도 검증 후 수정
	hr = Adapter4->QueryVideoMemoryInfo(
		0,
		DXGI_MEMORY_SEGMENT_GROUP_LOCAL,
		&Di.VRAMInfo
	);

	return hr;
}

HRESULT RenderingDevice::CreateRasterizerState(FPRasterizerStateInfo& RasterizerStateInfo, void** OutRSState)
{
	if (!CanUseDevice()) return E_ABORT;
	HRESULT hr = S_OK;

	D3D11_RASTERIZER_DESC Desc = {};
	Desc.FillMode = FPFillModeToD3DFillMode(RasterizerStateInfo.FillMode);
	Desc.CullMode = FPCullModeToD3DCullMode(RasterizerStateInfo.CullMode);
	Desc.FrontCounterClockwise = RasterizerStateInfo.FrontCounterClockwise ? TRUE : FALSE;
	Desc.DepthBias = RasterizerStateInfo.DepthBias;
	Desc.DepthBiasClamp = RasterizerStateInfo.DepthBiasClamp;
	Desc.SlopeScaledDepthBias = RasterizerStateInfo.SlopeScaledDepthBias;
	Desc.DepthClipEnable = RasterizerStateInfo.DepthClipEnable ? TRUE : FALSE;
	Desc.ScissorEnable = RasterizerStateInfo.ScissorEnable ? TRUE : FALSE;
	Desc.MultisampleEnable = RasterizerStateInfo.MultisampleEnable ? TRUE : FALSE;
	Desc.AntialiasedLineEnable = RasterizerStateInfo.AntialiasedLineEnable ? TRUE : FALSE;

	ID3D11RasterizerState* State;
	hr = CheckDeviceResult(Device->CreateRasterizerState(&Desc, &State), "CreateRasterizerState");
	if (FAILED(hr)) { std::cout << "RasterizerState Create Fail!" << "\n"; return hr; }

	*OutRSState = State;
	return hr;
}

void RenderingDevice::RSSetState(void* InRasterizerState)
{
	if (!CanUseDevice()) return;
	ID3D11RasterizerState* State = static_cast<ID3D11RasterizerState*>(InRasterizerState);
	DeviceContext->RSSetState(State);
}


void RenderingDevice::VSSetShader(void* VS)
{
	if (!CanUseDevice()) return;
	ID3D11VertexShader* pVS = static_cast<ID3D11VertexShader*>(VS);
	DeviceContext->VSSetShader(pVS, nullptr, 0);
}

void RenderingDevice::PSSetShader(void* PS)
{
	if (!CanUseDevice()) return;
	ID3D11PixelShader* pPS = static_cast<ID3D11PixelShader*>(PS);
	DeviceContext->PSSetShader(pPS, nullptr, 0);
}

void RenderingDevice::GSSetShader(void* GS)
{
	if (!CanUseDevice()) return;
	ID3D11GeometryShader* pGS = static_cast<ID3D11GeometryShader*>(GS);
	DeviceContext->GSSetShader(pGS, nullptr, 0);
}

//Geometry Shader는 Cascade Shadow Map Rendering 전용이므로, 사용이 끝나면 반드시 nullptr로 Binding을 해제해 다른 RenderPass의 Pipeline State에 남지 않도록 함
void RenderingDevice::ResetGeometryShader()
{
	if (!CanUseDevice()) return;
	DeviceContext->GSSetShader(nullptr, nullptr, 0);
}

HRESULT RenderingDevice::CreateGeometryShader(const void* ShaderBytecode, SIZE_T BytecodeLength, void** OutGS)
{
	if (!CanUseDevice()) return E_ABORT;
	HRESULT hr = S_OK;

	ID3D11GeometryShader* GS = nullptr;
	hr = Device->CreateGeometryShader(ShaderBytecode, BytecodeLength, nullptr, &GS);
	if (FAILED(CheckDeviceResult(hr, "CreateGeometryShader"))) return hr;

	*OutGS = GS;
	return hr;
}


void RenderingDevice::IASetVertexBuffers(UINT StartSlot, UINT NumBuffers, void* VertexBuffer, UINT* Strides, UINT* Offsets)
{
	if (!CanUseDevice()) return;
	ID3D11Buffer* VB = static_cast<ID3D11Buffer*>(VertexBuffer);
	DeviceContext->IASetVertexBuffers(StartSlot, NumBuffers, &VB, Strides, Offsets);
}

void RenderingDevice::IASetIndexBuffers(void* IndexBuffer, UINT Offset)
{
	if (!CanUseDevice()) return;
	ID3D11Buffer* IB = static_cast<ID3D11Buffer*>(IndexBuffer);
	DeviceContext->IASetIndexBuffer(IB, DXGI_FORMAT_R32_UINT ,Offset);
}


void RenderingDevice::IASetInputLayout(void* InputLayout)
{
	if (!CanUseDevice()) return;
	ID3D11InputLayout* pInputLayout = static_cast<ID3D11InputLayout*>(InputLayout);
	DeviceContext->IASetInputLayout(pInputLayout);
}

void RenderingDevice::IASetPrimitiveTopology(Topology topo)
{
	if (!CanUseDevice()) return;
	D3D_PRIMITIVE_TOPOLOGY D3DTopo = D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST;
	
	switch (topo)
	{
		case Topology::TRIANGLELIST:
			D3DTopo = D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST;
			break;

		case Topology::TRIANGLESTRIP:
			D3DTopo = D3D10_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP;
			break;

		case Topology::LINELIST:
			D3DTopo = D3D11_PRIMITIVE_TOPOLOGY_LINELIST;
			break;
	}
	DeviceContext->IASetPrimitiveTopology(D3DTopo);
}

//장치 제거
HRESULT RenderingDevice::DeviceFinalize()
{
	SetDeviceState(EGPUDeviceState::Shutdown);

	//Device 소유 객체 해제 (ComPtr은 Reset으로 해제해서 싱글톤 소멸 시 이중 해제가 일어나지 않도록 함)
	ReleaseDeviceResources();

#ifdef _DEBUG
	//남아 있는 DXGI 객체를 Debug 출력 창에 보고
	ComPtr<IDXGIDebug1> DxgiDebug;
	if (SUCCEEDED(DXGIGetDebugInterface1(0, IID_PPV_ARGS(DxgiDebug.GetAddressOf()))))
	{
		DxgiDebug->ReportLiveObjects(DXGI_DEBUG_ALL, static_cast<DXGI_DEBUG_RLO_FLAGS>(DXGI_DEBUG_RLO_DETAIL | DXGI_DEBUG_RLO_IGNORE_INTERNAL));
	}
#endif

	return S_OK;
}

//Pipeline Binding 해제 : Asset 해제 전에 호출해서 Pipeline이 해제될 리소스를 붙잡고 있지 않도록 함
void RenderingDevice::ClearDeviceState()
{
	if (DeviceContext)
	{
		DeviceContext->ClearState();
		DeviceContext->Flush();
	}
}

//Device 소유 객체 해제 (Asset은 해제하지 않음, 여러 번 호출해도 안전)
void RenderingDevice::ReleaseDeviceResources()
{
	//장치 상태 리셋 : 제거 전에 초기화 필수 (메모리 누수 방지)
	ClearDeviceState();

	//상수 버퍼 해제
	for (std::vector<ID3D11Buffer*>* Buffers : { &VertexShaderConstBuffer, &PixelShaderConstBuffer, &GeometryShaderConstBuffer })
	{
		for (ID3D11Buffer*& ConstBuffer : *Buffers) SafeRelease(ConstBuffer);
	}

	BackBufferRenderTargetView.Reset();

	//전체화면 상태에서 SwapChain을 해제하면 안 되므로 먼저 창 모드로 전환
	if (SwapChain)
	{
		SwapChain->SetFullscreenState(FALSE, nullptr);
	}
	SwapChain.Reset();

	//SwapChain 해제로 미뤄진 파괴까지 처리한 뒤 Context 해제
	ClearDeviceState();
	DeviceContext.Reset();

#ifdef _DEBUG
	//남아 있는 Device 객체를 Debug 출력 창에 보고
	ComPtr<ID3D11Debug> DeviceDebug;
	if (Device) Device.As(&DeviceDebug);
	if (DeviceDebug)
	{
		DeviceDebug->ReportLiveDeviceObjects(static_cast<D3D11_RLDO_FLAGS>(D3D11_RLDO_DETAIL | D3D11_RLDO_IGNORE_INTERNAL));
		DeviceDebug.Reset();
	}
#endif

	Device.Reset();
	Factory.Reset();

	//Adapter 정보는 새 Device 생성 시 GetDeviceInfo가 다시 채움
	DevInfo.clear();
}

void RenderingDevice::SetCurrentRenderPass(const std::string& InRenderPassName)
{
	CurrentRenderPassName = InRenderPassName;
}

HRESULT RenderingDevice::Draw(UINT VertexCount, UINT StartVertexLocation)
{
	if (!CanUseDevice()) return E_ABORT;
	DeviceContext->Draw(VertexCount, StartVertexLocation);
	++DrawCallCount;
	++DrawCallCountByRenderPass[CurrentRenderPassName];
	return S_OK;
}

HRESULT RenderingDevice::DrawIndexed(UINT IndexCount, UINT StartIndexLocation, INT BaseVertexLocation)
{
	if (!CanUseDevice()) return E_ABORT;
	DeviceContext->DrawIndexed(IndexCount, StartIndexLocation, BaseVertexLocation);
	++DrawCallCount;
	++DrawCallCountByRenderPass[CurrentRenderPassName];
	return S_OK;
}

//WIC Texture Load
HRESULT RenderingDevice::CreateWICTextureFromFile(std::string& FilePath, void** TextureResourceView)
{
	if (!CanUseDevice()) return E_ABORT;
	HRESULT hr = S_OK;
	ID3D11Device* DevicePointer = Device.Get();
	ID3D11DeviceContext* DeviceContextPointer = DeviceContext.Get();
	ID3D11ShaderResourceView* TextureRV = nullptr;

	std::wstring TexturePath(FilePath.begin(), FilePath.end());
	//hr = DirectX::CreateWICTextureFromFile(DevicePointer, TexturePath.c_str(), nullptr, &TextureRV);

	size_t Maxsize = 0;
	D3D11_USAGE Usage = D3D11_USAGE_DEFAULT;
	unsigned int BindFlag = D3D11_BIND_SHADER_RESOURCE;	// 밉맵이 없고 압축 포맷이 아닌 경우에만 DirectXTK가 자동으로 RenderTarget/GenerateMips를 붙여줌
	unsigned int CpuAccessFlag = 0;
	unsigned int MiscFlag = 0;

	hr = DirectX::CreateWICTextureFromFileEx(DevicePointer, DeviceContextPointer, TexturePath.c_str(), 
		Maxsize, 								//Mip-map 텍스처 생성.
		Usage,
		BindFlag,
		CpuAccessFlag,
		MiscFlag,		//밉멥 생성 플래그.★
		WIC_LOADER_DEFAULT,
		nullptr, &TextureRV);

	if (FAILED(CheckDeviceResult(hr, "CreateWICTextureFromFile")))
	{
		std::cout << FilePath << " 텍스처 로드 실패" << "\n";
		return hr;
	}

	*TextureResourceView = TextureRV;
	return hr;
}

//DDS Texture Load
HRESULT RenderingDevice::CreateDDSTextureFromFile(std::string& FilePath, void** TextureResourceView)
{
	if (!CanUseDevice()) return E_ABORT;
	HRESULT hr = S_OK;
	ID3D11Device* DevicePointer = Device.Get();
	ID3D11DeviceContext* DeviceContextPointer = DeviceContext.Get();
	ID3D11ShaderResourceView* TextureRV = nullptr;

	std::wstring TexturePath(FilePath.begin(), FilePath.end());

	size_t Maxsize = 0;
	D3D11_USAGE Usage = D3D11_USAGE_DEFAULT;
	unsigned int BindFlag = D3D11_BIND_SHADER_RESOURCE;	// 밉맵이 없고 압축 포맷이 아닌 경우에만 DirectXTK가 자동으로 RenderTarget/GenerateMips를 붙여줌
	unsigned int CpuAccessFlag = 0;
	unsigned int MiscFlag = 0;

	hr = DirectX::CreateDDSTextureFromFileEx(DevicePointer, DeviceContextPointer, TexturePath.c_str(), 
											Maxsize,
											Usage,
											BindFlag,
											CpuAccessFlag,
											MiscFlag,
											DDS_LOADER_DEFAULT,
											nullptr,
											&TextureRV);


	if (FAILED(CheckDeviceResult(hr, "CreateDDSTextureFromFile")))
	{
		std::cout << FilePath << " 텍스처 로드 실패" << "\n";
		return hr;
	}
	*TextureResourceView = TextureRV;
	return hr;
}

HRESULT RenderingDevice::CreateWICCubeTextureFromFile(std::string& FilePath, void** TextureResourceView)
{
	if (!CanUseDevice()) return E_ABORT;
	HRESULT hr = S_OK;

	ID3D11Device* DevicePointer = Device.Get();
	ID3D11DeviceContext* DeviceContextPointer = DeviceContext.Get();
	ID3D11ShaderResourceView* TextureRV = nullptr;

	std::wstring TexturePath(FilePath.begin(), FilePath.end());

	size_t Maxsize = 0;
	D3D11_USAGE Usage = D3D11_USAGE_DEFAULT;
	unsigned int BindFlag = D3D11_BIND_SHADER_RESOURCE;	// 밉맵이 없고 압축 포맷이 아닌 경우에만 DirectXTK가 자동으로 RenderTarget/GenerateMips를 붙여줌
	unsigned int CpuAccessFlag = 0;
	unsigned int MiscFlag = D3D11_RESOURCE_MISC_TEXTURECUBE;


	hr = DirectX::CreateWICTextureFromFileEx(DevicePointer, DeviceContextPointer, TexturePath.c_str(),
		Maxsize, 								//Mip-map 텍스처 생성.
		Usage,
		BindFlag,
		CpuAccessFlag,
		MiscFlag,		//밉멥 생성 플래그.★
		WIC_LOADER_DEFAULT,
		nullptr, &TextureRV);

	if (FAILED(CheckDeviceResult(hr, "CreateWICCubeTextureFromFile")))
	{
		std::cout << FilePath << " 큐브맵 텍스처 로드 실패" << "\n";
		return hr;
	}

	*TextureResourceView = TextureRV;
	return hr;
}

HRESULT RenderingDevice::CreateDDSCubeTextureFromFile(std::string& FilePath, void** TextureResourceView)
{
	if (!CanUseDevice()) return E_ABORT;
	HRESULT hr = S_OK;

	ID3D11Device* DevicePointer = Device.Get();
	ID3D11DeviceContext* DeviceContextPointer = DeviceContext.Get();
	ID3D11ShaderResourceView* TextureRV = nullptr;

	std::wstring TexturePath(FilePath.begin(), FilePath.end());

	size_t Maxsize = 0;
	D3D11_USAGE Usage = D3D11_USAGE_DEFAULT;
	unsigned int BindFlag = D3D11_BIND_SHADER_RESOURCE;	// 밉맵이 없고 압축 포맷이 아닌 경우에만 DirectXTK가 자동으로 RenderTarget/GenerateMips를 붙여줌
	unsigned int CpuAccessFlag = 0;
	unsigned int MiscFlag = D3D11_RESOURCE_MISC_TEXTURECUBE;


	hr = DirectX::CreateDDSTextureFromFileEx(DevicePointer, DeviceContextPointer, TexturePath.c_str(),
												Maxsize, 								//Mip-map 텍스처 생성.
												Usage,
												BindFlag,
												CpuAccessFlag,
												MiscFlag,		//밉멥 생성 플래그.★
												DDS_LOADER_DEFAULT,
												nullptr, &TextureRV);

	if (FAILED(CheckDeviceResult(hr, "CreateDDSCubeTextureFromFile")))
	{
		std::cout << FilePath << " 큐브맵 텍스처 로드 실패" << "\n";
		return hr;
	}

	*TextureResourceView = TextureRV;
	return hr;
}

//Worker Thread 용 DDS Texture 생성 (Context 없음)
HRESULT RenderingDevice::CreateDDSTextureFromFileNoContext(const std::string& FilePath, bool bCubeMap, void** TextureResourceView)
{
	if (!CanUseDevice()) return E_ABORT;
	ID3D11ShaderResourceView* TextureRV = nullptr;

	const std::wstring TexturePath(FilePath.begin(), FilePath.end());
	const unsigned int MiscFlag = bCubeMap ? D3D11_RESOURCE_MISC_TEXTURECUBE : 0;

	//Context 를 받지 않는 오버로드 : 파일 읽기 + 헤더 해석 + CreateTexture2D / CreateShaderResourceView 만 수행
	const HRESULT hr = DirectX::CreateDDSTextureFromFileEx(Device.Get(), TexturePath.c_str(),
															0,
															D3D11_USAGE_DEFAULT,
															D3D11_BIND_SHADER_RESOURCE,
															0,
															MiscFlag,
															DDS_LOADER_DEFAULT,
															nullptr,
															&TextureRV);

	//Worker Thread 는 일반 실패를 Log 로 남기지 않고, Device 소실만 알림
	if (FAILED(hr))
	{
		if (IsDeviceLostResult(hr)) CheckDeviceResult(hr, "CreateDDSTextureFromFileNoContext");
		return hr;
	}

	*TextureResourceView = TextureRV;
	return hr;
}

//Textre 정보 획득
HRESULT RenderingDevice::GetTextureDesc(void* TextureResourceView, void** Desc)
{
	HRESULT hr = S_OK;

	ID3D11ShaderResourceView* TextureRV = static_cast<ID3D11ShaderResourceView*>(TextureResourceView);
	if (TextureRV == nullptr || Desc == nullptr) return E_INVALIDARG;

	//셰이더 리소스 뷰 정보 획득
	D3D11_SHADER_RESOURCE_VIEW_DESC ResourceDesc;
	TextureRV->GetDesc(&ResourceDesc);

	//텍스처 정보 획득 (GetResource 가 늘린 참조는 ComPtr 이 해제)
	ComPtr<ID3D11Resource> Res;
	TextureRV->GetResource(Res.GetAddressOf());

	ComPtr<ID3D11Texture2D> Tex;
	hr = Res.As(&Tex);
	if (SUCCEEDED(hr))
	{
		D3D11_TEXTURE2D_DESC* TextureDesc = new D3D11_TEXTURE2D_DESC();

		Tex->GetDesc(TextureDesc);

		*Desc = TextureDesc;
	}
	return hr;
}

HRESULT RenderingDevice::CheckTextureArrayData(UINT Texture2DArrayWidth, UINT Texture2DArrayHeight, std::vector<void*>* CheckTexture, std::vector<UINT>* TextureMiplevels, std::vector<void*>* TextureSources, UINT* MinMiplevels, void** OutBaseDesc, void** OutBaseSRVDesc)
{
	D3D11_TEXTURE2D_DESC BaseDesc = {};
	D3D11_SHADER_RESOURCE_VIEW_DESC BaseSRVDesc = {};

	UINT MinMipLevels = (std::numeric_limits<UINT>::max)();

	for (int i = 0; i < (*CheckTexture).size(); ++i)
	{
		ID3D11ShaderResourceView* SourceSRV = static_cast<ID3D11ShaderResourceView*>((*(CheckTexture))[i]);

		if (!SourceSRV) { std::cout << "[CheckTextureArrayData] : 유효하지 않은 SRV" << "\n"; return E_FAIL; }

		//GPU 리소스 획득
		ID3D11Resource* Resource;
		SourceSRV->GetResource(&Resource);

		//SRV에서 실제 리소스 획득
		//여기서 얻은 참조는 ComPtr 이 해제. TextureSources 에 담는 포인터는 원본 SRV 가 살아 있는 동안만 쓰는 비소유 참조
		ComPtr<ID3D11Texture2D> SourceTexture;

		HRESULT hr = Resource->QueryInterface(__uuidof(ID3D11Texture2D), reinterpret_cast<void**>(SourceTexture.GetAddressOf()));

		// GetResource()로 획득한 참조 해제
		Resource->Release();
		Resource = nullptr;

		if (FAILED(hr))
		{
			std::cout << "[CheckTextureArrayData] : Texture2D 리소스가 아님!" << "\n";
			return hr;
		}

		//Texture 정보 조회

		D3D11_TEXTURE2D_DESC Desc = {};
		SourceTexture->GetDesc(&Desc);

		D3D11_SHADER_RESOURCE_VIEW_DESC SRVDesc = {};
		SourceSRV->GetDesc(&SRVDesc);

		//MSAA 미지원
		if (Desc.SampleDesc.Count != 1)
		{
			std::cout << "[CheckTextureArrayData] : Texture Array는 NSAA 미지원" << "\n";
			return E_FAIL;
		}

		//단일 Texture 2D만 허용
		if (Desc.ArraySize != 1 || SRVDesc.ViewDimension != D3D11_SRV_DIMENSION_TEXTURE2D)
		{
			std::cout << "[CheckTextureArrayData] : Texture Array는 단일 Texture2D만 지원" << "\n";
			return E_FAIL;
		}

		//해상도 확인
		if (Desc.Width != Texture2DArrayWidth || Desc.Height != Texture2DArrayHeight)
		{
			std::cout << "[CheckTextureArrayData] : Texture가 TextureArray2D 해상도와 디릅니다!" << "\n";
			return E_FAIL;
		}

		//MipMap 검증
		if (Desc.MipLevels == 0)
		{
			std::cout << "[CheckTextureArrayData] : Texture가 정상적인 Texture가 아닙니다!" << "\n";
			return E_FAIL;
		}

		if (i == 0)
		{
			// 첫 번째 텍스처를 기준으로 설정
			BaseDesc = Desc;
			BaseSRVDesc = SRVDesc;
		}
		else
		{
			// 포맷 검증
			if (Desc.Format != BaseDesc.Format || SRVDesc.Format != BaseSRVDesc.Format)
			{
				std::cout << "[CheckTextureArrayData] : Texture끼리 Format이 다릅니다." << "\n";
				return E_FAIL;
			}
		}

		//최소 MipLevels 계산
		MinMipLevels = (std::min)(MinMipLevels, Desc.MipLevels);
		TextureMiplevels->push_back(Desc.MipLevels);
		TextureSources->push_back(SourceTexture.Get());
	}

	D3D11_TEXTURE2D_DESC* BucketBaseDesc = new D3D11_TEXTURE2D_DESC();
	D3D11_SHADER_RESOURCE_VIEW_DESC* BucketBaseSRVDesc = new D3D11_SHADER_RESOURCE_VIEW_DESC();

	(*BucketBaseDesc) = BaseDesc;
	(*BucketBaseSRVDesc) = BaseSRVDesc;

	(*OutBaseDesc) = BucketBaseDesc;
	(*OutBaseSRVDesc) = BucketBaseSRVDesc;
	*(MinMiplevels) = MinMipLevels;

	return S_OK;
}

HRESULT RenderingDevice::CreateTextureArray2D(UINT Width, UINT Height, UINT ArraySize, std::vector<void*>* TextureSources, std::vector<UINT>* SourceMipLevels, void* BaseDesc, void* BaseSRVDesc, UINT MinMiplevels, void** Texture2DArraySRV)
{
	D3D11_TEXTURE2D_DESC* InBaseDesc = static_cast<D3D11_TEXTURE2D_DESC*>(BaseDesc);
	D3D11_SHADER_RESOURCE_VIEW_DESC* InBaseSRVDesc = static_cast<D3D11_SHADER_RESOURCE_VIEW_DESC*>(BaseSRVDesc);

	if (!CanUseDevice()) return E_ABORT;
	if (InBaseDesc == nullptr || InBaseSRVDesc == nullptr) return E_INVALIDARG;

	ComPtr<ID3D11Texture2D> NewTexture;		//SRV 가 Texture 를 참조하므로 함수를 벗어날 때 이 참조는 해제
	ID3D11ShaderResourceView* NewSRV = nullptr;

	D3D11_TEXTURE2D_DESC ArrayDesc = {};

	ArrayDesc.Width = Width;
	ArrayDesc.Height = Height;

	// 최소 공통 MipLevels 사용
	ArrayDesc.MipLevels = MinMiplevels;

	ArrayDesc.ArraySize = ArraySize;
	ArrayDesc.Format = InBaseDesc->Format;

	ArrayDesc.SampleDesc.Count = 1;
	ArrayDesc.SampleDesc.Quality = 0;

	ArrayDesc.Usage = D3D11_USAGE_DEFAULT;
	ArrayDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
	ArrayDesc.CPUAccessFlags = 0;
	ArrayDesc.MiscFlags = 0;

	HRESULT hr = CheckDeviceResult(Device->CreateTexture2D(&ArrayDesc, nullptr, NewTexture.GetAddressOf()), "CreateTextureArray2D (Texture2D)");

	if (FAILED(hr))
	{
		std::cout << "[CreateTextureArray2D] : Texture2D 만들기 실패!" << "\n";
		return hr;
	}

	// 각 Slice의 공통 MipLevels 복사
	for (UINT Slice = 0; Slice < ArraySize; ++Slice)
	{
		for (UINT Mip = 0; Mip < MinMiplevels; ++Mip)
		{
			// 대상 Texture2DArray의 서브리소스
			UINT DestSubresource = D3D11CalcSubresource(
				Mip,
				Slice,
				ArrayDesc.MipLevels
			);

			// 원본 Texture2D의 서브리소스
			UINT SrcSubresource = D3D11CalcSubresource(
				Mip,
				0,
				(*SourceMipLevels)[Slice]
			);

			DeviceContext->CopySubresourceRegion(
				NewTexture.Get(),
				DestSubresource,
				0, 0, 0,
				static_cast<ID3D11Resource*>((*TextureSources)[Slice]),
				SrcSubresource,
				nullptr
			);
		}
	}

	//Texture2DArray SRV 생성
	D3D11_SHADER_RESOURCE_VIEW_DESC ViewDesc = {};

	ViewDesc.Format = InBaseSRVDesc->Format;

	ViewDesc.ViewDimension =
		D3D11_SRV_DIMENSION_TEXTURE2DARRAY;

	ViewDesc.Texture2DArray.MostDetailedMip = 0;

	// 최소 MipLevels만 노출
	ViewDesc.Texture2DArray.MipLevels = MinMiplevels;

	ViewDesc.Texture2DArray.FirstArraySlice = 0;
	ViewDesc.Texture2DArray.ArraySize = ArraySize;

	hr = CheckDeviceResult(Device->CreateShaderResourceView(NewTexture.Get(), &ViewDesc, &NewSRV), "CreateTextureArray2D (SRV)");

	if (FAILED(hr))
	{
		std::cout << "[CreateTextureArray2D] : SRV 만들기 실패!" << "\n";
		return hr;
	}

	(*Texture2DArraySRV) = NewSRV;

	return S_OK;
}

HRESULT RenderingDevice::PSSetShaderResources(UINT Slot, UINT NumViews, void* ShaderResourceView)
{
	if (!CanUseDevice()) return E_ABORT;
	ID3D11ShaderResourceView* pShaderResourceView = static_cast<ID3D11ShaderResourceView*>(ShaderResourceView);
	ID3D11ShaderResourceView* const* ppShaderResourceView = &pShaderResourceView;
	DeviceContext->PSSetShaderResources(Slot, NumViews, ppShaderResourceView);
	return S_OK;
}

HRESULT RenderingDevice::VSSetShaderResources(UINT Slot, UINT NumViews, void* ShaderResourceView)
{
	if (!CanUseDevice()) return E_ABORT;
	ID3D11ShaderResourceView* pShaderResourceView = static_cast<ID3D11ShaderResourceView*>(ShaderResourceView);
	ID3D11ShaderResourceView* const* ppShaderResourceView = &pShaderResourceView;
	DeviceContext->VSSetShaderResources(Slot, NumViews, ppShaderResourceView);
	return S_OK;
}

HRESULT RenderingDevice::GSSetShaderResources(UINT Slot, UINT NumViews, void* ShaderResourceView)
{
	if (!CanUseDevice()) return E_ABORT;
	ID3D11ShaderResourceView* pShaderResourceView = static_cast<ID3D11ShaderResourceView*>(ShaderResourceView);
	ID3D11ShaderResourceView* const* ppShaderResourceView = &pShaderResourceView;
	DeviceContext->GSSetShaderResources(Slot, NumViews, ppShaderResourceView);
	return S_OK;
}

HRESULT RenderingDevice::DrawInstanced(UINT VertexCountPerInstance, UINT InstanceCount, UINT StartVertexLocation, UINT StartInstanceLocation)
{
	if (!CanUseDevice()) return E_ABORT;
	DeviceContext->DrawInstanced(VertexCountPerInstance, InstanceCount, StartVertexLocation, StartInstanceLocation);
	++DrawCallCount;
	++DrawCallCountByRenderPass[CurrentRenderPassName];
	return S_OK;
}

HRESULT RenderingDevice::DrawIndexedInstanced(UINT IndexCountPerInstance, UINT InstanceCount, UINT StartIndexLocation, INT BaseVertexLocation, UINT StartInstanceLocation)
{
	if (!CanUseDevice()) return E_ABORT;
	DeviceContext->DrawIndexedInstanced(IndexCountPerInstance, InstanceCount, StartIndexLocation, BaseVertexLocation, StartInstanceLocation);
	++DrawCallCount;
	++DrawCallCountByRenderPass[CurrentRenderPassName];
	return S_OK;
}



//RenderTargetView, Depth 관련 객체 해제
void RenderingDevice::ResetRTVandDepthObj()
{
	BackBufferRenderTargetView.Reset();
}


//SwapChainBuffer 크기 재설정
HRESULT RenderingDevice::ResizeSwapChainBuffer(int Width, int Height)
{
	//마지막으로 요청받은 크기 (Device 복구 때도 사용)
	SwapChainWidth = Width;
	SwapChainHeight = Height;

	if (!CanUseDevice() || SwapChain == nullptr) return E_ABORT;

	return CheckDeviceResult(SwapChain->ResizeBuffers(0, Width, Height, DXGI_FORMAT_UNKNOWN, 0), "IDXGISwapChain::ResizeBuffers");
}

void RenderingDevice::DisplayModeSize(int Width, int Height)
{
	DisplayMode.Width = Width;
	DisplayMode.Height = Height;
}