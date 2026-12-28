#include "FPAssetManager.h"
#include "Renderers/FPEngineMaterial.h"
#include <algorithm>
#include <iostream>
#include <filesystem>
#include <set>
#include <fstream>
#include <cstdint>
#include <cstring>
#include <chrono>
#include <algorithm>
#include <cctype>
#include "Utility/FPPathManager.h"
#include "FPGameInstance.h"
#include "FPGameProjectSetting.h"
#include "FPMaterial.h"
#include "FPOceanMaterial.h"
#include "FPMaterialInterface.h"
#include "FPStaticMesh.h"
#include "Renderers/RenderingDevice.h"
#include "Shader/ShaderFactory.h"
#include "FPAudioSystem.h"
#include "Libraries/FMOD/inc/fmod.hpp"
#include "Libraries/FMOD/inc/fmod_errors.h"

#include "../ForestPearlEngine/Utility/FPSystemTimer.h"


namespace
{
	//void*로 보관 중인 D3D COM 객체(Buffer / View / Texture / State / Shader / Blob)를 해제하고 nullptr로 만듦
	//AssetManager는 GPU 객체를 모두 void*로 보관하는데, 전부 IUnknown 단일 상속 체인이라 IUnknown*로 Release 할 수 있음
	void ReleaseVoidCOM(void*& Object)
	{
		if (Object != nullptr)
		{
			static_cast<IUnknown*>(Object)->Release();
			Object = nullptr;
		}
	}

	//묶음 Resource 해제 : View 를 먼저, Resource 를 나중에. 일부만 만들어진 상태에서도 안전
	void ReleaseRenderTargetResource(FPRenderTargetData& Data)
	{
		ReleaseVoidCOM(Data.ShaderResourceView);
		ReleaseVoidCOM(Data.RenderTargetView);
		ReleaseVoidCOM(Data.ResolveTexture);
		ReleaseVoidCOM(Data.Texture);
	}

	void ReleaseMipChainResource(FPMipChainRenderTargetData& Data)
	{
		ReleaseVoidCOM(Data.ShaderResourceView);
		for (void*& MipRenderTargetView : Data.MipRenderTargetViews) ReleaseVoidCOM(MipRenderTargetView);
		ReleaseVoidCOM(Data.Texture);
	}

	void ReleaseDepthStencilResource(FPDepthStencilData& Data)
	{
		ReleaseVoidCOM(Data.ShaderResourceView);
		ReleaseVoidCOM(Data.StencilShaderResourceView);
		ReleaseVoidCOM(Data.DepthStencilView);
		ReleaseVoidCOM(Data.ReadOnlyDepthStencilView);
		ReleaseVoidCOM(Data.Texture);
	}

	void ReleaseDepthStencilArrayResource(FPDepthStencilArrayData& Data)
	{
		ReleaseVoidCOM(Data.ShaderResourceView);
		ReleaseVoidCOM(Data.StencilShaderResourceView);
		ReleaseVoidCOM(Data.ArrayDepthStencilView);
		for (void*& DSView : Data.DepthStencilView) ReleaseVoidCOM(DSView);
		ReleaseVoidCOM(Data.Texture);
	}
}

namespace
{
	//DDS 헤더만 읽어, 기존 FromFile 이 Mip 자동 생성(Immediate Context 의 GenerateMips)을 쓰게 되는지 판별 (Texture Worker 용)
	//  Mip 이 1개뿐이고 BC 압축이 아닌 DDS 는 Context 가 필요 -> Worker 가 만들면 안 되므로 Main Thread 가 처리
	//  false 를 돌려주면 헤더를 읽지 못한 것 (이 경우도 안전하게 Main Thread 가 처리하도록 bOutNeedsContext = true)
	uint32_t ReadU32(const uint8_t* Data, size_t Offset)
	{
		uint32_t Value = 0;
		memcpy(&Value, Data + Offset, sizeof(Value));
		return Value;
	}

	constexpr uint32_t MakeFourCC(char A, char B, char C, char D)
	{
		return static_cast<uint32_t>(static_cast<uint8_t>(A)) | (static_cast<uint32_t>(static_cast<uint8_t>(B)) << 8) | (static_cast<uint32_t>(static_cast<uint8_t>(C)) << 16) | (static_cast<uint32_t>(static_cast<uint8_t>(D)) << 24);
	}

	//BC 압축 FourCC (DDS 가 BC 로 압축되어 있으면 DirectXTK 는 Mip 을 자동 생성하지 않음)
	bool IsBlockCompressedFourCC(uint32_t FourCC)
	{
		return FourCC == MakeFourCC('D', 'X', 'T', '1') || FourCC == MakeFourCC('D', 'X', 'T', '2') || FourCC == MakeFourCC('D', 'X', 'T', '3')
			|| FourCC == MakeFourCC('D', 'X', 'T', '4') || FourCC == MakeFourCC('D', 'X', 'T', '5')
			|| FourCC == MakeFourCC('B', 'C', '4', 'U') || FourCC == MakeFourCC('B', 'C', '4', 'S')
			|| FourCC == MakeFourCC('B', 'C', '5', 'U') || FourCC == MakeFourCC('B', 'C', '5', 'S')
			|| FourCC == MakeFourCC('A', 'T', 'I', '1') || FourCC == MakeFourCC('A', 'T', 'I', '2');
	}

	//DXGI_FORMAT 중 BC1 ~ BC7 (70 ~ 84, 94 ~ 99)
	bool IsBlockCompressedDxgi(uint32_t Format)
	{
		return (Format >= 70 && Format <= 84) || (Format >= 94 && Format <= 99);
	}

bool DdsNeedsImmediateContext(const std::string& FilePath, bool& bOutNeedsContext, std::string& OutError)
{
	bOutNeedsContext = true;

	std::ifstream File(std::filesystem::path(FilePath), std::ios::binary);
	if (!File.is_open())
	{
		OutError = "파일을 열 수 없습니다 : " + FilePath;
		return false;
	}

	uint8_t Header[148] = {};
	File.read(reinterpret_cast<char*>(Header), sizeof(Header));
	const std::streamsize Read = File.gcount();

	//'DDS ' + DDS_HEADER(124) = 128 Byte, DX10 확장 헤더가 있으면 20 Byte 더
	if (Read < 128 || ReadU32(Header, 0) != MakeFourCC('D', 'D', 'S', ' '))
	{
		OutError = "DDS 헤더가 올바르지 않습니다 : " + FilePath;
		return false;
	}

	const uint32_t Height = ReadU32(Header, 12);
	const uint32_t Width = ReadU32(Header, 16);
	const uint32_t MipCount = ReadU32(Header, 28);
	const uint32_t PixelFormatFlags = ReadU32(Header, 80);
	const uint32_t FourCC = ReadU32(Header, 84);

	bool bCompressed = false;
	constexpr uint32_t DDPF_FOURCC = 0x4;

	if (PixelFormatFlags & DDPF_FOURCC)
	{
		if (FourCC == MakeFourCC('D', 'X', '1', '0'))
		{
			if (Read < 148) { OutError = "DX10 DDS 헤더가 잘렸습니다 : " + FilePath; return false; }
			bCompressed = IsBlockCompressedDxgi(ReadU32(Header, 128));
		}
		else
		{
			bCompressed = IsBlockCompressedFourCC(FourCC);
		}
	}

	//Mip 이 1개뿐 (0 도 1개로 취급) 이고 BC 압축이 아니며 1x1 보다 큰 DDS 는 DirectXTK 가 Context 로 Mip 을 자동 생성함
	const bool bNoMips = (MipCount <= 1) && (Width > 1 || Height > 1);
	bOutNeedsContext = bNoMips && !bCompressed;
	return true;
}
}

////////////////////////////
//
// Buffer Maker
//
void* FPAssetManager::MakePositionVertexBuffer(std::vector<struct POSITION_VERTEX>& Mesh)
{
	if (Mesh.size() == 0) return nullptr;
	void* Buffer = nullptr;
	RenderingDevice::GetRenderingDevice().CreateVertexBuffer(Mesh.data(), static_cast<UINT>(Mesh.size()), sizeof(POSITION_VERTEX), &Buffer);
	return Buffer;
}

void* FPAssetManager::MakeColorVertexBuffer(std::vector<struct COLOR_VERTEX>& Mesh)
{
	if (Mesh.size() == 0) return nullptr;
	void* Buffer = nullptr;
	RenderingDevice::GetRenderingDevice().CreateVertexBuffer(Mesh.data(), static_cast<UINT>(Mesh.size()), sizeof(COLOR_VERTEX), &Buffer);
	return Buffer;
}

void* FPAssetManager::MakeNormalVertexBuffer(std::vector<struct NORMAL_VERTEX>& Mesh)
{
	if (Mesh.size() == 0) return nullptr;
	void* Buffer = nullptr;
	RenderingDevice::GetRenderingDevice().CreateVertexBuffer(Mesh.data(), static_cast<UINT>(Mesh.size()), sizeof(NORMAL_VERTEX), &Buffer);
	return Buffer;
}

void* FPAssetManager::MakeUVVertexBuffer(std::vector<struct UV_VERTEX>& Mesh)
{
	if (Mesh.size() == 0) return nullptr;
	void* Buffer = nullptr;
	RenderingDevice::GetRenderingDevice().CreateVertexBuffer(Mesh.data(), static_cast<UINT>(Mesh.size()), sizeof(UV_VERTEX), &Buffer);
	return Buffer;
}

void* FPAssetManager::MakeIndex16BitBuffer(std::vector<struct INDEX_16BIT>& Mesh)
{
	if (Mesh.size() == 0) return nullptr;
	void* Buffer = nullptr;
	RenderingDevice::GetRenderingDevice().CreateIndexBuffer(Mesh.data(), static_cast<UINT>(Mesh.size()), sizeof(INDEX_16BIT), &Buffer);
	return Buffer;
}

void* FPAssetManager::MakeIndex32BitBuffer(std::vector<struct INDEX_32BIT>& Mesh)
{
	if (Mesh.size() == 0) return nullptr;
	void* Buffer = nullptr;
	RenderingDevice::GetRenderingDevice().CreateIndexBuffer(Mesh.data(), static_cast<UINT>(Mesh.size()), sizeof(INDEX_32BIT), &Buffer);
	return Buffer;
}

void* FPAssetManager::MakeTangentVertexBuffer(std::vector<struct TANGENT_VERTEX>& Mesh)
{
	if (Mesh.size() == 0) return nullptr;
	void* Buffer = nullptr;
	RenderingDevice::GetRenderingDevice().CreateVertexBuffer(Mesh.data(), static_cast<UINT>(Mesh.size()), sizeof(TANGENT_VERTEX), &Buffer);
	return Buffer;
}

//통합 Mesh Buffer 제작
bool FPAssetManager::MakeMeshBuffer(FPMeshData& MeshData)
{
	void* PositionVB = MakePositionVertexBuffer(MeshData.Position_Vertices);
	void* ColorVB = MakeColorVertexBuffer(MeshData.Color_Vertices);
	void* NormalVB = MakeNormalVertexBuffer(MeshData.Normal_Vertices);
	void* UVVB = MakeUVVertexBuffer(MeshData.UV_Vertices);
	void* Index32B = MakeIndex32BitBuffer(MeshData.Index);
	void* TangentVB = MakeTangentVertexBuffer(MeshData.Tangent_Vertices);

	//VB · IB 는 한 묶음 : 데이터가 있는 Stream 이 하나라도 실패하면 모두 해제하고 등록하지 않음
	const bool bSuccess = (MeshData.Position_Vertices.empty() || PositionVB != nullptr)
		&& (MeshData.Color_Vertices.empty() || ColorVB != nullptr)
		&& (MeshData.Normal_Vertices.empty() || NormalVB != nullptr)
		&& (MeshData.UV_Vertices.empty() || UVVB != nullptr)
		&& (MeshData.Index.empty() || Index32B != nullptr)
		&& (MeshData.Tangent_Vertices.empty() || TangentVB != nullptr);

	if (!bSuccess)
	{
		for (void** Buffer : { &PositionVB, &ColorVB, &NormalVB, &UVVB, &Index32B, &TangentVB }) ReleaseVoidCOM(*Buffer);
		std::cout << "[FPAssetManager] Mesh Buffer 생성 실패 : " << MeshData.NodeName << "\n";
		return false;
	}

	//같은 이름을 다시 만드는 경우, 새 버퍼가 모두 만들어졌으므로 이전 버퍼를 해제
	auto ReleaseOldVertex = [&](std::unordered_map<std::string, FPVertexBufferData>& Map)
	{
		auto Iter = Map.find(MeshData.NodeName);
		if (Iter != Map.end()) ReleaseVoidCOM(Iter->second.VertexBuffer);
	};
	ReleaseOldVertex(MeshPositionVertexBuffer);
	ReleaseOldVertex(MeshColorVertexBuffer);
	ReleaseOldVertex(MeshNormalVertexBuffer);
	ReleaseOldVertex(MeshUVVertexBuffer);
	ReleaseOldVertex(MeshTangentVertexBuffer);
	auto OldIndex = MeshIndexBuffer.find(MeshData.NodeName);
	if (OldIndex != MeshIndexBuffer.end()) ReleaseVoidCOM(OldIndex->second.IndexBuffer);

	//버퍼 생성 후 Map에 정보 등록 
	AddPositionVertexBuffer(MeshData.NodeName, PositionVB, static_cast<unsigned long>(MeshData.Position_Vertices.size() * sizeof(POSITION_VERTEX)), static_cast<unsigned long>(MeshData.Position_Vertices.size()), sizeof(POSITION_VERTEX), 0);
	AddColorVertexBuffer(MeshData.NodeName, ColorVB, static_cast<unsigned long>(MeshData.Color_Vertices.size() * sizeof(COLOR_VERTEX)), static_cast<unsigned long>(MeshData.Color_Vertices.size()), sizeof(COLOR_VERTEX), 0);
	AddNormalVertexBuffer(MeshData.NodeName, NormalVB, static_cast<unsigned long>(MeshData.Normal_Vertices.size() * sizeof(NORMAL_VERTEX)), static_cast<unsigned long>(MeshData.Normal_Vertices.size()), sizeof(NORMAL_VERTEX), 0);
	AddUVVertexBuffer(MeshData.NodeName, UVVB, static_cast<unsigned long>(MeshData.UV_Vertices.size() * sizeof(UV_VERTEX)), static_cast<unsigned long>(MeshData.UV_Vertices.size()), sizeof(UV_VERTEX), 0);
	AddIndexBuffer(MeshData.NodeName, Index32B, static_cast<unsigned long>(MeshData.Index.size() * sizeof(INDEX_32BIT)), static_cast<unsigned long>(MeshData.Index.size() * 3), static_cast<unsigned long>(MeshData.Index.size()), sizeof(INDEX_32BIT), 0);
	AddTangentVertexBuffer(MeshData.NodeName, TangentVB, static_cast<unsigned long>(MeshData.Tangent_Vertices.size() * sizeof(TANGENT_VERTEX)), static_cast<unsigned long>(MeshData.Tangent_Vertices.size()), sizeof(TANGENT_VERTEX), 0);
	return true;
}

//Reflection 으로 얻은 StructuredBuffer 에 Engine 정의 또는 Shader Asset JSON(InstanceBuffers)의 Layout 을 합치고 검증
//- Engine StructuredBuffer(MeshMVPBuffer · ShadowWorldBuffer · PBR/PixelLight MaterialBuffer)는 이름 · Slot · Stride 가 Engine 정의와 같아야 함
//- 사용자 정의 StructuredBuffer 는 Engine 예약 Slot(t118 ~ t127)을 쓸 수 없고, JSON 의 Stride 와 Shader 의 Stride 가 같아야 하며 Member 가 Element 범위 안에 있어야 함
static void FinalizeShaderResourceLayout(const std::string& ShaderName, FPShaderType Stage, FPShaderResourceLayout& Layout, const std::vector<FPStructuredBufferLayout>& Defs)
{
	std::vector<std::string> UsedDefs;

	for (std::shared_ptr<const FPStructuredBufferLayout>& Reflected : Layout.StructuredBuffers)
	{
		std::shared_ptr<FPStructuredBufferLayout> Buffer = std::make_shared<FPStructuredBufferLayout>(*Reflected);

		const bool bEngineName = (Buffer->Name == FPEngineMaterial::MeshMVPBufferName || Buffer->Name == FPEngineMaterial::ShadowWorldBufferName
			|| Buffer->Name == FPEngineMaterial::DecalDataBufferName || Buffer->Name == FPEngineMaterial::PBRMaterialBufferName || Buffer->Name == FPEngineMaterial::PixelLightMaterialBufferName);

		if (bEngineName)
		{
			if (!FPEngineMaterial::IsEngineStructuredBuffer(Buffer->Name, Buffer->Slot, Buffer->StructureByteStride))
			{
				std::cout << "[Shader Layout] Engine StructuredBuffer 정의와 다름 : " << ShaderName << "." << Buffer->Name << " (Slot " << Buffer->Slot << ", Stride " << Buffer->StructureByteStride << ")\n";
			}
			else
			{
				Buffer->bEngineResource = true;
				if (Buffer->Name == FPEngineMaterial::PBRMaterialBufferName) { const FPStructuredBufferLayout& Src = *FPEngineMaterial::GetPBRMaterialLayout(); Buffer->Members = Src.Members; Buffer->Aliases = Src.Aliases; Buffer->bHasMemberLayout = true; }
				if (Buffer->Name == FPEngineMaterial::PixelLightMaterialBufferName) { const FPStructuredBufferLayout& Src = *FPEngineMaterial::GetPixelLightMaterialLayout(); Buffer->Members = Src.Members; Buffer->Aliases = Src.Aliases; Buffer->bHasMemberLayout = true; }
			}
		}
		else
		{
			if (Buffer->Slot >= 118 && Buffer->Slot <= 127)
			{
				std::cout << "[Shader Layout] 사용자 정의 StructuredBuffer 가 Engine 예약 Slot(t118 ~ t127)을 사용함 : " << ShaderName << "." << Buffer->Name << " (t" << Buffer->Slot << ")\n";
			}

			for (const FPStructuredBufferLayout& Def : Defs)
			{
				if (Def.Name != Buffer->Name) continue;

				UsedDefs.push_back(Def.Name);

				if (Def.StructureByteStride != Buffer->StructureByteStride)
				{
					std::cout << "[Shader Layout] StructureByteStride 불일치 : " << ShaderName << "." << Buffer->Name << " (JSON " << Def.StructureByteStride << " / Shader " << Buffer->StructureByteStride << ")\n";
					break;
				}

				bool bValid = true;
				for (const FPStructuredBufferMember& Member : Def.Members)
				{
					if (Member.Offset + Member.Size > Def.StructureByteStride)
					{
						std::cout << "[Shader Layout] Member 가 Element 범위를 벗어남 : " << ShaderName << "." << Buffer->Name << "." << Member.Name << "\n";
						bValid = false;
					}
				}
				if (!bValid) break;

				Buffer->Members = Def.Members;
				Buffer->Aliases = Def.Aliases;
				Buffer->bHasMemberLayout = true;
				break;
			}
		}

		Reflected = Buffer;
	}

	for (const FPStructuredBufferLayout& Def : Defs)
	{
		if (std::find(UsedDefs.begin(), UsedDefs.end(), Def.Name) == UsedDefs.end())
		{
			std::cout << "[Shader Layout] JSON 에 등록된 InstanceBuffer 가 이 Shader 에서 사용되지 않음(최적화로 제거됐거나 이름이 다름) : " << ShaderName << "." << Def.Name << "\n";
		}
	}
}

//Vertex Shader 제작
bool FPAssetManager::MakeVertexShader(FPVertexShaderData& VertexShaderData)
{
	//설명 데이터 없이 조회만으로 생긴 빈 항목은 만들 것이 없음 (오류가 아님)
	if (VertexShaderData.Name.empty()) return true;

	std::wstring FilePath = FPPathManager::Get().StringToWString((FPPathManager::Get().GetAssetShaderPath(VertexShaderData.Path)));
	if (VertexShaderData.Owner == AssetOwner::Engine) FilePath = FPPathManager::Get().StringToWString((FPPathManager::Get().GetEngineAssetShaderPath(VertexShaderData.Path)));

	void* VertexShader = nullptr;
	void* VSCode = nullptr;
	void* VBLayout = nullptr;
	HRESULT hr = E_INVALIDARG;		//알 수 없는 InputLayout 이름

	if (VertexShaderData.InputLayout == "Default")
	{
		hr = ShaderFactory::GetShaderFactory().VertexShaderLoad(FilePath.c_str(), &VertexShader, &VSCode, &VBLayout);
	}

	if (VertexShaderData.InputLayout == "NormalDebug")
	{
		hr = ShaderFactory::GetShaderFactory().NormalVertexShaderLoad(FilePath.c_str(), &VertexShader, &VSCode, &VBLayout);
	}

	//Cascade Shadow Map Layered Rendering 전용 (Position Vertex Buffer만 사용)
	if (VertexShaderData.InputLayout == "ShadowPosition")
	{
		hr = ShaderFactory::GetShaderFactory().ShadowVertexShaderLoad(FilePath.c_str(), &VertexShader, &VSCode, &VBLayout);
	}

	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	//Shader · Bytecode · InputLayout 은 한 묶음 (실패하면 ShaderFactory 가 아무것도 돌려주지 않음)
	if (FAILED(hr))
	{
		std::cout << "[FPAssetManager] Vertex Shader 생성 실패 : " << VertexShaderData.Name << "\n";
		return false;
	}

	auto OldShader = AssetManager->VertexShaderData.find(VertexShaderData.Name);
	if (OldShader != AssetManager->VertexShaderData.end())
	{
		ReleaseVoidCOM(std::get<0>(OldShader->second));
		ReleaseVoidCOM(std::get<1>(OldShader->second));
		ReleaseVoidCOM(std::get<2>(OldShader->second));
	}

	AssetManager->AddVertexShader(VertexShaderData.Name, VertexShader, VSCode, VBLayout);

	//Shader Resource Layout 은 Shader Asset 이 한 번만 분석해 보관 (같은 Shader 를 쓰는 Material 이 공유)
	if (RenderingDevice::GetRenderingDevice().ReflectShaderResources(VSCode, FPShaderType::VS, VertexShaderData.ResourceLayout))
	{
		FinalizeShaderResourceLayout(VertexShaderData.Name, FPShaderType::VS, VertexShaderData.ResourceLayout, VertexShaderData.InstanceBufferDefs);
	}
	return true;
}

//Pixel Shader 제작
bool FPAssetManager::MakePixelShader(FPPixelShaderData& PixelShaderData)
{
	//설명 데이터 없이 조회만으로 생긴 빈 항목은 만들 것이 없음 (오류가 아님)
	if (PixelShaderData.Name.empty()) return true;

	std::wstring FilePath = FPPathManager::Get().StringToWString((FPPathManager::Get().GetAssetShaderPath(PixelShaderData.Path)));
	if (PixelShaderData.Owner == AssetOwner::Engine) FilePath = FPPathManager::Get().StringToWString((FPPathManager::Get().GetEngineAssetShaderPath(PixelShaderData.Path)));

	void* PixelShader = nullptr;
	void* PSCode = nullptr;

	const HRESULT hr = ShaderFactory::GetShaderFactory().PixelShaderLoad(FilePath.c_str(), &PixelShader, &PSCode);

	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	if (FAILED(hr))
	{
		std::cout << "[FPAssetManager] Pixel Shader 생성 실패 : " << PixelShaderData.Name << "\n";
		return false;
	}

	auto OldShader = AssetManager->PixelShaderData.find(PixelShaderData.Name);
	if (OldShader != AssetManager->PixelShaderData.end())
	{
		ReleaseVoidCOM(OldShader->second.first);
		ReleaseVoidCOM(OldShader->second.second);
	}

	AssetManager->AddPixelShader(PixelShaderData.Name, PixelShader, PSCode);

	if (RenderingDevice::GetRenderingDevice().ReflectShaderResources(PSCode, FPShaderType::PS, PixelShaderData.ResourceLayout))
	{
		FinalizeShaderResourceLayout(PixelShaderData.Name, FPShaderType::PS, PixelShaderData.ResourceLayout, PixelShaderData.InstanceBufferDefs);
	}
	return true;
}

//Geometry Shader 제작 (Visual Studio에서 미리 컴파일된 목적 파일을 로드. Cascade Count별 Variant는 Name으로 구분된 별도 Asset)
bool FPAssetManager::MakeGeometryShader(FPGeometryShaderInfo& GeometryShaderInfo)
{
	//설명 데이터 없이 조회만으로 생긴 빈 항목은 만들 것이 없음 (오류가 아님)
	if (GeometryShaderInfo.Name.empty()) return true;

	std::wstring FilePath = FPPathManager::Get().StringToWString((FPPathManager::Get().GetAssetShaderPath(GeometryShaderInfo.Path)));
	if (GeometryShaderInfo.Owner == AssetOwner::Engine) FilePath = FPPathManager::Get().StringToWString((FPPathManager::Get().GetEngineAssetShaderPath(GeometryShaderInfo.Path)));

	void* GeometryShader = nullptr;
	void* GSCode = nullptr;

	const HRESULT hr = ShaderFactory::GetShaderFactory().GeometryShaderLoad(FilePath.c_str(), &GeometryShader, &GSCode);

	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	if (FAILED(hr))
	{
		std::cout << "[FPAssetManager] Geometry Shader 생성 실패 : " << GeometryShaderInfo.Name << "\n";
		return false;
	}

	auto OldShader = AssetManager->GeometryShaderData.find(GeometryShaderInfo.Name);
	if (OldShader != AssetManager->GeometryShaderData.end())
	{
		ReleaseVoidCOM(OldShader->second.first);
		ReleaseVoidCOM(OldShader->second.second);
	}

	AssetManager->AddGeometryShader(GeometryShaderInfo.Name, GeometryShader, GSCode);
	return true;
}

////////////////////////////
//
// Asset Create 작업 (GPU Resource 생성)
//
// AllAssetDataCreate 가 한 번에 하던 생성을 "작업 목록 만들기 + 작업 하나 실행" 으로 나눈 것.
// 비동기 Loading 은 작업을 프레임마다 제한된 시간만큼 실행하고, 동기 방식은 전부 실행함.
//
std::string FPAssetManager::MakeAssetCreateKey(FPAssetCreateKind Kind, const std::string& Name)
{
	std::string Key = std::to_string(static_cast<int>(Kind));
	Key.push_back(':');
	Key.append(Name);
	return Key;
}

const char* FPAssetManager::GetAssetCreateKindName(FPAssetCreateKind Kind)
{
	switch (Kind)
	{
	case FPAssetCreateKind::BuiltInMesh:			return "BuiltInMesh";
	case FPAssetCreateKind::BuiltInVertexShader:	return "BuiltInVertexShader";
	case FPAssetCreateKind::BuiltInPixelShader:		return "BuiltInPixelShader";
	case FPAssetCreateKind::BuiltInRenderTarget:	return "BuiltInRenderTarget";
	case FPAssetCreateKind::BuiltInDepthStencil:	return "BuiltInDepthStencil";
	case FPAssetCreateKind::Texture:				return "Texture";
	case FPAssetCreateKind::TextureArray:			return "TextureArray";
	case FPAssetCreateKind::RenderTarget:			return "RenderTarget";
	case FPAssetCreateKind::DepthStencil:			return "DepthStencil";
	case FPAssetCreateKind::DepthStencilArray:		return "DepthStencilArray";
	case FPAssetCreateKind::DepthStencilState:		return "DepthStencilState";
	case FPAssetCreateKind::BlendState:				return "BlendState";
	case FPAssetCreateKind::RasterizerState:		return "RasterizerState";
	case FPAssetCreateKind::SamplerState:			return "SamplerState";
	case FPAssetCreateKind::StaticMeshFbx:			return "StaticMeshFbx";
	case FPAssetCreateKind::MeshBuffer:				return "MeshBuffer";
	case FPAssetCreateKind::OceanMeshBuffer:		return "OceanMeshBuffer";
	case FPAssetCreateKind::VertexShader:			return "VertexShader";
	case FPAssetCreateKind::PixelShader:			return "PixelShader";
	case FPAssetCreateKind::GeometryShader:			return "GeometryShader";
	case FPAssetCreateKind::Sound:					return "Sound";
	case FPAssetCreateKind::Font:					return "Font";
	default:										return "Unknown";
	}
}

void FPAssetManager::CollectAssetCreateJobs(std::vector<FPAssetCreateJob>& OutJobs, FPAssetCreateJobFilter Filter, bool bIncludeStaticMeshFbx, bool bIncludeMeshBuffers, unsigned int ExcludeKindMask) const
{
	//Filter 에 따라 작업을 목록에 넣을지 결정 (이미 만든 Asset 인지는 CreatedAssetKeys 로 판단)
	auto Add = [&](FPAssetCreateKind Kind, const std::string& Name)
	{
		if (ExcludeKindMask & AssetCreateKindBit(Kind)) return;

		if (Filter != FPAssetCreateJobFilter::All)
		{
			//Device 소실 전에 만들었던 Asset 도 "만든 것" 으로 취급
			const std::string Key = MakeAssetCreateKey(Kind, Name);
			const bool bCreated = CreatedAssetKeys.count(Key) > 0 || RecreateAssetKeys.count(Key) > 0;
			if (Filter == FPAssetCreateJobFilter::NotCreated && bCreated) return;
			if (Filter == FPAssetCreateJobFilter::CreatedOnly && !bCreated) return;
		}

		FPAssetCreateJob Job;
		Job.Kind = Kind;
		Job.Name = Name;
		OutJobs.push_back(std::move(Job));
	};

	//AllAssetDataCreate 의 기존 생성 순서 (FPAssetCreateKind 값 순서와 같음)
	for (const auto& Pair : LoadedBuiltInMesh)						Add(FPAssetCreateKind::BuiltInMesh, Pair.first);
	for (const auto& Pair : LoadedBuiltInVertexShaderData)			Add(FPAssetCreateKind::BuiltInVertexShader, Pair.first);
	for (const auto& Pair : LoadedBuiltInPixelShaderData)			Add(FPAssetCreateKind::BuiltInPixelShader, Pair.first);
	for (const auto& Pair : LoadedBuiltInRenderTargetTexture2DData)	Add(FPAssetCreateKind::BuiltInRenderTarget, Pair.first);
	for (const auto& Pair : LoadedBuiltInDepthStencilData)			Add(FPAssetCreateKind::BuiltInDepthStencil, Pair.first);
	for (const auto& Pair : LoadedTextureData)						Add(FPAssetCreateKind::Texture, Pair.first);
	for (const auto& Pair : LoadedTextureArrayData)					Add(FPAssetCreateKind::TextureArray, Pair.first);
	for (const auto& Pair : LoadedRenderTargetTexture2DData)		Add(FPAssetCreateKind::RenderTarget, Pair.first);
	for (const auto& Pair : LoadedDepthStencilData)					Add(FPAssetCreateKind::DepthStencil, Pair.first);
	for (const auto& Pair : LoadedDepthStencilArrayData)			Add(FPAssetCreateKind::DepthStencilArray, Pair.first);
	for (const auto& Pair : LoadedDepthStencilStateData)			Add(FPAssetCreateKind::DepthStencilState, Pair.first);
	for (const auto& Pair : LoadedBlendStateData)					Add(FPAssetCreateKind::BlendState, Pair.first);
	for (const auto& Pair : LoadedRasterizerStateData)				Add(FPAssetCreateKind::RasterizerState, Pair.first);
	for (const auto& Pair : LoadedSamplerStateData)					Add(FPAssetCreateKind::SamplerState, Pair.first);

	if (bIncludeStaticMeshFbx)
	{
		for (const auto& Pair : LoadedStaticMeshData)				Add(FPAssetCreateKind::StaticMeshFbx, Pair.first);
	}

	if (bIncludeMeshBuffers)
	{
		for (const auto& Pair : LoadedMeshData)						Add(FPAssetCreateKind::MeshBuffer, Pair.first);

		//Ocean Mesh 는 FPOceanComponent 가 실행 중에 만들어 LoadedOceanMeshData 에만 CPU 데이터가 남으므로 Device 소실 복구 때 여기서 다시 만든다
		for (const auto& Pair : LoadedOceanMeshData)				Add(FPAssetCreateKind::OceanMeshBuffer, Pair.first);
	}

	for (const auto& Pair : LoadedVertexShaderData)					Add(FPAssetCreateKind::VertexShader, Pair.first);
	for (const auto& Pair : LoadedPixelShaderData)					Add(FPAssetCreateKind::PixelShader, Pair.first);
	for (const auto& Pair : LoadedGeometryShaderInfo)				Add(FPAssetCreateKind::GeometryShader, Pair.first);
	for (const auto& Pair : SoundInfoData)							Add(FPAssetCreateKind::Sound, Pair.first);
	for (const auto& Pair : LoadedFontInfoData)						Add(FPAssetCreateKind::Font, Pair.first);
}

bool FPAssetManager::ExecuteAssetCreateJob(const FPAssetCreateJob& Job)
{
	const std::chrono::steady_clock::time_point StartTime = std::chrono::steady_clock::now();

	bool bFound = false;		//설명 데이터를 찾았는가
	bool bCreated = false;		//GPU Resource 생성에 성공했는가

	//Name 으로 설명 데이터를 찾아 해당 Make 함수를 호출 (없으면 실패)
	auto Run = [&](auto& Map, auto&& MakeFunc) -> bool
	{
		auto Iter = Map.find(Job.Name);
		if (Iter == Map.end()) return false;

		bCreated = MakeFunc(Iter->second);
		return true;
	};

	//Device 를 쓸 수 없는 동안에는 시도하지 않음 (실패 기록도 남기지 않고, 복구 뒤에 다시 만듦)
	RenderingDevice& Device = RenderingDevice::GetRenderingDevice();
	if (!Device.CanUseDevice()) return false;

	RenderingDevice::SetResourceContext(std::string(GetAssetCreateKindName(Job.Kind)) + " " + Job.Name);

	switch (Job.Kind)
	{
	case FPAssetCreateKind::BuiltInMesh:			bFound = Run(LoadedBuiltInMesh, [&](FPMeshData& Asset) { return MakeMeshBuffer(Asset); }); break;
	case FPAssetCreateKind::BuiltInVertexShader:	bFound = Run(LoadedBuiltInVertexShaderData, [&](FPVertexShaderData& Asset) { return MakeVertexShader(Asset); }); break;
	case FPAssetCreateKind::BuiltInPixelShader:		bFound = Run(LoadedBuiltInPixelShaderData, [&](FPPixelShaderData& Asset) { return MakePixelShader(Asset); }); break;
	case FPAssetCreateKind::BuiltInRenderTarget:	bFound = Run(LoadedBuiltInRenderTargetTexture2DData, [&](FPRenderTargetTexture2DInfo& Asset) { return MakeBuiltInRenderTarget(Asset); }); break;
	case FPAssetCreateKind::BuiltInDepthStencil:	bFound = Run(LoadedBuiltInDepthStencilData, [&](FPDepthStencilInfo& Asset) { return MakeBuiltInDepthStencil(Asset); }); break;
	case FPAssetCreateKind::Texture:				bFound = Run(LoadedTextureData, [&](FPTextureInfo& Asset) { return MakeTexture(Asset); }); break;
	case FPAssetCreateKind::TextureArray:			bFound = Run(LoadedTextureArrayData, [&](FPTextureArrayInfo& Asset) { return MakeTextureArray(Asset); }); break;
	case FPAssetCreateKind::RenderTarget:			bFound = Run(LoadedRenderTargetTexture2DData, [&](FPRenderTargetTexture2DInfo& Asset) { return MakeRenderTarget(Asset); }); break;
	case FPAssetCreateKind::DepthStencil:			bFound = Run(LoadedDepthStencilData, [&](FPDepthStencilInfo& Asset) { return MakeDepthStencil(Asset); }); break;
	case FPAssetCreateKind::DepthStencilArray:		bFound = Run(LoadedDepthStencilArrayData, [&](FPDepthStencilArrayInfo& Asset) { return MakeDepthStencilArray(Asset); }); break;
	case FPAssetCreateKind::DepthStencilState:		bFound = Run(LoadedDepthStencilStateData, [&](FPDepthStencilStateInfo& Asset) { return MakeDepthStencilState(Asset); }); break;
	case FPAssetCreateKind::BlendState:				bFound = Run(LoadedBlendStateData, [&](FPBlendStateInfo& Asset) { return MakeBlendState(Asset); }); break;
	case FPAssetCreateKind::RasterizerState:		bFound = Run(LoadedRasterizerStateData, [&](FPRasterizerStateInfo& Asset) { return MakeRasterizerState(Asset); }); break;
	case FPAssetCreateKind::SamplerState:			bFound = Run(LoadedSamplerStateData, [&](FPSamplerStateInfo& Asset) { return MakeSamplerState(Asset); }); break;
	case FPAssetCreateKind::StaticMeshFbx:			bFound = Run(LoadedStaticMeshData, [&](FPStaticMeshData& Asset) { LoadFbxData(Asset); return true; }); break;
	case FPAssetCreateKind::MeshBuffer:				bFound = Run(LoadedMeshData, [&](FPMeshData& Asset) { return MakeMeshBuffer(Asset); }); break;
	case FPAssetCreateKind::OceanMeshBuffer:		bFound = Run(LoadedOceanMeshData, [&](FPMeshData& Asset) { return MakeMeshBuffer(Asset); }); break;
	case FPAssetCreateKind::VertexShader:			bFound = Run(LoadedVertexShaderData, [&](FPVertexShaderData& Asset) { return MakeVertexShader(Asset); }); break;
	case FPAssetCreateKind::PixelShader:			bFound = Run(LoadedPixelShaderData, [&](FPPixelShaderData& Asset) { return MakePixelShader(Asset); }); break;
	case FPAssetCreateKind::GeometryShader:			bFound = Run(LoadedGeometryShaderInfo, [&](FPGeometryShaderInfo& Asset) { return MakeGeometryShader(Asset); }); break;
	case FPAssetCreateKind::Sound:					bFound = Run(SoundInfoData, [&](FPSoundInfo& Asset) { return MakeSound(Asset); }); break;
	case FPAssetCreateKind::Font:
	{
		//SpriteFont 생성에 실패하면(파일 없음 · 잘못된 .sfont) 생성 기록(CreatedAssetKeys)에 남기지 않고 실패로 돌려줌
		bFound = Run(LoadedFontInfoData, [&](FPFontInfo& Asset) { return MakeFont(Asset); });
		break;
	}
	default: break;
	}

	RenderingDevice::SetResourceContext("");

	if (!bFound) return false;

	const std::string Key = MakeAssetCreateKey(Job.Kind, Job.Name);

	//생성에 실패하면 등록 기록에 남기지 않음. Device 소실이 원인이면 Asset 오류로 기록하지 않음
	if (!bCreated)
	{
		if (Device.CanUseDevice())
		{
			FailedAssetKeys.insert(Key);
			std::cout << "[FPAssetManager] GPU Resource 생성 실패 : " << GetAssetCreateKindName(Job.Kind) << " " << Job.Name << "\n";
		}
		return false;
	}

	const size_t KindIndex = static_cast<size_t>(Job.Kind);
	CreateKindMs[KindIndex] += std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - StartTime).count();
	CreateKindCount[KindIndex]++;

	CreatedAssetKeys.insert(Key);
	RecreateAssetKeys.erase(Key);
	FailedAssetKeys.erase(Key);
	return true;
}

std::string FPAssetManager::MakeAssetCreateStatsText() const
{
	std::string Text;
	double TotalMs = 0.0;

	for (size_t i = 0; i < CreateKindMs.size(); ++i)
	{
		if (CreateKindCount[i] == 0) continue;

		TotalMs += CreateKindMs[i];
		Text += "\n    " + std::string(GetAssetCreateKindName(static_cast<FPAssetCreateKind>(i))) + " x" + std::to_string(CreateKindCount[i]) + " : " + std::to_string(CreateKindMs[i]) + "ms";
	}

	return "GPU Resource 생성 합계 " + std::to_string(TotalMs) + "ms" + Text;
}

void FPAssetManager::ResetAssetCreateStats()
{
	CreateKindMs.fill(0.0);
	CreateKindCount.fill(0);
}

//PreLoad 로 등록된 Asset 을 동기 방식으로 모두 만듦. 이후 일반 Load 과정은 CreatedAssetKeys 로 이 Asset 들을 건너뜀
void FPAssetManager::CreatePreLoadAssets()
{
	unsigned int ProfileID = FPSystemTimer::Get().StartProfileTimer();

	std::vector<FPAssetCreateJob> Jobs;
	CollectAssetCreateJobs(Jobs, FPAssetCreateJobFilter::NotCreated, true, true);

	for (const FPAssetCreateJob& Job : Jobs)
	{
		ExecuteAssetCreateJob(Job);
	}

	FPSystemTimer::Get().EndProfileTimer("[FPAssetManager] CreatePreLoadAssets() " + std::to_string(Jobs.size()) + "개 : ", ProfileID);
}

//모든 Asset Data 객체를 생성 (동기 방식)
//  비동기 Loading 중 (bAsyncLoadingActive) 의 Device 소실 복구에서는 이미 만들어 둔 Asset 만 다시 만들고,
//  아직 만들지 않은 Asset 은 FPAssetLoadingSystem 의 작업 Queue 가 이후에 만듦
bool FPAssetManager::AllAssetDataCreate(const std::function<bool()>& KeepGoing)
{
	unsigned int ProfileID = FPSystemTimer::Get().StartProfileTimer();

	std::vector<FPAssetCreateJob> Jobs;

	if (bAsyncLoadingActive)
	{
		CollectAssetCreateJobs(Jobs, FPAssetCreateJobFilter::CreatedOnly, true, true);
	}
	else
	{
		CollectAssetCreateJobs(Jobs, FPAssetCreateJobFilter::All, true, true);
	}

	//설명 데이터가 없어진 Asset 은 다시 만들 수 없으므로 목록에서 뺌
	std::unordered_set<std::string> JobKeys;
	for (const FPAssetCreateJob& Job : Jobs) JobKeys.insert(MakeAssetCreateKey(Job.Kind, Job.Name));
	for (auto Iter = RecreateAssetKeys.begin(); Iter != RecreateAssetKeys.end();)
	{
		Iter = JobKeys.count(*Iter) ? std::next(Iter) : RecreateAssetKeys.erase(Iter);
	}

	ResetAssetCreateStats();

	bool bCompleted = true;
	for (const FPAssetCreateJob& Job : Jobs)
	{
		ExecuteAssetCreateJob(Job);

		if (!RenderingDevice::GetRenderingDevice().CanUseDevice() || (KeepGoing && !KeepGoing()))
		{
			bCompleted = false;
			break;
		}
	}

	FPSystemTimer::Get().EndProfileTimer("[FPAssetManager] AllAssetDataCreate() " + std::to_string(Jobs.size()) + "개 : ", ProfileID);
	std::cout << "[FPAssetManager] " << MakeAssetCreateStatsText() << std::endl;

	return bCompleted;
}

std::vector<std::string> FPAssetManager::ConsumePendingTextureNames()
{
	std::vector<std::string> Names;
	Names.swap(PendingTextureNames);
	return Names;
}

std::vector<std::string> FPAssetManager::ConsumePendingStaticMeshNames()
{
	std::vector<std::string> Names;
	Names.swap(PendingStaticMeshNames);
	return Names;
}

////////////////////////////
//
// 자원 소실(Device Lost) 대응 : GPU 객체 종류별 해제
//
// Resource List의 GPU 객체를 Release하고 Resource List를 비운다. 설명 데이터(Loaded*)는 유지한다.
// 소실된 Device의 객체도 Release는 안전하며, 해제하지 않으면 자식 객체가 이전 Device를 붙잡아 Device가 해제되지 않는다.
//
void FPAssetManager::ReleaseMeshBufferData()
{
	for (auto& Pair : MeshPositionVertexBuffer) ReleaseVoidCOM(Pair.second.VertexBuffer);
	for (auto& Pair : MeshNormalVertexBuffer) ReleaseVoidCOM(Pair.second.VertexBuffer);
	for (auto& Pair : MeshUVVertexBuffer) ReleaseVoidCOM(Pair.second.VertexBuffer);
	for (auto& Pair : MeshColorVertexBuffer) ReleaseVoidCOM(Pair.second.VertexBuffer);
	for (auto& Pair : MeshTangentVertexBuffer) ReleaseVoidCOM(Pair.second.VertexBuffer);
	for (auto& Pair : MeshIndexBuffer) ReleaseVoidCOM(Pair.second.IndexBuffer);

	MeshPositionVertexBuffer.clear();
	MeshNormalVertexBuffer.clear();
	MeshUVVertexBuffer.clear();
	MeshColorVertexBuffer.clear();
	MeshTangentVertexBuffer.clear();
	MeshIndexBuffer.clear();
}

void FPAssetManager::ReleaseTextureData()
{
	for (auto& Pair : TextureData)
	{
		ReleaseVoidCOM(Pair.second.ShaderResourceView);

		//TextureDESC는 GetTextureDesc가 new로 만든 D3D11_TEXTURE2D_DESC
		if (Pair.second.TextureDESC != nullptr)
		{
			delete static_cast<D3D11_TEXTURE2D_DESC*>(Pair.second.TextureDESC);
			Pair.second.TextureDESC = nullptr;
		}
	}

	TextureData.clear();
}

void FPAssetManager::ReleaseTextureArrayData()
{
	for (auto& Pair : TextureArrayData) ReleaseVoidCOM(Pair.second.TextureArraySRV);

	TextureArrayData.clear();
}

void FPAssetManager::ReleaseShaderData()
{
	//Vertex Shader : { Shader, Shader Code(ID3DBlob), Input Layout }
	for (auto& Pair : VertexShaderData)
	{
		ReleaseVoidCOM(std::get<0>(Pair.second));
		ReleaseVoidCOM(std::get<1>(Pair.second));
		ReleaseVoidCOM(std::get<2>(Pair.second));
	}

	//Pixel Shader : { Shader, Shader Code(ID3DBlob) }
	for (auto& Pair : PixelShaderData)
	{
		ReleaseVoidCOM(Pair.second.first);
		ReleaseVoidCOM(Pair.second.second);
	}

	//Geometry Shader : { Shader, Shader Code(ID3DBlob) }
	for (auto& Pair : GeometryShaderData)
	{
		ReleaseVoidCOM(Pair.second.first);
		ReleaseVoidCOM(Pair.second.second);
	}

	VertexShaderData.clear();
	PixelShaderData.clear();
	GeometryShaderData.clear();
}

void FPAssetManager::ReleaseRenderTargetData()
{
	for (auto& Pair : RenderTargetData) ReleaseRenderTargetResource(Pair.second);

	RenderTargetData.clear();
}

void FPAssetManager::ReleaseMipChainRenderTargetData()
{
	for (auto& Pair : MipChainRenderTargetData) ReleaseMipChainResource(Pair.second);

	MipChainRenderTargetData.clear();
}

void FPAssetManager::ReleaseDepthStencilData()
{
	for (auto& Pair : DepthStencilData) ReleaseDepthStencilResource(Pair.second);

	DepthStencilData.clear();
}

void FPAssetManager::ReleaseDepthStencilArrayData()
{
	for (auto& Pair : DepthStencilArrayData) ReleaseDepthStencilArrayResource(Pair.second);

	DepthStencilArrayData.clear();
}

void FPAssetManager::ReleaseDepthStencilStateData()
{
	for (auto& Pair : DepthStencilStateData) ReleaseVoidCOM(Pair.second.DepthStencilData);

	DepthStencilStateData.clear();
}

void FPAssetManager::ReleaseBlendStateData()
{
	for (auto& Pair : BlendStateData) ReleaseVoidCOM(Pair.second.BlendStateData);

	BlendStateData.clear();
}

void FPAssetManager::ReleaseRasterizerStateData()
{
	for (auto& Pair : RasterizerStateData) ReleaseVoidCOM(Pair.second.RasterizerStateData);

	RasterizerStateData.clear();
}

void FPAssetManager::ReleaseSamplerStateData()
{
	for (auto& Pair : SamplerStateData) ReleaseVoidCOM(Pair.second.SamplerStateData);

	SamplerStateData.clear();
}

void FPAssetManager::ReleaseStructuredBufferData()
{
	for (auto& Pair : StructuredBufferData)
	{
		ReleaseVoidCOM(Pair.second.ShaderResourceView);
		ReleaseVoidCOM(Pair.second.Buffer);
	}

	StructuredBufferData.clear();
}

//모든 GPU 객체를 일괄 해제 (소유 관계가 View -> Resource 순서가 되도록 정리)
void FPAssetManager::ReleaseAllAssetData()
{
	//해제하기 전에 다시 만들어야 하는 GPU Asset 목록을 보존 (Sound · FBX CPU 데이터는 Device 와 무관하므로 그대로 둠)
	const std::string SoundPrefix = MakeAssetCreateKey(FPAssetCreateKind::Sound, "");
	const std::string FbxPrefix = MakeAssetCreateKey(FPAssetCreateKind::StaticMeshFbx, "");
	for (auto Iter = CreatedAssetKeys.begin(); Iter != CreatedAssetKeys.end();)
	{
		if (Iter->rfind(SoundPrefix, 0) == 0 || Iter->rfind(FbxPrefix, 0) == 0) { ++Iter; continue; }

		RecreateAssetKeys.insert(*Iter);
		Iter = CreatedAssetKeys.erase(Iter);
	}

	//Worker 가 미리 만들어 둔 Texture 도 이전 Device 의 것이므로 해제
	DiscardPrecreatedTextures();

	ReleaseStructuredBufferData();
	ReleaseMipChainRenderTargetData();
	ReleaseRenderTargetData();
	ReleaseDepthStencilArrayData();
	ReleaseDepthStencilData();

	ReleaseDepthStencilStateData();
	ReleaseBlendStateData();
	ReleaseRasterizerStateData();
	ReleaseSamplerStateData();

	//Texture Array는 원본 Texture로 만든 별도 Resource라 순서와 무관하지만, 생성 순서의 역순으로 해제
	ReleaseTextureArrayData();
	ReleaseTextureData();

	ReleaseShaderData();
	ReleaseMeshBufferData();

	//SpriteFont 는 Device 의 Resource 를 가지고 있으므로 Device 해제 전에 소멸 (FontInfo 는 유지해 RecreateAllAssetData 가 다시 만듦)
	ReleaseAllFontData();
}

//모든 GPU 객체를 일괄 재생성 (Device가 먼저 재생성되어 있어야 함)
bool FPAssetManager::RecreateAllAssetData(const std::function<bool()>& KeepGoing)
{
	//1. 설명 데이터(Loaded*)로 GPU 객체를 모두 다시 생성 (Ocean Mesh 포함)
	//   BuiltIn RenderTarget/DepthStencil은 현재 해상도/MSAA로 다시 계산되어 만들어짐
	if (!AllAssetDataCreate(KeepGoing)) return false;

	//2. 소실 전에 구워져 있던 IBL을 다시 굽기 큐에 요청 (Irradiance와 Prefiltered는 같은 SphereMap으로 짝을 맞춤)
	//   RenderTarget/MipChain 데이터는 위에서 해제되었으므로 RequestIBLBake가 "이미 구워짐"으로 건너뛰지 않고 큐에 쌓는다
	for (const auto& IrradiancePair : LoadedIrradianceMap)
	{
		const std::string& SourceSphereMap = IrradiancePair.second;

		for (const auto& PrefilteredPair : LoadedPrefilteredMap)
		{
			if (PrefilteredPair.second != SourceSphereMap) continue;

			RequestIBLBake(SourceSphereMap, IrradiancePair.first, PrefilteredPair.first);
			break;
		}
	}

	return true;
}

//복구에 필요한 Resource 가 실제로 만들어졌는지 확인
bool FPAssetManager::VerifyRecoveredResources(std::string& OutFailed)
{
	auto Fail = [&](const std::string& Name) { OutFailed = Name; return false; };

	//해상도에 따라 다시 만드는 Built-in RenderTarget / DepthStencil
	//(비동기 Loading 중에는 아직 만들지 않은 것이 있을 수 있으며, 만들어 둔 것은 아래의 RecreateAssetKeys 로 확인)
	if (!bAsyncLoadingActive)
	{
		for (const auto& Pair : LoadedBuiltInRenderTargetTexture2DData)
		{
			if (!HasRenderTargetData(Pair.first)) return Fail("RenderTarget " + Pair.first);
		}
		for (const auto& Pair : LoadedBuiltInDepthStencilData)
		{
			if (!HastDepthStencilData(Pair.first)) return Fail("DepthStencil " + Pair.first);
		}
	}

	//화면을 그리는 데 항상 필요한 Engine Resource
	if (!HasPositionBuffer(FPDefaultAssetName::Mesh_Quad2D) || !HasIndexBuffer(FPDefaultAssetName::Mesh_Quad2D)) return Fail("Mesh " + std::string(FPDefaultAssetName::Mesh_Quad2D));
	if (!HasVertexShader(FPDefaultAssetName::VertexShader_DefaultQuad2D)) return Fail("VertexShader " + std::string(FPDefaultAssetName::VertexShader_DefaultQuad2D));
	if (!HasDepthStencilStateData(FPDefaultAssetName::DepthStencilState_DepthOff)) return Fail("DepthStencilState " + std::string(FPDefaultAssetName::DepthStencilState_DepthOff));
	if (!HasBlendStateData(FPDefaultAssetName::BlendState_Default)) return Fail("BlendState " + std::string(FPDefaultAssetName::BlendState_Default));

	//소실 전에 만들어져 있던 Asset (기본 Texture · Shader · Material 이 쓰는 Resource 포함) 은 모두 다시 만들어져야 함
	if (!RecreateAssetKeys.empty()) return Fail(*RecreateAssetKeys.begin());

	return true;
}

////////////////////////////
//
// Gizmo Mesh Maker
//
void FPAssetManager::MakeGizmoVertexBuffer(std::vector<struct VERTEX>& Mesh, const std::string& GizemoMeshPath)
{
	if (HasStaticMeshData(GizemoMeshPath))
	{
		std::cout << "이미 존재 하는 메시 데이터 입니다!" << "\n";
		return;
	}

	FPMeshData MeshData;
	MeshData.Name = GizemoMeshPath;
	MeshData.NodeName = GizemoMeshPath;

	//Gizmo가 필요한 정보만 모아서 Vertex Buffer를 생성
	std::vector<POSITION_VERTEX> PositionVertex;
	std::vector<COLOR_VERTEX> ColorVertex;

	for (VERTEX Vertex : Mesh)
	{
		PositionVertex.push_back(Vertex.PositionVertex);
		ColorVertex.push_back(Vertex.ColorVertex);
	}

	MeshData.Position_Vertices = PositionVertex;
	MeshData.Color_Vertices = ColorVertex;

	//Gizmo Mesh 정보를 저장
	AddMeshData(GizemoMeshPath, MeshData);
	MakeMeshBuffer(MeshData);
}

////////////////////////////
//
// Mesh
//
void FPAssetManager::AddMeshData(const std::string& ModelNodeName, FPMeshData& MeshData)
{
	LoadedMeshData[ModelNodeName] = MeshData;
}

void FPAssetManager::AddMeshData(const std::string& ModelNodeName, FPMeshData&& MeshData)
{
	LoadedMeshData[ModelNodeName] = std::move(MeshData);
}

FPMeshData& FPAssetManager::GetMeshData(const std::string& FbxPath)
{
	auto Iter = LoadedMeshData.find(FbxPath);
	if (Iter != LoadedMeshData.end())
	{
		return Iter->second;
	}

	return LoadedMeshData[FbxPath];
}

bool FPAssetManager::HasMeshData(const std::string& ModelNodeName)
{
	if (LoadedMeshData.count(ModelNodeName) <= 0)
	{
		return false;
	}
	return true;
}

////////////////////////////
//
// Ocean Mesh
//
void FPAssetManager::AddOceanMeshData(const std::string& MeshName, FPMeshData& MeshData)
{
	LoadedOceanMeshData[MeshName] = MeshData;
}

FPMeshData& FPAssetManager::GetOceanMeshData(const std::string& MeshName)
{
	auto Iter = LoadedOceanMeshData.find(MeshName);
	if (Iter != LoadedOceanMeshData.end())
	{
		return Iter->second;
	}

	return LoadedOceanMeshData[MeshName];
}

bool FPAssetManager::HasOceanMeshData(const std::string& MeshName)
{
	if (LoadedOceanMeshData.count(MeshName) <= 0)
	{
		return false;
	}
	return true;
}

void FPAssetManager::RemoveOceanMeshData(std::string MeshName)
{
	LoadedOceanMeshData.erase(MeshName);
}

//FPGizmoComponent의 MakeVertexBuffer가 MakeGizmoVertexBuffer를 호출하는 것과 동일한 패턴
std::string FPAssetManager::MakeOceanMeshBuffer(FPMeshData& MeshData)
{
	std::string OceanMeshName = "OceanGrid_" + std::to_string(OceanMeshCount);
	OceanMeshCount++;

	MeshData.Name = OceanMeshName;
	MeshData.NodeName = OceanMeshName;

	AddOceanMeshData(OceanMeshName, MeshData);
	MakeMeshBuffer(MeshData);

	return OceanMeshName;
}

void FPAssetManager::AddBuiltInMeshData(const std::string& MeshName, FPMeshData& MeshData)
{
	LoadedBuiltInMesh[MeshName] = MeshData;
}

FPMeshData& FPAssetManager::GetBuiltInMeshData(const std::string& MeshName)
{
	auto Iter = LoadedBuiltInMesh.find(MeshName);
	if (Iter != LoadedBuiltInMesh.end())
	{
		return Iter->second;
	}

	return LoadedBuiltInMesh[MeshName];
}

bool FPAssetManager::HasBuiltInMeshData(const std::string& MeshName)
{
	if (LoadedBuiltInMesh.count(MeshName) <= 0)
	{
		return false;
	}
	return true;
}

void FPAssetManager::AddPositionVertexBuffer(const std::string& FbxPath, FPVertexBufferData& PositionVertexBuffer)
{
	MeshPositionVertexBuffer[FbxPath] = PositionVertexBuffer;
}

void FPAssetManager::AddPositionVertexBuffer(const std::string& FbxPath, void* VertexBuffer, unsigned long VBSize, unsigned long VBCnt, unsigned long Stride, unsigned long Offset)
{
	FPVertexBufferData VBData;
	VBData.VertexBuffer = VertexBuffer;
	VBData.VB_Size = VBSize;
	VBData.VB_Cnt = VBCnt;
	VBData.Stride = Stride;
	VBData.Offset = Offset;

	MeshPositionVertexBuffer[FbxPath] = VBData;
}

bool FPAssetManager::HasPositionBuffer(const std::string& MeshPath)
{
	auto Iter = MeshPositionVertexBuffer.find(MeshPath);
	return Iter != MeshPositionVertexBuffer.end() && Iter->second.VertexBuffer != nullptr;
}

FPVertexBufferData FPAssetManager::GetPositionVertexBuffer(const std::string& MeshPath)
{
	auto Iter = MeshPositionVertexBuffer.find(MeshPath);
	if (Iter != MeshPositionVertexBuffer.end())
	{
		return Iter->second;
	}

	std::cout << MeshPath << "의 VB Position 데이터가 없습니다." << "\n";

	return {};
}

void FPAssetManager::AddColorVertexBuffer(const std::string& FbxPath, FPVertexBufferData& ColorVertexBuffer)
{
	MeshColorVertexBuffer[FbxPath] = ColorVertexBuffer;
}

void FPAssetManager::AddColorVertexBuffer(const std::string& FbxPath, void* VertexBuffer, unsigned long VBSize, unsigned long VBCnt, unsigned long Stride, unsigned long Offset)
{
	FPVertexBufferData VBData;
	VBData.VertexBuffer = VertexBuffer;
	VBData.VB_Size = VBSize;
	VBData.VB_Cnt = VBCnt;
	VBData.Stride = Stride;
	VBData.Offset = Offset;

	MeshColorVertexBuffer[FbxPath] = VBData;
}

bool FPAssetManager::HasColorBuffer(const std::string& MeshPath)
{
	auto Iter = MeshColorVertexBuffer.find(MeshPath);
	return Iter != MeshColorVertexBuffer.end() && Iter->second.VertexBuffer != nullptr;
}

FPVertexBufferData FPAssetManager::GetColorVertexBuffer(const std::string& MeshPath)
{
	auto Iter = MeshColorVertexBuffer.find(MeshPath);
	if (Iter != MeshColorVertexBuffer.end())
	{
		return Iter->second;
	}

	std::cout << MeshPath << "의 VB Color 데이터가 없습니다." << "\n";

	return {};
}

void FPAssetManager::AddNormalVertexBuffer(const std::string& FbxPath, FPVertexBufferData& NormalVertexBuffer)
{
	MeshNormalVertexBuffer[FbxPath] = NormalVertexBuffer;
}

void FPAssetManager::AddNormalVertexBuffer(const std::string& FbxPath, void* VertexBuffer, unsigned long VBSize, unsigned long VBCnt, unsigned long Stride, unsigned long Offset)
{
	FPVertexBufferData VBData;
	VBData.VertexBuffer = VertexBuffer;
	VBData.VB_Size = VBSize;
	VBData.VB_Cnt = VBCnt;
	VBData.Stride = Stride;
	VBData.Offset = Offset;

	MeshNormalVertexBuffer[FbxPath] = VBData;
}

bool FPAssetManager::HasNormalBuffer(const std::string& MeshPath)
{
	auto Iter = MeshNormalVertexBuffer.find(MeshPath);
	return Iter != MeshNormalVertexBuffer.end() && Iter->second.VertexBuffer != nullptr;
}

FPVertexBufferData FPAssetManager::GetNormalVertexBuffer(const std::string& MeshPath)
{
	auto Iter = MeshNormalVertexBuffer.find(MeshPath);
	if (Iter != MeshNormalVertexBuffer.end())
	{
		return Iter->second;
	}

	std::cout << MeshPath << "의 VB Normal 데이터가 없습니다." << "\n";

	return {};
}

void FPAssetManager::AddUVVertexBuffer(const std::string& FbxPath, FPVertexBufferData& UVVertexBuffer)
{
	MeshUVVertexBuffer[FbxPath] = UVVertexBuffer;
}

void FPAssetManager::AddUVVertexBuffer(const std::string& FbxPath, void* VertexBuffer, unsigned long VBSize, unsigned long VBCnt, unsigned long Stride, unsigned long Offset)
{
	FPVertexBufferData VBData;
	VBData.VertexBuffer = VertexBuffer;
	VBData.VB_Size = VBSize;
	VBData.VB_Cnt = VBCnt;
	VBData.Stride = Stride;
	VBData.Offset = Offset;

	MeshUVVertexBuffer[FbxPath] = VBData;
}

bool FPAssetManager::HasUVBuffer(const std::string& MeshPath)
{
	auto Iter = MeshUVVertexBuffer.find(MeshPath);
	return Iter != MeshUVVertexBuffer.end() && Iter->second.VertexBuffer != nullptr;
}

FPVertexBufferData FPAssetManager::GetUVVertexBuffer(const std::string& MeshPath)
{
	auto Iter = MeshUVVertexBuffer.find(MeshPath);
	if (Iter != MeshUVVertexBuffer.end())
	{
		return Iter->second;
	}

	std::cout << MeshPath << "의 VB UV 데이터가 없습니다." << "\n";

	return {};
}

void FPAssetManager::AddIndexBuffer(const std::string& FbxPath, FPIndexBufferData& PositionVertexBuffer)
{
	MeshIndexBuffer[FbxPath] = PositionVertexBuffer;
}

void FPAssetManager::AddIndexBuffer(const std::string& FbxPath, void* IndexBuffer, unsigned long IBSize, unsigned long IBCnt, unsigned long FaceCnt, unsigned long Stride, unsigned long Offset)
{
	FPIndexBufferData IBData;
	IBData.IndexBuffer = IndexBuffer;
	IBData.Index_Size = IBSize;
	IBData.Index_Cnt = IBCnt;
	IBData.FaceCnt = FaceCnt;
	IBData.Stride = Stride;
	IBData.Offset = Offset;

	MeshIndexBuffer[FbxPath] = IBData;
}

bool FPAssetManager::HasIndexBuffer(const std::string& MeshPath)
{
	auto Iter = MeshIndexBuffer.find(MeshPath);
	return Iter != MeshIndexBuffer.end() && Iter->second.IndexBuffer != nullptr;
}

FPIndexBufferData FPAssetManager::GetIndexBuffer(const std::string& MeshPath)
{
	auto Iter = MeshIndexBuffer.find(MeshPath);
	if (Iter != MeshIndexBuffer.end())
	{
		return Iter->second;
	}

	std::cout << MeshPath << "의 IB 데이터가 없습니다." << "\n";

	return {};
}

void FPAssetManager::AddTangentVertexBuffer(const std::string& FbxPath, FPVertexBufferData& TangentVertexBuffer)
{
	MeshTangentVertexBuffer[FbxPath] = TangentVertexBuffer;
}

void FPAssetManager::AddTangentVertexBuffer(const std::string& FbxPath, void* VertexBuffer, unsigned long VBSize, unsigned long VBCnt, unsigned long Stride, unsigned long Offset)
{
	FPVertexBufferData VBData;
	VBData.VertexBuffer = VertexBuffer;
	VBData.VB_Size = VBSize;
	VBData.VB_Cnt = VBCnt;
	VBData.Stride = Stride;
	VBData.Offset = Offset;

	MeshTangentVertexBuffer[FbxPath] = VBData;
}

bool FPAssetManager::HasTangentBuffer(const std::string& MeshPath)
{
	auto Iter = MeshTangentVertexBuffer.find(MeshPath);
	return Iter != MeshTangentVertexBuffer.end() && Iter->second.VertexBuffer != nullptr;
}

FPVertexBufferData FPAssetManager::GetTangentVertexBuffer(const std::string& MeshPath)
{
	auto Iter = MeshTangentVertexBuffer.find(MeshPath);
	if (Iter != MeshTangentVertexBuffer.end())
	{
		return Iter->second;
	}

	std::cout << MeshPath << "의 Tangent VB 데이터가 없습니다." << "\n";

	return {};
}
////////////////////////////
//
// FBX Load
//
std::string FPAssetManager::MakeFbxFilePath(const FPStaticMeshData& StaticMeshData)
{
	if (StaticMeshData.Owner == AssetOwner::Engine) return FPPathManager::Get().GetEngineAssetPath("Model/" + StaticMeshData.MeshPath);
	return FPPathManager::Get().GetAssetPath("Model/" + StaticMeshData.MeshPath);
}

namespace
{
	//ufbx 읽기 도중 취소 확인 (ufbx_load_opts.progress_cb)
	ufbx_progress_result FbxProgressCallback(void* User, const ufbx_progress* Progress)
	{
		(void)Progress;

		const std::atomic<bool>* pCancel = static_cast<const std::atomic<bool>*>(User);
		return (pCancel != nullptr && pCancel->load()) ? UFBX_PROGRESS_CANCEL : UFBX_PROGRESS_CONTINUE;
	}
}

//FBX 파일 하나 -> FPMeshData 목록 (CPU 데이터만 만듦. AssetManager 의 공유 데이터에 접근하지 않으므로 Worker Thread 에서 호출 가능)
//ufbx_scene 은 이 함수 안에서만 쓰고 해제하며, FPMeshData 는 scene 의 메모리를 참조하지 않고 직접 소유함
bool FPAssetManager::LoadFbxCPUData(const std::string& FilePath, const std::string& FbxFileStem, std::vector<FPMeshData>& OutMeshes, std::string& OutError, const std::atomic<bool>* pCancel)
{
	//fbx Load 옵션 설정
	ufbx_load_opts Opts = {};
	Opts.target_axes = ufbx_axes_left_handed_y_up;
	Opts.target_unit_meters = 1.0f;

	if (pCancel != nullptr)
	{
		Opts.progress_cb.fn = FbxProgressCallback;
		Opts.progress_cb.user = const_cast<std::atomic<bool>*>(pCancel);
	}

	ufbx_error Error;
	ufbx_scene* Scene = ufbx_load_file(FilePath.c_str(), &Opts, &Error);
	if (!Scene)
	{
		if (Error.type == UFBX_ERROR_CANCELLED) OutError = "Cancelled";
		else OutError = std::string("FBX 읽기 실패 (") + FilePath + ") : " + std::string(Error.description.data, Error.description.length);
		return false;
	}

	for (ufbx_node* Node : Scene->nodes)
	{
		if (pCancel != nullptr && pCancel->load())
		{
			ufbx_free_scene(Scene);
			OutError = "Cancelled";
			return false;
		}

		if (!Node) { continue; }

		// 본, 카메라, 라이트, 빈 노드 등 메시가 없는 요소는 건너 뜀
		if (!Node->mesh) { continue; }

		//Tool(FBXToStaticMeshJsonTranslator)이 NodeName을 "<FbxFileStem>_<FBX 노드 이름>" 형태로 만들므로, 여기서도 동일한 Stem을 붙여야 Json의 NodeName과 일치함
		const std::string NodeName = FbxFileStem + "_" + ConvertUfbxString(Node->name);

		//메시 정점 추출
		FPMeshData MeshData = ConvertUfbxMesh(Node->mesh, Node);
		MeshData.Name = NodeName;

		//ConvertUfbxMesh가 Result.NodeName을 원본(raw) 노드 이름으로 채워두므로, MakeMeshBuffer가 쓰는 합성 NodeName으로 덮어씀
		MeshData.NodeName = NodeName;

		//원본 정점 인접 정보는 Tangent 계산에만 쓰이고 이후 아무도 읽지 않으므로 해제 (정점마다 vector 라 수 GB 가 되어 CPU 메모리에 남음)
		std::vector<std::vector<uint32_t>>().swap(MeshData.VertexAdjacency);

		OutMeshes.push_back(std::move(MeshData));
	}

	ufbx_free_scene(Scene);
	return true;
}

//동기 방식 : FBX 를 읽어 바로 AssetManager 에 등록 (비동기 Loading 은 Worker Thread 가 LoadFbxCPUData 를 호출하고 Main Thread 가 AddMeshData)
void FPAssetManager::LoadFbxData(FPStaticMeshData& StaticMeshData)
{
	//NodeName 기준으로 이미 Load 된 적 있으면 넘어감
	if (HasMeshData(StaticMeshData.NodeName))
	{
		return;
	}

	//같은 FBX 파일은 한 번만 읽음 (비동기 Loading 의 FBX Task 와 같은 기준 : Owner + 정규화한 경로)
	const std::string FbxFilePath = MakeFbxFilePath(StaticMeshData);
	std::string FileKey = std::string(StaticMeshData.Owner == AssetOwner::Engine ? "E:" : "U:") + std::filesystem::path(FbxFilePath).lexically_normal().generic_string();
	std::transform(FileKey.begin(), FileKey.end(), FileKey.begin(), [](unsigned char C) { return static_cast<char>(std::tolower(C)); });

	if (!LoadedFbxFileKeys.insert(FileKey).second)
	{
		return;
	}

	const std::string FbxFileStem = std::filesystem::path(StaticMeshData.MeshPath).stem().string();

	std::vector<FPMeshData> Meshes;
	std::string Error;

	if (!LoadFbxCPUData(FbxFilePath, FbxFileStem, Meshes, Error))
	{
		std::cerr << "Failed to load Scene : " << Error << "\n";
		return;
	}

	for (FPMeshData& MeshData : Meshes)
	{
		const std::string NodeName = MeshData.NodeName;
		AddMeshData(NodeName, std::move(MeshData));
	}
}

bool FPAssetManager::CalculateTriangleTangent(const POSITION_VERTEX& P0, const POSITION_VERTEX& P1, const POSITION_VERTEX& P2, const UV_VERTEX& UV0, const UV_VERTEX& UV1, const UV_VERTEX& UV2, FPVector3& OutTangent, FPVector3& OutBinormal)
{
	FPVector4 V0{ P0.x, P0.y, P0.z, 0.0f };
	FPVector4 V1{ P1.x, P1.y, P1.z, 0.0f };
	FPVector4 V2{ P2.x, P2.y, P2.z, 0.0f };

	FPVector4 E1 = V1 - V0;
	FPVector4 E2 = V2 - V0;

	float DeltaU1 = UV1.u - UV0.u;
	float DeltaV1 = UV1.v - UV0.v;

	float DeltaU2 = UV2.u - UV0.u;
	float DeltaV2 = UV2.v - UV0.v;

	float Deter = DeltaU1 * DeltaV2 - DeltaU2 * DeltaV1;

	//퇴화한 삼각형 검사
	float UVScale = (std::max)((std::max)(std::fabs(DeltaU1), std::fabs(DeltaV1)),(std::max)(std::fabs(DeltaU2), std::fabs(DeltaV2)));
	
	if (UVScale < 1e-12f || std::fabs(Deter) < 1e-6f * UVScale * UVScale)
	{
		return false;
	}

	// Position 삼각형 퇴화 검사
	FPVector3 Edge1{ E1.x, E1.y, E1.z };
	FPVector3 Edge2{ E2.x, E2.y, E2.z };

	FPVector3 CrossVec = Cross(Edge1, Edge2);

	float Edge1Sq = Dot(Edge1, Edge1);
	float Edge2Sq = Dot(Edge2, Edge2);

	if (Edge1Sq < 1e-20f ||
		Edge2Sq < 1e-20f ||
		Dot(CrossVec, CrossVec) < 1e-12f * Edge1Sq * Edge2Sq)
	{
		return false;
	}

	float InvD = 1.0f / Deter;

	FPVector4 T;
	
	T = ((E1 * DeltaV2) - (E2 * DeltaV1)) * InvD;

	OutTangent = {T.x , T.y , T.z};

	FPVector4 B;

	B = ((E1 * -DeltaU2) + (E2 * DeltaU1)) * InvD;

	OutBinormal = { B.x, B.y, B.z };

	return true;
}

//같은 원본 정점 그룹 내에서 Normal과 UV가 같은지 확인
bool FPAssetManager::SameTangentAttributes(const FPMeshData& Mesh, uint32_t A, uint32_t B)
{
	const NORMAL_VERTEX& N0 = Mesh.Normal_Vertices[A];
	const NORMAL_VERTEX& N1 = Mesh.Normal_Vertices[B];

	const UV_VERTEX& U0 = Mesh.UV_Vertices[A];
	const UV_VERTEX& U1 = Mesh.UV_Vertices[B];

	return  N0.nx == N1.nx &&
			N0.ny == N1.ny &&
			N0.nz == N1.nz &&
			U0.u == U1.u &&
			U0.v == U1.v;
}

//Tanget 누적시 자연스럽게 만들기 위한 삼각형 코너 각도 가중치 계산
float FPAssetManager::CalculateCornerAngle(const FPMeshData& Mesh, size_t Base, size_t LocalCorner)
{
	const POSITION_VERTEX& P_Vertex = Mesh.Position_Vertices[Base + LocalCorner];
	const FPVector3 P{ P_Vertex.x , P_Vertex.y , P_Vertex.z };

	const POSITION_VERTEX& A_Vertex = Mesh.Position_Vertices[Base + (LocalCorner+1)%3];
	const FPVector3 A{ A_Vertex.x , A_Vertex.y , A_Vertex.z };

	const POSITION_VERTEX& B_Vertex = Mesh.Position_Vertices[Base + (LocalCorner + 2) % 3];
	const FPVector3 B{ B_Vertex.x, B_Vertex.y, B_Vertex.z };

	FPVector3 E1 = A - P;
	FPVector3 E2 = B - P;

	FPVector3 C = Cross(E1, E2);

	return std::atan2(std::sqrt(Dot(C, C)), Dot(E1, E2));
}

bool FPAssetManager::GenerateTangents(FPMeshData& MeshData)
{
	struct FPCornerTangentData
	{
		FPVector3 Tangent{};

		float TangentSign = 1.0f;
		float Weight = 0.0f;

		bool Valid = false;
	};

	const size_t VertexCount = MeshData.Position_Vertices.size();

	// 1. 입력 데이터 검증
	if (VertexCount == 0 || VertexCount % 3 != 0) { return false; }
	if (MeshData.Normal_Vertices.size() != VertexCount || MeshData.UV_Vertices.size() != VertexCount) { return false; }
	
	//최종 Tanget 저장 공간 초기화
	MeshData.Tangent_Vertices.assign(VertexCount, TANGENT_VERTEX{});

	//삼각형 코너별 임시 데이터
	std::vector<FPCornerTangentData> CornerData(VertexCount);

	//최종 Tangent 할당 여부
	std::vector<uint8_t> Processed(VertexCount, 0);

	//모든 삼각형의 Tangent / Binormal 계산

	for (size_t i = 0; i < VertexCount; i += 3)
	{
		FPVector3 Traw{};
		FPVector3 Braw{};

		bool Success = CalculateTriangleTangent(MeshData.Position_Vertices[i],
												MeshData.Position_Vertices[i+1],
												MeshData.Position_Vertices[i+2],
			
												MeshData.UV_Vertices[i],
												MeshData.UV_Vertices[i+1],
												MeshData.UV_Vertices[i+2],
			
												Traw,
												Braw);

		if (!Success) { continue; } //퇴화 삼각형은 누적 기여 X

		//한 삼각형에 세 코너 처리
		for (size_t j = 0; j < 3; ++j)
		{
			const size_t Corner = i + j;

			const NORMAL_VERTEX& N_Vertex = MeshData.Normal_Vertices[Corner];
			FPVector3 N{ N_Vertex.nx, N_Vertex.ny, N_Vertex.nz };

			N = N.Normalize();

			//Gram - Schmidt 직교
			//Tangent를 Normal에 직교
			FPVector3 T = Traw - (N * Dot(N, Traw));

			T = T.Normalize();

			//TangentSign 계산
			float TangentSign = Dot(Cross(N, T), Braw);
			if (!std::isfinite(TangentSign) || std::fabs(TangentSign) < 1e-20f)
			{
				continue;
			}

			TangentSign = TangentSign < 0.0f ? -1.0f : 1.0f;

			//삼각형 코너 각도
			float Weight = CalculateCornerAngle(MeshData, i, j);

			if (!std::isfinite(Weight) || Weight <= 0.0f)
			{
				continue;
			}

			//코너별 임시 Tanget에 저장
			CornerData[Corner].Tangent = T;
			CornerData[Corner].TangentSign = TangentSign;
			CornerData[Corner].Weight = Weight;
			CornerData[Corner].Valid = true;
		}
	}

	//3. 원본 정점 인접 정보를 이용한 Tanget 누적
	for (size_t v = 0; v < MeshData.VertexAdjacency.size(); ++v)
	{
		const std::vector<uint32_t>& AdjacentCorners = MeshData.VertexAdjacency[v];

		for (size_t a = 0; a < AdjacentCorners.size(); ++a)
		{
			const uint32_t Seed = AdjacentCorners[a];
			
			if (Seed >= VertexCount) { return false; }
			if (Processed[Seed]) { continue; }

			//그룹별 Tangent Sign 결정
			float GroupSign = 1.0f;
			bool HasSign = false;

			//Seed와 속성이 같은 유효 코너에서 부호 검색
			for (size_t b = 0; b < AdjacentCorners.size(); ++b)
			{
				const uint32_t Candidate = AdjacentCorners[b];
				if (Candidate >= VertexCount) { return false; }
				if (Processed[Candidate] || !CornerData[Candidate].Valid) { continue; }

				if (!SameTangentAttributes(MeshData, Seed, Candidate)) { continue; }

				GroupSign = CornerData[Candidate].TangentSign;
				HasSign = true;
				break;
			}

			//같은 그룹의 Tanget 누적
			std::vector<uint32_t> GroupCorners;
			FPVector3 TangentSum{};
			FPVector3 FirstValidTangent{};
			bool HasValidTangent = false;

			for (size_t b = 0; b < AdjacentCorners.size(); ++b)
			{
				const uint32_t Candidate = AdjacentCorners[b];
				if (Processed[Candidate]) { continue; }

				//Normal / UV가 다르면 분리
				if (!SameTangentAttributes(MeshData, Seed, Candidate)) { continue; }

				//미리 Tangent Sign이 다르면 분리
				if (HasSign && CornerData[Candidate].Valid && CornerData[Candidate].TangentSign != GroupSign) { continue; }

				GroupCorners.push_back(Candidate);

				if (CornerData[Candidate].Valid)
				{
					const FPVector3& T = CornerData[Candidate].Tangent;
					const float Weight = CornerData[Candidate].Weight;

					TangentSum = TangentSum + (T * Weight);

					if (!HasValidTangent)
					{
						FirstValidTangent = T;
						HasValidTangent = true;
					}
				}
			}

			if (GroupCorners.empty())
			{
				return false;
			}

			//4. 그룹별 최종 Tanget 생성
			const NORMAL_VERTEX& N_Vertex = MeshData.Normal_Vertices[Seed];
			FPVector3 N{ N_Vertex.nx , N_Vertex.ny, N_Vertex.nz };

			N = N.Normalize();

			//누적 Tanget를 Notmal에 직교
			FPVector3 T = TangentSum - (N * Dot(N, TangentSum));

			T = T.Normalize();

			//유효하지 않은 경우
			if (T.x == 0 && T.y == 0 && T.z == 0)
			{
				if (HasValidTangent)
				{
					//유효했던 첫 번째 Tangent 사용
					T = FirstValidTangent - (N * Dot(N, FirstValidTangent));
					T = T.Normalize();
				}

				if (!HasValidTangent || ((T.x == 0 && T.y == 0) && T.z == 0))
				{
					//모든 Tanget가 유효하지 않은 경우
					//Normal 기준 대체 Tangent 생성
					FPVector3 Axis;

					if (std::fabs(N.x) < 0.9f)
					{
						Axis = { 1.0f, 0.0f, 0.0f };
					}
					else
					{
						Axis = { 0.0f, 1.0f, 0.0f };
					}

					T = Cross(Axis, N);
					T = T.Normalize();
				}
			}


			//5. 같은 그룹의 모든 코너에 Tanget 기록

			for (size_t g = 0; g < GroupCorners.size(); ++g)
			{
				const uint32_t Index = GroupCorners[g];

				TANGENT_VERTEX& Output = MeshData.Tangent_Vertices[Index];

				Output.x = T.x;
				Output.y = T.y;
				Output.z = T.z;
				Output.w = GroupSign;

				Processed[Index] = 1;
			}
		}
	}

	//6. 모든 코너가 처리되었는지 검사
	for (size_t i = 0; i < VertexCount; ++i)
	{
		if (!Processed[i])
		{
			return false;
		}
	}

	return true;
}

//ufbx_string -> std::string
std::string FPAssetManager::ConvertUfbxString(ufbx_string String)
{
	if (!String.data || String.length == 0)
	{
		return {};
	}

	return std::string(String.data, String.length);
}

// ufbx_mesh -> FPMeshData
FPMeshData FPAssetManager::ConvertUfbxMesh(const ufbx_mesh* Mesh, const ufbx_node* Node)
{
	FPMeshData Result;

	if (!Mesh || !Node)
	{
		return Result;
	}
	// 원본 정점 하나를 참조하는
	// 삼각형 코너 인덱스들의 목록
	Result.VertexAdjacency.resize(Mesh->num_vertices);

	Result.NodeName = ConvertUfbxString(Node->name);

	// 각 면을 삼각형화할 때 사용할 임시 코너 인덱스 배열
	// 삼각형 하나당 코너 인덱스 3개가 필요
	std::vector<uint32_t> TriangleCorners(Mesh->max_face_triangles * 3);

	// 삼각형화 이후 예상되는 정점 개수
	const size_t VertexCount = Mesh->num_triangles * 3;

	//메모리 재할당 감소를 위해 대략적인 정점 메모리를 미리 예약
	Result.Position_Vertices.reserve(VertexCount);
	Result.Normal_Vertices.reserve(VertexCount);
	Result.Color_Vertices.reserve(VertexCount);
	Result.UV_Vertices.reserve(VertexCount);

	//모든 면 순회
	for (const ufbx_face& Face : Mesh->faces)
	{
		//모두 삼각형으로 변환해 면에서 생성된 삼각형 개수 반환
		const uint32_t TriangleCount = ufbx_triangulate_face(TriangleCorners.data(), TriangleCorners.size(), Mesh, Face);

		//코너 개수
		const size_t CornerCount = static_cast<size_t>(TriangleCount) * 3;


		//삼각형 코너 마다 정점 생성
		for (size_t Corner = 0; Corner < CornerCount; ++Corner)
		{
			//ufbx에서 이 값은 단순 위치 정점 번호가 아니라, 면에서 사용하는 코너 인덱스
			//Position, Normal, UV, Color를 모두 같은 CornerIndex로 조회

			const uint32_t CornerIndex = TriangleCorners[Corner];

			// ufbx 원본 논리적 정점 인덱스
			const uint32_t OriginalVertexIndex = Mesh->vertex_indices[CornerIndex];

			// 엔진의 삼각형 코너 배열 인덱스
			const uint32_t ExpandedCornerIndex = static_cast<uint32_t>(Result.Position_Vertices.size());

			// 원본 정점에 연결된 코너 저장
			Result.VertexAdjacency[OriginalVertexIndex].push_back(ExpandedCornerIndex);


			//Position(Local)
			const ufbx_vec3 Position = ufbx_get_vertex_vec3(&Mesh->vertex_position, CornerIndex);

			//Position(World)
			const ufbx_vec3 WorldPosition = ufbx_transform_position(
				&Node->node_to_world,
				Position
			);

			//Normal
			ufbx_vec3 Normal = { 0.0f, 0.0f, 0.0f };

			if (Mesh->vertex_normal.exists)
			{
				const ufbx_vec3 LocalNormal =
					ufbx_get_vertex_vec3(
						&Mesh->vertex_normal,
						CornerIndex
					);

				Normal = ufbx_transform_direction(
					&Node->node_to_world,
					LocalNormal
				);

				// Normalize
				const double Length = std::sqrt(
					Normal.x * Normal.x +
					Normal.y * Normal.y +
					Normal.z * Normal.z
				);

				if (Length > 0.0)
				{
					Normal.x /= Length;
					Normal.y /= Length;
					Normal.z /= Length;
				}
			}

			//UV
			ufbx_vec2 UV = { 0.0f, 0.0f };

			if (Mesh->vertex_uv.exists)
			{
				UV = ufbx_get_vertex_vec2(&Mesh->vertex_uv, CornerIndex);
			}

			//VertexColor
			ufbx_vec4 Color = { 1.0f, 1.0f, 1.0f, 1.0f };

			if (Mesh->vertex_color.exists)
			{
				Color = ufbx_get_vertex_vec4(&Mesh->vertex_color, CornerIndex);
			}

			//엔진 정점으로 복사
			POSITION_VERTEX PositionVertex{};

			PositionVertex.x = static_cast<float>(WorldPosition.x);
			PositionVertex.y = static_cast<float>(WorldPosition.y);
			PositionVertex.z = static_cast<float>(WorldPosition.z);

			Result.Position_Vertices.push_back(PositionVertex);

			NORMAL_VERTEX NormalVertex{};

			NormalVertex.nx = static_cast<float>(Normal.x);
			NormalVertex.ny = static_cast<float>(Normal.y);
			NormalVertex.nz = static_cast<float>(Normal.z);

			Result.Normal_Vertices.push_back(NormalVertex);

			UV_VERTEX UVVertex{};

			UVVertex.u = static_cast<float>(UV.x);
			UVVertex.v = 1.0f - static_cast<float>(UV.y);

			Result.UV_Vertices.push_back(UVVertex);

			COLOR_VERTEX ColorVertex{};

			ColorVertex.r = static_cast<float>(Color.x);
			ColorVertex.g = static_cast<float>(Color.y);
			ColorVertex.b = static_cast<float>(Color.z);
			ColorVertex.a = static_cast<float>(Color.w);

			Result.Color_Vertices.push_back(ColorVertex);
		}
	}
	
	//Tangent Space 생성
	const size_t TotalVertexCount = Result.Position_Vertices.size();
	if (TotalVertexCount == 0) { return Result; }

	bool HasTangent = false;
	if (Mesh->vertex_normal.exists && Mesh->vertex_uv.exists)
	{
		HasTangent = GenerateTangents(Result);
		if (!HasTangent)
		{
			return FPMeshData{};
		}
	}

	// Index Buffer 생성
	// ufbx_generate_indices()는 memcmp()로 비교하므로
	// 정점 구조체에 패딩 바이트가 없어야 함
	static_assert(sizeof(POSITION_VERTEX) == 12);
	static_assert(sizeof(NORMAL_VERTEX) == 12);
	static_assert(sizeof(COLOR_VERTEX) == 16);
	static_assert(sizeof(UV_VERTEX) == 8);

	// 각 속성을 독립된 Vertex Stream으로 등록
	ufbx_vertex_stream VertexStreams[] =
	{
		{
			Result.Position_Vertices.data(),
			TotalVertexCount,
			sizeof(POSITION_VERTEX)
		},
		{
			Result.Normal_Vertices.data(),
			TotalVertexCount,
			sizeof(NORMAL_VERTEX)
		},
		{
			Result.Color_Vertices.data(),
			TotalVertexCount,
			sizeof(COLOR_VERTEX)
		},
		{
			Result.UV_Vertices.data(),
			TotalVertexCount,
			sizeof(UV_VERTEX)
		},
		{
			Result.Tangent_Vertices.data(),
			TotalVertexCount,
			sizeof(TANGENT_VERTEX)
		}
	};

	// 임시 Index 배열
	std::vector<uint32_t> Indices(TotalVertexCount);

	ufbx_error Error{};

	// 중복 정점 제거
	const size_t UniqueVertexCount = ufbx_generate_indices(
		VertexStreams,
		5,				
		Indices.data(),
		Indices.size(),
		nullptr,
		&Error
	);

	// 실패 처리
	if (Error.type != UFBX_ERROR_NONE ||
		UniqueVertexCount == 0)
	{
		Result.Position_Vertices.clear();
		Result.Normal_Vertices.clear();
		Result.Color_Vertices.clear();
		Result.UV_Vertices.clear();
		Result.VertexAdjacency.clear();

		return Result;
	}

	// 기존의 원본 정점 기반 인접 정보 초기화
	Result.VertexAdjacency.clear();

	// 최종 Vertex Buffer 정점 수로 재설정
	Result.VertexAdjacency.resize(UniqueVertexCount);

	// 최종 인덱스를 이용한 인접 삼각형 구축
	for (size_t i = 0; i < Indices.size(); i += 3)
	{
		const uint32_t TriangleIndex =
			static_cast<uint32_t>(i / 3);

		const uint32_t A = Indices[i];
		const uint32_t B = Indices[i + 1];
		const uint32_t C = Indices[i + 2];

		Result.VertexAdjacency[A].push_back(TriangleIndex);
		// 퇴화 삼각형으로 인한 중복 등록 방지
		if (B != A)
		{
			Result.VertexAdjacency[B].push_back(TriangleIndex);
		}

		if (C != A && C != B)
		{
			Result.VertexAdjacency[C].push_back(TriangleIndex);
		}
	}

	// --------------------------------------------------------
	// 3. 고유 정점 개수만큼 축소
	// --------------------------------------------------------

	Result.Position_Vertices.resize(UniqueVertexCount);
	Result.Normal_Vertices.resize(UniqueVertexCount);
	Result.Color_Vertices.resize(UniqueVertexCount);
	Result.UV_Vertices.resize(UniqueVertexCount);
	Result.Tangent_Vertices.resize(UniqueVertexCount);

	// ========================================================
	// 4. INDEX_32BIT 구조체로 변환
	// ========================================================

	static_assert(sizeof(unsigned long) == sizeof(uint32_t));

	const size_t FaceCount = Indices.size() / 3;

	Result.Index.reserve(FaceCount);

	for (size_t i = 0; i < Indices.size(); i += 3)
	{
		INDEX_32BIT Index{};

		Index.A = static_cast<unsigned long>(Indices[i]);
		Index.B = static_cast<unsigned long>(Indices[i + 1]);
		Index.C = static_cast<unsigned long>(Indices[i + 2]);

		Result.Index.push_back(Index);
	}

	// --------------------------------------------------------
	// 5. BoundingBox(AABB) 계산
	// --------------------------------------------------------
	if (!Result.Position_Vertices.empty())
	{
		FPVector3 Min(Result.Position_Vertices[0].x, Result.Position_Vertices[0].y, Result.Position_Vertices[0].z);
		FPVector3 Max = Min;

		for (const POSITION_VERTEX& PositionVertex : Result.Position_Vertices)
		{
			Min.x = (PositionVertex.x < Min.x) ? PositionVertex.x : Min.x;
			Min.y = (PositionVertex.y < Min.y) ? PositionVertex.y : Min.y;
			Min.z = (PositionVertex.z < Min.z) ? PositionVertex.z : Min.z;

			Max.x = (PositionVertex.x > Max.x) ? PositionVertex.x : Max.x;
			Max.y = (PositionVertex.y > Max.y) ? PositionVertex.y : Max.y;
			Max.z = (PositionVertex.z > Max.z) ? PositionVertex.z : Max.z;
		}

		Result.BoundingBox.Min = Min;
		Result.BoundingBox.Max = Max;
	}

	return Result;

}

////////////////////////////
//
// StaticMesh
//
FPStaticMesh* FPAssetManager::GetStaticMesh(const std::string& StaticMeshName)
{
	FPStaticMeshData StaticMeshData = LoadedStaticMeshData[StaticMeshName];
	FPStaticMesh* StaticMesh = new FPStaticMesh(StaticMeshData.Name, StaticMeshData.NodeName);

	for (SOCKET_TRANSFORM& Socket : StaticMeshData.Sockets)
	{
		FTransform SocketTransform;
		SocketTransform.Location.x = Socket.Location_x;
		SocketTransform.Location.y = Socket.Location_y;
		SocketTransform.Location.z = Socket.Location_z;

		SocketTransform.Rotation.x = Socket.Rotation_x;
		SocketTransform.Rotation.y = Socket.Rotation_y;
		SocketTransform.Rotation.z = Socket.Rotation_z;

		SocketTransform.Scale.x = Socket.Scale_x;
		SocketTransform.Scale.y = Socket.Scale_y;
		SocketTransform.Scale.z = Socket.Scale_Z;
		
		StaticMesh->AddSocketData(Socket.SocketName, SocketTransform);
	}

	FPMaterialInterface* Material = MakeMaterial(StaticMeshData.MaterialName);
	StaticMesh->SetMaterial(Material);
	StaticMesh->SetStencilRefValue(StaticMeshData.StencilRefValue);
	StaticMesh->SetCustomDepthStencil(StaticMeshData.bCustomDepthStencil);

	//Mesh의 BoundingBox(AABB)를 StaticMesh에 반영
	FPMeshData& MeshData = GetMeshData(StaticMeshData.NodeName);
	StaticMesh->SetBoundingBox(MeshData.BoundingBox);

	return StaticMesh;
}

bool FPAssetManager::MakeRendererSharedStaticMesh()
{
	//Renderer 가 공용으로 쓰는 StaticMesh 목록 (새로 필요하면 여기에 추가)
	const std::string SharedNames[] =
	{
		FPDefaultAssetName::StaticMesh_Plane,	//EffectRenderPass 의 Billboard Quad
	};

	bool bAllReady = true;
	for (const std::string& Name : SharedNames)
	{
		if (RendererSharedStaticMesh.count(Name) > 0) continue;

		//GetStaticMesh 는 데이터가 없으면 빈 항목을 만들어 버리므로 먼저 확인
		if (!HasStaticMeshData(Name) || !HasMeshData(GetStaticMeshData(Name).NodeName))
		{
			std::cout << "[FPAssetManager] Renderer 공용 StaticMesh 를 만들 데이터가 없습니다 : " << Name << "\n";
			bAllReady = false;
			continue;
		}

		RendererSharedStaticMesh[Name] = GetStaticMesh(Name);
	}

	return bAllReady;
}

FPStaticMesh* FPAssetManager::GetRendererSharedStaticMesh(const std::string& StaticMeshName) const
{
	auto Iter = RendererSharedStaticMesh.find(StaticMeshName);
	return Iter != RendererSharedStaticMesh.end() ? Iter->second : nullptr;
}

void FPAssetManager::ReleaseRendererSharedStaticMesh()
{
	for (auto& Pair : RendererSharedStaticMesh) delete Pair.second;

	RendererSharedStaticMesh.clear();
}

FPStaticMeshData& FPAssetManager::GetStaticMeshData(const std::string& StaticMeshName)
{
	auto Iter = LoadedStaticMeshData.find(StaticMeshName);
	if (Iter != LoadedStaticMeshData.end())
	{
		return Iter->second;
	}

	return LoadedStaticMeshData[StaticMeshName];
}

void FPAssetManager::AddStaticMeshData(const std::string& StaticMeshName, FPStaticMeshData* StaticMeshData)
{
	//StaticMeshName 이 StaticMeshData->Name 을 참조해 올 수 있으므로, 데이터를 이동하기 전에 이름을 복사해 둠
	const std::string NewName = StaticMeshName;

	LoadedStaticMeshData[NewName] = std::move(*StaticMeshData);

	//비동기 Loading 이 FBX Task 를 만들 수 있도록 새 StaticMesh 이름을 기록
	PendingStaticMeshNames.push_back(NewName);
}

bool FPAssetManager::HasStaticMeshData(const std::string& StaticMeshName)
{
	if (LoadedStaticMeshData.count(StaticMeshName) > 0)
	{
		return true;
	}

	return false;
}

////////////////////////////
//
// Texture
//

FPTextureData& FPAssetManager::GetTextureData(const std::string& TextureName)
{
	auto Iter = this->TextureData.find(TextureName);
	if (Iter != this->TextureData.end())
	{
		return Iter->second;
	}

	return this->TextureData[TextureName];
}

void FPAssetManager::AddTextureData(const std::string& TextureName, FPTextureData& TextureData)
{
	this->TextureData[TextureName] = TextureData;
}

bool FPAssetManager::HasTextureData(const std::string& TextureName)
{
	auto Iter = TextureData.find(TextureName);
	return Iter != TextureData.end() && Iter->second.ShaderResourceView != nullptr;
}

std::string FPAssetManager::MakeTextureFilePath(const FPTextureInfo& TextureInfo)
{
	if (TextureInfo.Owner == AssetOwner::Engine)
	{
		return FPPathManager::Get().GetEngineAssetPath("TextureResource/" + TextureInfo.Path);
	}

	return FPPathManager::Get().GetAssetPath("TextureResource/" + TextureInfo.Path);
}

//Texture Worker : 기존 DDS FromFile 과 같은 옵션으로 Worker Thread 에서 GPU Texture(SRV) 까지 만듦 (Immediate Context 를 쓰지 않음)
void FPAssetManager::CreateTextureOnWorker(const std::string& FilePath, const std::string& Type, bool bCubeMap, FPTextureCpuData& OutData)
{
	OutData = FPTextureCpuData{};

	//WIC 는 Mip 자동 생성에 Immediate Context 가 필요하므로 Main Thread 가 처리
	if (Type != "DDS") return;

	//Mip 이 없는 무압축 DDS 도 같은 이유로 Main Thread 가 처리 (헤더를 읽지 못해도 안전하게 Main Thread 로)
	bool bNeedsContext = true;
	std::string HeaderError;
	if (!DdsNeedsImmediateContext(FilePath, bNeedsContext, HeaderError) || bNeedsContext) return;

	void* ShaderResourceView = nullptr;
	if (SUCCEEDED(RenderingDevice::GetRenderingDevice().CreateDDSTextureFromFileNoContext(FilePath, bCubeMap, &ShaderResourceView)) && ShaderResourceView != nullptr)
	{
		OutData.Kind = FPTextureCpuData::EKind::GpuReady;
		OutData.ShaderResourceView = ShaderResourceView;
	}
}

void FPAssetManager::AddPrecreatedTexture(const std::string& TextureName, void* ShaderResourceView)
{
	auto Iter = PrecreatedTextureSRV.find(TextureName);
	if (Iter != PrecreatedTextureSRV.end()) ReleaseVoidCOM(Iter->second);

	PrecreatedTextureSRV[TextureName] = ShaderResourceView;
}

void FPAssetManager::DiscardPrecreatedTextures()
{
	for (auto& Pair : PrecreatedTextureSRV) ReleaseVoidCOM(Pair.second);
	PrecreatedTextureSRV.clear();
}

bool FPAssetManager::MakeTexture(FPTextureInfo& TextureInfo)
{
	//이 시점에서 Texture를 만들어서 넘김
	FPTextureData Data;

	std::string TextureResourcePath = MakeTextureFilePath(TextureInfo);

	//Texture Worker 가 이미 GPU Texture 를 만들어 두었으면 그것을 가져와 등록만 함. 없으면 아래 기존 경로로 파일에서 직접 만듦
	bool bCreated = false;

	auto PrecreatedIter = PrecreatedTextureSRV.find(TextureInfo.Name);
	if (PrecreatedIter != PrecreatedTextureSRV.end())
	{
		Data.ShaderResourceView = PrecreatedIter->second;
		PrecreatedTextureSRV.erase(PrecreatedIter);
		bCreated = (Data.ShaderResourceView != nullptr);
	}

	if (!bCreated && TextureInfo.Type == "WIC")
	{
		if (TextureInfo.CubeMap)
		{
			RenderingDevice::GetRenderingDevice().CreateWICCubeTextureFromFile(TextureResourcePath, &Data.ShaderResourceView);
		}
		else
		{
			RenderingDevice::GetRenderingDevice().CreateWICTextureFromFile(TextureResourcePath, &Data.ShaderResourceView);
		}
	}

	if (!bCreated && TextureInfo.Type == "DDS")
	{
		if (TextureInfo.CubeMap)
		{
			RenderingDevice::GetRenderingDevice().CreateDDSCubeTextureFromFile(TextureResourcePath, &Data.ShaderResourceView);
		}
		else
		{
			RenderingDevice::GetRenderingDevice().CreateDDSTextureFromFile(TextureResourcePath, &Data.ShaderResourceView);
		}
	}

	// 텍스처 파일을 못 찾는 등 로드가 실패하면 등록하지 않음
	if (Data.ShaderResourceView == nullptr)
	{
		std::cout << "[FPAssetManager] Texture 생성 실패 : " << TextureInfo.Name << " (" << TextureResourcePath << ")\n";
		return false;
	}

	RenderingDevice::GetRenderingDevice().GetTextureDesc(Data.ShaderResourceView, &Data.TextureDESC);

	auto OldTexture = this->TextureData.find(TextureInfo.Name);
	if (OldTexture != this->TextureData.end())
	{
		ReleaseVoidCOM(OldTexture->second.ShaderResourceView);
		delete static_cast<D3D11_TEXTURE2D_DESC*>(OldTexture->second.TextureDESC);
	}

	AddTextureData(TextureInfo.Name, Data);
	return true;
}

FPTextureArrayData& FPAssetManager::GetTextureArrayData(const std::string& TextureArrayName)
{
	auto Iter = this->TextureArrayData.find(TextureArrayName);
	if (Iter != this->TextureArrayData.end())
	{
		return Iter->second;
	}

	return this->TextureArrayData[TextureArrayName];
}

void FPAssetManager::AddTextureArrayData(const std::string& TextureArrayName, FPTextureArrayData& TextureArrayData)
{
	this->TextureArrayData[TextureArrayName] = TextureArrayData;
}

bool FPAssetManager::HasTextureArrayData(const std::string& TextureArrayName)
{
	auto Iter = TextureArrayData.find(TextureArrayName);
	return Iter != TextureArrayData.end() && Iter->second.TextureArraySRV != nullptr;
}

bool FPAssetManager::MakeTextureArray(FPTextureArrayInfo& TextureInfo)
{
	FPTextureArrayData Data;

	//1. Texture Array 기본 속성이 적합한지 판단
	if (TextureInfo.ArraySize == 0 || TextureInfo.ArraySize != TextureInfo.SourceTextures.size() || TextureInfo.ArraySize > 2048)
	{
		std::cout << "배열 크기가 0이거나 배열크기가 텍스처 배열 최대개수(2048)를 초과했거나 배열 크기와 리소스 개수 불일치!" << "\n";
		return false;
	}

	//2. 해상도 범위 체크
	if (TextureInfo.Width <= 0 || TextureInfo.Height <= 0 || TextureInfo.Width > 16384 || TextureInfo.Height > 16384)
	{
		std::cout << "해상도 범위 오류 under 0 or over 16384" << "\n";
		return false;
	}

	//원본 텍스처 배열 보관
	std::vector<void*> CheckTexture;
	std::vector<UINT> TextureMiplevels;
	std::vector<void*> TextureSources;
	void* BaseDesc = nullptr;
	void* BaseSRVDesc = nullptr;
	UINT MinMaplevels;

	//Texture Data에서 Resource를 찾아서 TextureSources 배열에 넣음 (가능한 경우인지 체크 + 최소 Mip level을 찾음)
	for (UINT i = 0; i < TextureInfo.ArraySize; ++i)
	{
		CheckTexture.push_back(GetTextureData(TextureInfo.SourceTextures[i]).ShaderResourceView);
	}

	const HRESULT CheckResult = RenderingDevice::GetRenderingDevice().CheckTextureArrayData(TextureInfo.Width, TextureInfo.Height, &CheckTexture, &TextureMiplevels ,&TextureSources, &MinMaplevels, &BaseDesc, &BaseSRVDesc);
	if (FAILED(CheckResult)) return false;

	//Texture2DArray 생성
	const HRESULT CreateResult = RenderingDevice::GetRenderingDevice().CreateTextureArray2D(TextureInfo.Width, TextureInfo.Height, TextureInfo.ArraySize , &TextureSources, &TextureMiplevels ,BaseDesc, BaseSRVDesc, MinMaplevels,  &Data.TextureArraySRV);

	//CheckTextureArrayData 가 new 로 만든 기준 정보 해제
	delete static_cast<D3D11_TEXTURE2D_DESC*>(BaseDesc);
	delete static_cast<D3D11_SHADER_RESOURCE_VIEW_DESC*>(BaseSRVDesc);

	if (FAILED(CreateResult)) return false;

	auto OldArray = this->TextureArrayData.find(TextureInfo.Name);
	if (OldArray != this->TextureArrayData.end()) ReleaseVoidCOM(OldArray->second.TextureArraySRV);

	AddTextureArrayData(TextureInfo.Name, Data);
	return true;
}

StructuredBufferDataInfo& FPAssetManager::GetStructuredBufferDataInfo(const std::string& Name)
{
	auto Iter = LoadedStructuredBufferDataInfo.find(Name);
	if (Iter != LoadedStructuredBufferDataInfo.end())
	{
		return Iter->second;
	}

	return LoadedStructuredBufferDataInfo[Name];
}

void FPAssetManager::AddStructuredBufferDataInfo(const std::string& Name, StructuredBufferDataInfo& Info)
{
	this->LoadedStructuredBufferDataInfo[Name] = Info;
}

bool FPAssetManager::HasStructuredBufferDataInfo(const std::string& Name)
{
	if (LoadedStructuredBufferDataInfo.count(Name) > 0)
	{
		return true;
	}

	return false;
}

FPStructuredBufferData& FPAssetManager::GetStructuredBufferData(const std::string& Name)
{
	auto Iter = StructuredBufferData.find(Name);
	if (Iter != StructuredBufferData.end())
	{
		return Iter->second;
	}

	return StructuredBufferData[Name];
}

void FPAssetManager::AddStructuredBufferData(const std::string& Name, FPStructuredBufferData& Data)
{
	this->StructuredBufferData[Name] = Data;
}

bool FPAssetManager::HasStructuredBufferData(const std::string& Name)
{
	auto Iter = StructuredBufferData.find(Name);
	return Iter != StructuredBufferData.end() && Iter->second.Buffer != nullptr && Iter->second.ShaderResourceView != nullptr;
}

bool FPAssetManager::MakeStructuredBuffer(const std::string& Name, void* BufferData, unsigned int StructureByteStride, unsigned int ElementCount)
{
	//같은 이름으로 매 Batch/매 프레임 호출되는 Instance Buffer 는 Capacity 가 충분하면 기존 Buffer 를 재사용하고 내용만 갱신함
	//(Buffer 와 SRV 를 매번 해제 · 재생성하는 CPU 비용을 줄임). Element 크기가 다르거나 Capacity 가 부족할 때만 다시 만듦
	//ElementCount 는 이번에 필요한 실제 Instance 개수 : Draw 에는 Capacity 가 아니라 이 개수를 전달해야 함
	if (HasStructuredBufferData(Name) && HasStructuredBufferDataInfo(Name))
	{
		FPStructuredBufferData& OldData = GetStructuredBufferData(Name);
		StructuredBufferDataInfo& OldInfo = GetStructuredBufferDataInfo(Name);

		if (OldData.Buffer != nullptr && OldData.ShaderResourceView != nullptr && OldInfo.StructureByteStride == StructureByteStride && OldInfo.ElementCount >= ElementCount)
		{
			if (BufferData != nullptr && ElementCount > 0)
			{
				return SUCCEEDED(RenderingDevice::GetRenderingDevice().UpdateStructuredBuffer(OldData.Buffer, BufferData, StructureByteStride * ElementCount));
			}
			return true;
		}
	}

	//Capacity 는 필요한 개수보다 넉넉하게 (2의 거듭제곱) : 다음 프레임에 Instance 가 조금 늘어도 다시 만들지 않도록 함
	unsigned int Capacity = 16;
	while (Capacity < ElementCount) Capacity <<= 1;

	FPStructuredBufferData Data;

	//Buffer 와 SRV 가 모두 만들어진 경우에만 교체 (실패하면 기존 것을 그대로 둠)
	bool bSuccess = SUCCEEDED(RenderingDevice::GetRenderingDevice().CreateStructuredBuffer(nullptr, StructureByteStride, Capacity, &Data.Buffer))
		&& SUCCEEDED(RenderingDevice::GetRenderingDevice().CreateStructuredBufferSRV(Data.Buffer, Capacity, &Data.ShaderResourceView));

	if (bSuccess && BufferData != nullptr && ElementCount > 0)
	{
		bSuccess = SUCCEEDED(RenderingDevice::GetRenderingDevice().UpdateStructuredBuffer(Data.Buffer, BufferData, StructureByteStride * ElementCount));
	}

	if (!bSuccess)
	{
		ReleaseVoidCOM(Data.ShaderResourceView);
		ReleaseVoidCOM(Data.Buffer);
		return false;
	}

	auto OldBuffer = StructuredBufferData.find(Name);
	if (OldBuffer != StructuredBufferData.end())
	{
		ReleaseVoidCOM(OldBuffer->second.ShaderResourceView);
		ReleaseVoidCOM(OldBuffer->second.Buffer);
	}

	AddStructuredBufferData(Name, Data);

	StructuredBufferDataInfo Info;
	Info.StructureByteStride = StructureByteStride;
	Info.ElementCount = Capacity;
	AddStructuredBufferDataInfo(Name, Info);
	return true;
}

//사용하는 쪽에서 호출 : 이름에 해당하는 데이터가 없으면 생성하고, 있으면 만들어 놓은 데이터를 그대로 사용
FPStructuredBufferData& FPAssetManager::GetOrCreateStructuredBufferData(const std::string& Name, void* BufferData, unsigned int StructureByteStride, unsigned int ElementCount)
{
	if (!HasStructuredBufferData(Name))
	{
		MakeStructuredBuffer(Name, BufferData, StructureByteStride, ElementCount);
	}

	return GetStructuredBufferData(Name);
}

////////////////////////////
//
// Texture Info
//
FPTextureInfo& FPAssetManager::GetTextureInfoData(const std::string& TextureName)
{
	auto Iter = this->LoadedTextureData.find(TextureName);
	if (Iter != this->LoadedTextureData.end())
	{
		return Iter->second;
	}

	return this->LoadedTextureData[TextureName];
}

void FPAssetManager::AddTextureInfoData(const std::string& TextureName, FPTextureInfo& TextureData)
{
	this->LoadedTextureData[TextureName] = TextureData;

	//비동기 Loading 이 Texture Task 를 만들 수 있도록 새 Texture 이름을 기록
	PendingTextureNames.push_back(TextureName);
}

bool FPAssetManager::HasTextureInfoData(const std::string& TextureName)
{
	if (LoadedTextureData.count(TextureName) > 0)
	{
		return true;
	}

	return false;
}

////////////////////////////
//
// Texture Array Info
//
FPTextureArrayInfo& FPAssetManager::GetTextureArrayInfoData(const std::string& TextureArrayName)
{
	auto Iter = this->LoadedTextureArrayData.find(TextureArrayName);
	if (Iter != this->LoadedTextureArrayData.end())
	{
		return Iter->second;
	}

	return this->LoadedTextureArrayData[TextureArrayName];
}

void FPAssetManager::AddTextureArrayInfoData(const std::string& TextureArrayName, FPTextureArrayInfo& TextureArrayData)
{
	this->LoadedTextureArrayData[TextureArrayName] = TextureArrayData;
}

bool FPAssetManager::HasTextureArrayInfoData(const std::string& TextureArrayName)
{
	if (LoadedTextureArrayData.count(TextureArrayName) > 0)
	{
		return true;
	}

	return false;
}

FPRenderTargetTexture2DInfo& FPAssetManager::GetRenderTargetTexture2DInfoData(const std::string& RenderTargetTexture2DName)
{
	auto Iter = LoadedRenderTargetTexture2DData.find(RenderTargetTexture2DName);
	if (Iter != LoadedRenderTargetTexture2DData.end())
	{
		return Iter->second;
	}

	return LoadedRenderTargetTexture2DData[RenderTargetTexture2DName];
}

void FPAssetManager::AddRenderTargetTexture2DData(const std::string& RenderTargetTexture2DName, FPRenderTargetTexture2DInfo& RenderTargetTexture2DData)
{
	this->LoadedRenderTargetTexture2DData[RenderTargetTexture2DName] = RenderTargetTexture2DData;
}

bool FPAssetManager::HasRenderTargetTexture2DData(const std::string& RenderTargetTexture2DName)
{
	if (LoadedRenderTargetTexture2DData.count(RenderTargetTexture2DName) > 0)
	{
		return true;
	}

	return false;
}

FPRenderTargetData& FPAssetManager::GetRenderTargetData(const std::string& RenderTargetName)
{
	auto Iter = RenderTargetData.find(RenderTargetName);
	if (Iter != RenderTargetData.end())
	{
		return Iter->second;
	}

	return RenderTargetData[RenderTargetName];
}

void FPAssetManager::AddRenderTargetData(const std::string& RenderTargetName, FPRenderTargetData& RenderTargetData)
{
	this->RenderTargetData[RenderTargetName] = RenderTargetData;
}

bool FPAssetManager::HasRenderTargetData(const std::string& RenderTargetName)
{
	auto Iter = RenderTargetData.find(RenderTargetName);
	return Iter != RenderTargetData.end() && Iter->second.RenderTargetView != nullptr && Iter->second.ShaderResourceView != nullptr;
}

FPRenderTargetTexture2DInfo& FPAssetManager::GetBuiltInRenderTargetTexture2DInfoData(const std::string& RenderTargetTexture2DName)
{
	auto Iter = LoadedBuiltInRenderTargetTexture2DData.find(RenderTargetTexture2DName);
	if (Iter != LoadedBuiltInRenderTargetTexture2DData.end())
	{
		return Iter->second;
	}

	return LoadedBuiltInRenderTargetTexture2DData[RenderTargetTexture2DName];
}

void FPAssetManager::AddBuiltInRenderTargetTexture2DData(const std::string& RenderTargetTexture2DName, FPRenderTargetTexture2DInfo& RenderTargetTexture2DData)
{
	this->LoadedBuiltInRenderTargetTexture2DData[RenderTargetTexture2DName] = RenderTargetTexture2DData;
}

bool FPAssetManager::HasBuiltInRenderTargetTexture2DData(const std::string& RenderTargetTexture2DName)
{
	if (LoadedBuiltInRenderTargetTexture2DData.count(RenderTargetTexture2DName) > 0)
	{
		return true;
	}

	return false;
}

bool FPAssetManager::MakeRenderTarget(FPRenderTargetTexture2DInfo& RenderTargetInfo)
{
	RenderingDevice& Device = RenderingDevice::GetRenderingDevice();
	FPRenderTargetData NewData;

	//Texture · Resolve Texture · RTV · SRV 가 모두 성공해야 등록
	const bool bSuccess = SUCCEEDED(Device.CreateRTTex(RenderTargetInfo.SizeX, RenderTargetInfo.SizeY, RenderTargetInfo.MSAA, RenderTargetInfo.MipMap, RenderTargetInfo.RenderTragetFormat, &NewData.Texture, &NewData.ResolveTexture))
		&& SUCCEEDED(Device.CreateRTView(RenderTargetInfo.RenderTragetFormat, RenderTargetInfo.MSAA, NewData.Texture, &NewData.RenderTargetView))
		&& SUCCEEDED(Device.CreateRTSRView(RenderTargetInfo.RenderTragetFormat, NewData.ResolveTexture, &NewData.ShaderResourceView));

	if (!bSuccess)
	{
		ReleaseRenderTargetResource(NewData);
		std::cout << "[FPAssetManager] RenderTarget 생성 실패 : " << RenderTargetInfo.Name << "\n";
		return false;
	}

	//새 자원이 모두 만들어진 뒤에 기존 자원 해제
	ReleaseRenderTarget(RenderTargetInfo.Name);
	RenderTargetData[RenderTargetInfo.Name] = NewData;
	return true;
}

void FPAssetManager::ReleaseRenderTarget(const std::string& RenderTargetName)
{
	auto Iter = RenderTargetData.find(RenderTargetName);
	if (Iter == RenderTargetData.end()) return;

	ReleaseRenderTargetResource(Iter->second);
	RenderTargetData.erase(Iter);
}

bool FPAssetManager::MakeBuiltInRenderTarget(FPRenderTargetTexture2DInfo& RenderTargetInfo)
{
	//해상도가 바뀔 때마다 크기를 다시 계산한다
	if (HasGameSettingData())
	{
		RenderTargetInfo.SizeX = static_cast<unsigned int>(GameSettingData->Width * RenderTargetInfo.ScaleX);
		RenderTargetInfo.SizeY = static_cast<unsigned int>(GameSettingData->Height * RenderTargetInfo.ScaleY);
	}

	//MSAA는 항상 FPGameProjectSetting과 동일하다 (바뀌어도 다시 맞춤)
	FPGameProjectSetting* GameProjectSetting = static_cast<FPGameProjectSetting*>(FPGameInstance::Get().GetGameProjectSetting());
	RenderTargetInfo.MSAA = GameProjectSetting->GetMSAA();

	return MakeRenderTarget(RenderTargetInfo);
}

FPMipChainRenderTargetTexture2DInfo& FPAssetManager::GetMipChainRenderTargetTexture2DInfoData(const std::string& RenderTargetTexture2DName)
{
	auto Iter = LoadedMipChainRenderTargetTexture2DData.find(RenderTargetTexture2DName);
	if (Iter != LoadedMipChainRenderTargetTexture2DData.end())
	{
		return Iter->second;
	}

	return LoadedMipChainRenderTargetTexture2DData[RenderTargetTexture2DName];
}

void FPAssetManager::AddMipChainRenderTargetTexture2DData(const std::string& RenderTargetTexture2DName, FPMipChainRenderTargetTexture2DInfo& RenderTargetTexture2DData)
{
	this->LoadedMipChainRenderTargetTexture2DData[RenderTargetTexture2DName] = RenderTargetTexture2DData;
}

bool FPAssetManager::HasMipChainRenderTargetTexture2DData(const std::string& RenderTargetTexture2DName)
{
	if (LoadedMipChainRenderTargetTexture2DData.count(RenderTargetTexture2DName) > 0)
	{
		return true;
	}

	return false;
}

FPMipChainRenderTargetData& FPAssetManager::GetMipChainRenderTargetData(const std::string& RenderTargetName)
{
	auto Iter = MipChainRenderTargetData.find(RenderTargetName);
	if (Iter != MipChainRenderTargetData.end())
	{
		return Iter->second;
	}

	return MipChainRenderTargetData[RenderTargetName];
}

void FPAssetManager::AddMipChainRenderTargetData(const std::string& RenderTargetName, FPMipChainRenderTargetData& RenderTargetData)
{
	this->MipChainRenderTargetData[RenderTargetName] = RenderTargetData;
}

bool FPAssetManager::HasMipChainRenderTargetData(const std::string& RenderTargetName)
{
	auto Iter = MipChainRenderTargetData.find(RenderTargetName);
	return Iter != MipChainRenderTargetData.end() && Iter->second.Texture != nullptr && Iter->second.ShaderResourceView != nullptr;
}

bool FPAssetManager::MakeMipChainRenderTarget(FPMipChainRenderTargetTexture2DInfo& RenderTargetInfo)
{
	std::string& Name = RenderTargetInfo.Name;
	unsigned int SizeX = RenderTargetInfo.SizeX;
	unsigned int SizeY = RenderTargetInfo.SizeY;
	FPRenderTargetFormat RenderTargetFormat = RenderTargetInfo.RenderTragetFormat;
	unsigned int MipCount = RenderTargetInfo.MipCount;

	RenderingDevice& Device = RenderingDevice::GetRenderingDevice();
	FPMipChainRenderTargetData NewData;

	bool bSuccess = SUCCEEDED(Device.CreateMipChainRTTex(SizeX, SizeY, MipCount, RenderTargetFormat, &NewData.Texture));

	//밉 레벨마다 RTV를 하나씩 만들고, 전체 밉을 보는 SRV는 하나만 만듦
	NewData.MipRenderTargetViews.resize(MipCount);
	for (unsigned int MipIndex = 0; bSuccess && MipIndex < MipCount; ++MipIndex)
	{
		bSuccess = SUCCEEDED(Device.CreateRTView(RenderTargetFormat, 1, NewData.Texture, &NewData.MipRenderTargetViews[MipIndex], MipIndex));
	}
	bSuccess = bSuccess && SUCCEEDED(Device.CreateRTSRView(RenderTargetFormat, NewData.Texture, &NewData.ShaderResourceView));

	if (!bSuccess)
	{
		ReleaseMipChainResource(NewData);
		std::cout << "[FPAssetManager] Mip Chain RenderTarget 생성 실패 : " << Name << "\n";
		return false;
	}

	//이름이 중복되면 새 자원이 만들어진 뒤에 기존 자원 해제 (MakeRenderTarget과 동일한 정책)
	auto OldData = MipChainRenderTargetData.find(Name);
	if (OldData != MipChainRenderTargetData.end()) ReleaseMipChainResource(OldData->second);

	MipChainRenderTargetData[Name] = NewData;
	return true;
}

void FPAssetManager::RequestIBLBake(std::string SourceSphereMap, std::string IrradianceMapName, std::string PrefilteredMapName)
{
	//이미 같은 요청이 큐에 쌓여 있으면 중복으로 굽지 않음 (Device 복구 중 재요청과 일반 요청이 겹칠 수 있음)
	for (const FPPendingIBLBakeRequest& Pending : PendingIBLBakeRequests)
	{
		if (Pending.IrradianceMapName == IrradianceMapName && Pending.PrefilteredMapName == PrefilteredMapName)
		{
			return;
		}
	}

	//이미 구워져 있으면 재사용 (큐에 다시 넣지 않음)
	if (HasRenderTargetData(IrradianceMapName) && HasMipChainRenderTargetData(PrefilteredMapName))
	{
		return;
	}

	FPPendingIBLBakeRequest Request;
	Request.SourceSphereMap = SourceSphereMap;
	Request.IrradianceMapName = IrradianceMapName;
	Request.PrefilteredMapName = PrefilteredMapName;
	PendingIBLBakeRequests.push_back(Request);
}

std::vector<FPPendingIBLBakeRequest> FPAssetManager::ConsumePendingIBLBakeRequests()
{
	std::vector<FPPendingIBLBakeRequest> Result = PendingIBLBakeRequests;
	PendingIBLBakeRequests.clear();
	return Result;
}

bool FPAssetManager::HasLoadedBRDFLUT(const std::string& Name)
{
	if (LoadedBRDFLUT.count(Name) > 0)
	{
		return true;
	}

	return false;
}

std::string& FPAssetManager::GetLoadedBRDFLUT(const std::string& Name)
{
	auto Iter = LoadedBRDFLUT.find(Name);
	if (Iter != LoadedBRDFLUT.end())
	{
		return Iter->second;
	}

	return LoadedBRDFLUT[Name];
}

void FPAssetManager::AddLoadedBRDFLUT(const std::string& Name)
{
	this->LoadedBRDFLUT[Name] = Name;
}

bool FPAssetManager::HasLoadedIrradianceMap(const std::string& Name)
{
	if (LoadedIrradianceMap.count(Name) > 0)
	{
		return true;
	}

	return false;
}

std::string& FPAssetManager::GetLoadedIrradianceMap(const std::string& Name)
{
	auto Iter = LoadedIrradianceMap.find(Name);
	if (Iter != LoadedIrradianceMap.end())
	{
		return Iter->second;
	}

	return LoadedIrradianceMap[Name];
}

void FPAssetManager::AddLoadedIrradianceMap(const std::string& Name, const std::string& SourceSphereMap)
{
	this->LoadedIrradianceMap[Name] = SourceSphereMap;
}

bool FPAssetManager::HasLoadedPrefilteredMap(const std::string& Name)
{
	if (LoadedPrefilteredMap.count(Name) > 0)
	{
		return true;
	}

	return false;
}

std::string& FPAssetManager::GetLoadedPrefilteredMap(const std::string& Name)
{
	auto Iter = LoadedPrefilteredMap.find(Name);
	if (Iter != LoadedPrefilteredMap.end())
	{
		return Iter->second;
	}

	return LoadedPrefilteredMap[Name];
}

void FPAssetManager::AddLoadedPrefilteredMap(const std::string& Name, const std::string& SourceSphereMap)
{
	this->LoadedPrefilteredMap[Name] = SourceSphereMap;
}

FPDepthStencilInfo& FPAssetManager::GetDepthStencilInfoData(const std::string& DepthStencilName)
{
	auto Iter = LoadedDepthStencilData.find(DepthStencilName);
	if (Iter != LoadedDepthStencilData.end())
	{
		return Iter->second;
	}

	return LoadedDepthStencilData[DepthStencilName];
}

void FPAssetManager::AddDepthStencilInfoData(const std::string& DepthStencilName, FPDepthStencilInfo& DepthStencilyData)
{
	this->LoadedDepthStencilData[DepthStencilName] = DepthStencilyData;
}

bool FPAssetManager::HasDepthStencilInfoData(const std::string& DepthStencilName)
{
	if (LoadedDepthStencilData.count(DepthStencilName) > 0)
	{
		return true;
	}

	return false;
}

FPDepthStencilData& FPAssetManager::GetDepthStencilData(const std::string& DepthStencilName)
{
	auto Iter = DepthStencilData.find(DepthStencilName);
	if (Iter != DepthStencilData.end())
	{
		return Iter->second;
	}

	return DepthStencilData[DepthStencilName];
}

void FPAssetManager::AddDepthStencilData(const std::string& DepthStencilName, FPDepthStencilData& TextureData)
{
	this->DepthStencilData[DepthStencilName] = TextureData;
}

bool FPAssetManager::HastDepthStencilData(const std::string& DepthStencilName)
{
	auto Iter = DepthStencilData.find(DepthStencilName);
	return Iter != DepthStencilData.end() && Iter->second.DepthStencilView != nullptr;
}

FPDepthStencilInfo& FPAssetManager::GetBuiltInDepthStencilInfoData(const std::string& DepthStencilName)
{
	auto Iter = LoadedBuiltInDepthStencilData.find(DepthStencilName);
	if (Iter != LoadedBuiltInDepthStencilData.end())
	{
		return Iter->second;
	}

	return LoadedBuiltInDepthStencilData[DepthStencilName];
}

void FPAssetManager::AddBuiltInDepthStencilInfoData(const std::string& DepthStencilName, FPDepthStencilInfo& DepthStencilyData)
{
	this->LoadedBuiltInDepthStencilData[DepthStencilName] = DepthStencilyData;
}

bool FPAssetManager::HasBuiltInDepthStencilInfoData(const std::string& DepthStencilName)
{
	if (LoadedBuiltInDepthStencilData.count(DepthStencilName) > 0)
	{
		return true;
	}

	return false;
}

bool FPAssetManager::MakeDepthStencil(FPDepthStencilInfo& DepthStecilInfo)
{
	RenderingDevice& Device = RenderingDevice::GetRenderingDevice();
	FPDepthStencilData NewData;

	bool bSuccess = SUCCEEDED(Device.CreateDepthStencilTexture(DepthStecilInfo.SizeX, DepthStecilInfo.SizeY, DepthStecilInfo.MSAA, DepthStecilInfo.ShaderResource, DepthStecilInfo.DepthStencilFormat, &NewData.Texture))
		&& SUCCEEDED(Device.CreateDepthStencilView(DepthStecilInfo.DepthStencilFormat, DepthStecilInfo.MSAA, NewData.Texture, &NewData.DepthStencilView))
		&& SUCCEEDED(Device.CreateDepthStencilSRView(DepthStecilInfo.DepthStencilFormat, DepthStecilInfo.ShaderResource, DepthStecilInfo.MSAA, NewData.Texture, &NewData.ShaderResourceView))
		&& SUCCEEDED(Device.CreateDepthStencilStencilSRView(DepthStecilInfo.DepthStencilFormat, DepthStecilInfo.ShaderResource, DepthStecilInfo.MSAA, NewData.Texture, &NewData.StencilShaderResourceView));

	if (bSuccess)
	{
		//읽기 전용 DSV 는 Stencil 이 있는 Format 의 Decal Stencil Test 에서 필요. Stencil 이 없는 Format 은 실패해도 사용 가능
		const bool bHasStencil = DepthStecilInfo.DepthStencilFormat == FPDepthStencilFormat::D24_S8_UINT || DepthStecilInfo.DepthStencilFormat == FPDepthStencilFormat::D32F_S8X24_UINT;
		const HRESULT ReadOnlyResult = Device.CreateReadOnlyDepthStencilView(DepthStecilInfo.DepthStencilFormat, DepthStecilInfo.MSAA, NewData.Texture, &NewData.ReadOnlyDepthStencilView);
		bSuccess = !bHasStencil || SUCCEEDED(ReadOnlyResult);
	}

	if (!bSuccess)
	{
		ReleaseDepthStencilResource(NewData);
		std::cout << "[FPAssetManager] DepthStencil 생성 실패 : " << DepthStecilInfo.Name << "\n";
		return false;
	}

	//생성 직후 Info에 설정된 ClearDepth/ClearStencil 값으로 Clear해, 아직 한 번도 그려지지 않은 상태에서도 초기 Depth 값이 보장되도록 함
	Device.ClearDepthStencilView(NewData.DepthStencilView, DepthStecilInfo.ClearDepth, (UINT8)DepthStecilInfo.ClearStencil);

	auto OldData = DepthStencilData.find(DepthStecilInfo.Name);
	if (OldData != DepthStencilData.end()) ReleaseDepthStencilResource(OldData->second);

	DepthStencilData[DepthStecilInfo.Name] = NewData;
	return true;
}

bool FPAssetManager::MakeBuiltInDepthStencil(FPDepthStencilInfo& DepthStecilInfo)
{
	//해상도가 바뀔 때마다 크기를 다시 계산한다
	if (HasGameSettingData())
	{
		DepthStecilInfo.SizeX = static_cast<unsigned int>(GameSettingData->Width * DepthStecilInfo.ScaleX);
		DepthStecilInfo.SizeY = static_cast<unsigned int>(GameSettingData->Height * DepthStecilInfo.ScaleY);
	}

	//MSAA는 항상 FPGameProjectSetting과 동일하다 (바뀌어도 다시 맞춤)
	FPGameProjectSetting* GameProjectSetting = static_cast<FPGameProjectSetting*>(FPGameInstance::Get().GetGameProjectSetting());
	DepthStecilInfo.MSAA = GameProjectSetting->GetMSAA();

	return MakeDepthStencil(DepthStecilInfo);
}

bool FPAssetManager::ResizeBuiltInRenderTargetAndDepthStencil()
{
	bool bSuccess = true;

	for (auto& [AssetName, Asset] : LoadedBuiltInRenderTargetTexture2DData)
	{
		bSuccess = MakeBuiltInRenderTarget(Asset) && bSuccess;
	}

	for (auto& [AssetName, Asset] : LoadedBuiltInDepthStencilData)
	{
		bSuccess = MakeBuiltInDepthStencil(Asset) && bSuccess;
	}

	return bSuccess;
}

//살짝 아쉬움
std::unordered_map<std::string, FPDepthStencilData>& FPAssetManager::GetDepthStencilDataMap()
{
	return DepthStencilData;
}

FPDepthStencilArrayInfo& FPAssetManager::GetDepthStencilArrayInfoData(const std::string& DepthStencilArrayName)
{
	auto Iter = LoadedDepthStencilArrayData.find(DepthStencilArrayName);
	if (Iter != LoadedDepthStencilArrayData.end())
	{
		return Iter->second;
	}

	return LoadedDepthStencilArrayData[DepthStencilArrayName];
}

void FPAssetManager::AddDepthStencilArrayInfoData(const std::string& DepthStencilArrayName, FPDepthStencilArrayInfo& DepthStencilArrayInfo)
{
	this->LoadedDepthStencilArrayData[DepthStencilArrayName] = DepthStencilArrayInfo;
}

bool FPAssetManager::HasDepthStencilArrayInfoData(const std::string& DepthStencilArrayName)
{
	if (LoadedDepthStencilArrayData.count(DepthStencilArrayName) > 0)
	{
		return true;
	}

	return false;
}

FPDepthStencilArrayData& FPAssetManager::GetDepthStencilArrayData(const std::string& DepthStencilArrayName)
{
	auto Iter = DepthStencilArrayData.find(DepthStencilArrayName);
	if (Iter != DepthStencilArrayData.end())
	{
		return Iter->second;
	}

	return DepthStencilArrayData[DepthStencilArrayName];
}

void FPAssetManager::AddDepthStencilArrayData(const std::string& DepthStencilArrayName, FPDepthStencilArrayData& DepthStencilArrayData)
{
	this->DepthStencilArrayData[DepthStencilArrayName] = DepthStencilArrayData;
}

bool FPAssetManager::HasDepthStencilArrayData(const std::string& DepthStencilArrayName)
{
	auto Iter = DepthStencilArrayData.find(DepthStencilArrayName);
	return Iter != DepthStencilArrayData.end() && Iter->second.Texture != nullptr && Iter->second.ArrayDepthStencilView != nullptr;
}

bool FPAssetManager::MakeDepthStencilArray(FPDepthStencilArrayInfo& DepthStencilArrayInfo)
{
	RenderingDevice& Device = RenderingDevice::GetRenderingDevice();
	FPDepthStencilArrayData NewData;

	const bool bSuccess = SUCCEEDED(Device.CreateDepthStencilArrayTexture(DepthStencilArrayInfo.SizeX, DepthStencilArrayInfo.SizeY, DepthStencilArrayInfo.ArraySize, DepthStencilArrayInfo.MSAA, DepthStencilArrayInfo.ShaderResource, DepthStencilArrayInfo.DepthStencilFormat, &NewData.Texture))
		&& SUCCEEDED(Device.CreateDepthStencilArrayViews(DepthStencilArrayInfo.DepthStencilFormat, DepthStencilArrayInfo.MSAA, DepthStencilArrayInfo.ArraySize, NewData.Texture, &NewData.DepthStencilView))
		&& SUCCEEDED(Device.CreateDepthStencilArrayView(DepthStencilArrayInfo.DepthStencilFormat, DepthStencilArrayInfo.MSAA, DepthStencilArrayInfo.ArraySize, NewData.Texture, &NewData.ArrayDepthStencilView))
		&& SUCCEEDED(Device.CreateDepthStencilArraySRView(DepthStencilArrayInfo.DepthStencilFormat, DepthStencilArrayInfo.ShaderResource, DepthStencilArrayInfo.MSAA, DepthStencilArrayInfo.ArraySize, NewData.Texture, &NewData.ShaderResourceView))
		&& SUCCEEDED(Device.CreateDepthStencilArrayStencilSRView(DepthStencilArrayInfo.DepthStencilFormat, DepthStencilArrayInfo.ShaderResource, DepthStencilArrayInfo.MSAA, DepthStencilArrayInfo.ArraySize, NewData.Texture, &NewData.StencilShaderResourceView));

	if (!bSuccess)
	{
		ReleaseDepthStencilArrayResource(NewData);
		std::cout << "[FPAssetManager] DepthStencil Array 생성 실패 : " << DepthStencilArrayInfo.Name << "\n";
		return false;
	}

	//생성 직후 Info에 설정된 ClearDepth/ClearStencil 값으로 Clear해, 아직 한 번도 그려지지 않은 상태에서도 초기 Depth 값이 보장되도록 함 (전체 Slice를 포함하는 ArrayDepthStencilView 1회 Clear로 Cascade별 DSV까지 전부 초기화됨)
	Device.ClearDepthStencilView(NewData.ArrayDepthStencilView, DepthStencilArrayInfo.ClearDepth, (UINT8)DepthStencilArrayInfo.ClearStencil);

	auto OldData = DepthStencilArrayData.find(DepthStencilArrayInfo.Name);
	if (OldData != DepthStencilArrayData.end()) ReleaseDepthStencilArrayResource(OldData->second);

	DepthStencilArrayData[DepthStencilArrayInfo.Name] = NewData;
	return true;
}

std::unordered_map<std::string, FPDepthStencilArrayData>& FPAssetManager::GetDepthStencilArrayDataMap()
{
	return DepthStencilArrayData;
}

std::string FPAssetManager::CreateCascadeShadowMap(unsigned int CascadeCount, unsigned int ShadowResolution)
{
	FPDepthStencilArrayInfo DepthStencilArrayInfo;
	DepthStencilArrayInfo.Name = "CascadeShadowMap_" + std::to_string(CascadeShadowMapCount);
	CascadeShadowMapCount++;

	DepthStencilArrayInfo.SizeX = ShadowResolution;
	DepthStencilArrayInfo.SizeY = ShadowResolution;
	DepthStencilArrayInfo.DepthStencilFormat = FPDepthStencilFormat::D32F;
	DepthStencilArrayInfo.ArraySize = static_cast<int>(CascadeCount);
	DepthStencilArrayInfo.ClearDepth = 1.0f;
	DepthStencilArrayInfo.ClearStencil = 0;
	DepthStencilArrayInfo.MSAA = 1;
	DepthStencilArrayInfo.ShaderResource = true;
	DepthStencilArrayInfo.Owner = AssetOwner::Engine;

	AddDepthStencilArrayInfoData(DepthStencilArrayInfo.Name, DepthStencilArrayInfo);
	MakeDepthStencilArray(DepthStencilArrayInfo);

	return DepthStencilArrayInfo.Name;
}

void FPAssetManager::UpdateCascadeShadowMap(std::string CascadeShadowMapName, unsigned int CascadeCount, unsigned int ShadowResolution)
{
	if (!HasDepthStencilArrayInfoData(CascadeShadowMapName))
	{
		std::cout << "존재하지 않는 CascadeShadowMap입니다: " << CascadeShadowMapName << "\n";
		return;
	}

	//기존 Info 정보 갱신
	FPDepthStencilArrayInfo& DepthStencilArrayInfo = GetDepthStencilArrayInfoData(CascadeShadowMapName);
	DepthStencilArrayInfo.SizeX = ShadowResolution;
	DepthStencilArrayInfo.SizeY = ShadowResolution;
	DepthStencilArrayInfo.ArraySize = static_cast<int>(CascadeCount);

	//기존 Data는 MakeDepthStencilArray 내부에서 Release 후 재생성
	MakeDepthStencilArray(DepthStencilArrayInfo);
}
FPDepthStencilStateInfo& FPAssetManager::GetDepthStencilStateInfoData(const std::string& DepthStencilStateName)
{
	auto Iter = LoadedDepthStencilStateData.find(DepthStencilStateName);
	if (Iter != LoadedDepthStencilStateData.end())
	{
		return Iter->second;
	}

	return LoadedDepthStencilStateData[DepthStencilStateName];
}

void FPAssetManager::AddDepthStencilStateInfoData(const std::string& DepthStencilStateName, FPDepthStencilStateInfo& DepthStencilStateData)
{
	this->LoadedDepthStencilStateData[DepthStencilStateName] = DepthStencilStateData;
}

bool FPAssetManager::HasDepthStencilStateInfoData(const std::string& DepthStencilStateName)
{
	if (LoadedDepthStencilStateData.count(DepthStencilStateName) > 0)
	{
		return true;
	}

	return false;
}

FPDepthStencilStateData& FPAssetManager::GetDepthStencilStateData(const std::string& DepthStencilStateName)
{
	auto Iter = DepthStencilStateData.find(DepthStencilStateName);
	if (Iter != DepthStencilStateData.end())
	{
		return Iter->second;
	}

	return DepthStencilStateData[DepthStencilStateName];
}

void FPAssetManager::AddDepthStencilStateData(const std::string& DepthStencilStateName, FPDepthStencilStateData& DepthStencilStateData)
{
	this->DepthStencilStateData[DepthStencilStateName] = DepthStencilStateData;
}

bool FPAssetManager::HasDepthStencilStateData(const std::string& DepthStencilStateName)
{
	auto Iter = DepthStencilStateData.find(DepthStencilStateName);
	return Iter != DepthStencilStateData.end() && Iter->second.DepthStencilData != nullptr;
}

bool FPAssetManager::MakeDepthStencilState(FPDepthStencilStateInfo& DepthStencilStateInfo)
{
	FPDepthStencilStateData NewData = {};

	if (FAILED(RenderingDevice::GetRenderingDevice().CreateDepthStencilState(DepthStencilStateInfo, &NewData.DepthStencilData))) return false;

	auto OldData = DepthStencilStateData.find(DepthStencilStateInfo.Name);
	if (OldData != DepthStencilStateData.end()) ReleaseVoidCOM(OldData->second.DepthStencilData);

	DepthStencilStateData[DepthStencilStateInfo.Name] = NewData;
	return true;
}

FPDepthStencilStateData& FPAssetManager::GetDecalStencilState(uint8_t StencilReadMask)
{
	const std::string StateName = "DS_DECAL_STENCIL_EQUAL_READ_" + std::to_string((unsigned int)StencilReadMask) + "-BuiltIn";
	if (!HasDepthStencilStateData(StateName))
	{
		FPDepthStencilStateInfo Info = {};
		Info.Name = StateName;
		Info.DepthEnable = false;
		Info.DepthWriteMask = FPDepthWriteMask::ZERO;
		Info.DepthFunc = FPCompraisonFunc::ALWAYS;
		Info.StencilEnable = true;
		Info.StencilReadMask = StencilReadMask;
		Info.StencilWriteMask = 0x00;
		Info.FrontFaceStencilFailOp = FPStencilOP::KEEP;
		Info.FrontStencilDepthFailOp = FPStencilOP::KEEP;
		Info.FrontStencilPassOp = FPStencilOP::KEEP;
		Info.FrontStencilFunc = FPCompraisonFunc::EQUAL;
		Info.BackFaceStencilFailOp = FPStencilOP::KEEP;
		Info.BackStencilDepthFailOp = FPStencilOP::KEEP;
		Info.BackStencilPassOp = FPStencilOP::KEEP;
		Info.BackStencilFunc = FPCompraisonFunc::EQUAL;
		Info.Owner = AssetOwner::Engine;
		MakeDepthStencilState(Info);
	}
	return GetDepthStencilStateData(StateName);
}

FPDepthStencilStateData& FPAssetManager::GetDepthOnStencilWriteState(uint8_t StencilWriteMask)
{
	const std::string StateName = "DS_DEPTH_ON_STENCIL_WRITE_" + std::to_string((unsigned int)StencilWriteMask) + "-BuiltIn";
	if (!HasDepthStencilStateData(StateName))
	{
		FPDepthStencilStateInfo Info = {};
		Info.Name = StateName;
		Info.DepthEnable = true;
		Info.DepthWriteMask = FPDepthWriteMask::ALL;
		Info.DepthFunc = FPCompraisonFunc::LESS_EQUAL;
		Info.StencilEnable = true;
		Info.StencilReadMask = StencilWriteMask;
		Info.StencilWriteMask = StencilWriteMask;
		Info.FrontFaceStencilFailOp = FPStencilOP::KEEP;
		Info.FrontStencilDepthFailOp = FPStencilOP::KEEP;
		Info.FrontStencilPassOp = FPStencilOP::REPLACE;
		Info.FrontStencilFunc = FPCompraisonFunc::ALWAYS;
		Info.BackFaceStencilFailOp = FPStencilOP::KEEP;
		Info.BackStencilDepthFailOp = FPStencilOP::KEEP;
		Info.BackStencilPassOp = FPStencilOP::REPLACE;
		Info.BackStencilFunc = FPCompraisonFunc::ALWAYS;
		Info.Owner = AssetOwner::Engine;
		MakeDepthStencilState(Info);
	}
	return GetDepthStencilStateData(StateName);
}

FPBlendStateInfo& FPAssetManager::GetBlendStateInfoData(const std::string& BlendStateName)
{
	auto Iter = LoadedBlendStateData.find(BlendStateName);
	if (Iter != LoadedBlendStateData.end())
	{
		return Iter->second;
	}

	return LoadedBlendStateData[BlendStateName];
}

void FPAssetManager::AddBlendStateInfoData(const std::string& BlendStateName, FPBlendStateInfo& BlendStateInfoData)
{
	this->LoadedBlendStateData[BlendStateName] = BlendStateInfoData;
}

bool FPAssetManager::HasBlendStateInfoData(const std::string& BlendStateName)
{
	if (LoadedBlendStateData.count(BlendStateName) > 0)
	{
		return true;
	}

	return false;
}

FPBlendStateData& FPAssetManager::GetBlendStateData(const std::string& BlendStateName)
{
	auto Iter = BlendStateData.find(BlendStateName);
	if (Iter != BlendStateData.end())
	{
		return Iter->second;
	}

	return BlendStateData[BlendStateName];
}

void FPAssetManager::AddBlendStateData(const std::string& BlendStateName, FPBlendStateData& BlendStateData)
{
	this->BlendStateData[BlendStateName] = BlendStateData;
}

bool FPAssetManager::HasBlendStateData(const std::string& BlendStateName)
{
	auto Iter = BlendStateData.find(BlendStateName);
	return Iter != BlendStateData.end() && Iter->second.BlendStateData != nullptr;
}

bool FPAssetManager::MakeBlendState(FPBlendStateInfo& BlendStateInfo)
{
	FPBlendStateData NewData = {};

	if (FAILED(RenderingDevice::GetRenderingDevice().CreateBlendState(BlendStateInfo, &NewData.BlendStateData))) return false;

	auto OldData = BlendStateData.find(BlendStateInfo.Name);
	if (OldData != BlendStateData.end()) ReleaseVoidCOM(OldData->second.BlendStateData);

	BlendStateData[BlendStateInfo.Name] = NewData;
	return true;
}

FPRasterizerStateInfo& FPAssetManager::GetRasterizerStateInfoData(const std::string& RasterizerStateName)
{
	auto Iter = LoadedRasterizerStateData.find(RasterizerStateName);
	if (Iter != LoadedRasterizerStateData.end())
	{
		return Iter->second;
	}

	return LoadedRasterizerStateData[RasterizerStateName];
}

void FPAssetManager::AddRasterizerStateInfoData(const std::string& RasterizerStateName, FPRasterizerStateInfo& RasterizerStateInfoData)
{
	this->LoadedRasterizerStateData[RasterizerStateName] = RasterizerStateInfoData;
}

bool FPAssetManager::HasRasterizerStateInfoData(const std::string& RasterizerStateName)
{
	if (LoadedRasterizerStateData.count(RasterizerStateName) > 0)
	{
		return true;
	}

	return false;
}

FPRasterizerStateData& FPAssetManager::GetRasterizerStateData(const std::string& RasterizerStateName)
{
	auto Iter = RasterizerStateData.find(RasterizerStateName);
	if (Iter != RasterizerStateData.end())
	{
		return Iter->second;
	}

	return RasterizerStateData[RasterizerStateName];
}

void FPAssetManager::AddRasterizerStateData(const std::string& RasterizerStateName, FPRasterizerStateData& RasterizerStateData)
{
	this->RasterizerStateData[RasterizerStateName] = RasterizerStateData;
}

bool FPAssetManager::HasRasterizerStateData(const std::string& RasterizerStateName)
{
	auto Iter = RasterizerStateData.find(RasterizerStateName);
	return Iter != RasterizerStateData.end() && Iter->second.RasterizerStateData != nullptr;
}

bool FPAssetManager::MakeRasterizerState(FPRasterizerStateInfo& RasterizerStateInfo)
{
	FPRasterizerStateData NewData = {};

	if (FAILED(RenderingDevice::GetRenderingDevice().CreateRasterizerState(RasterizerStateInfo, &NewData.RasterizerStateData))) return false;

	auto OldData = RasterizerStateData.find(RasterizerStateInfo.Name);
	if (OldData != RasterizerStateData.end()) ReleaseVoidCOM(OldData->second.RasterizerStateData);

	RasterizerStateData[RasterizerStateInfo.Name] = NewData;
	return true;
}

FPSamplerStateInfo& FPAssetManager::GetSamplerStateInfoData(const std::string& SamplerStateName)
{
	auto Iter = LoadedSamplerStateData.find(SamplerStateName);
	if (Iter != LoadedSamplerStateData.end())
	{
		return Iter->second;
	}

	return LoadedSamplerStateData[SamplerStateName];
}

void FPAssetManager::AddSamplerStateInfoData(const std::string& SamplerStateName, FPSamplerStateInfo& SamplerStateInfoData)
{
	this->LoadedSamplerStateData[SamplerStateName] = SamplerStateInfoData;
}

bool FPAssetManager::HasSamplerStateInfoData(const std::string& SamplerStateName)
{
	if (LoadedSamplerStateData.count(SamplerStateName) > 0)
	{
		return true;
	}

	return false;
}

FPSamplerStateData& FPAssetManager::GetSamplerStateData(const std::string& SamplerStateName)
{
	auto Iter = SamplerStateData.find(SamplerStateName);
	if (Iter != SamplerStateData.end())
	{
		return Iter->second;
	}

	return SamplerStateData[SamplerStateName];
}

void FPAssetManager::AddSamplerStateData(const std::string& SamplerStateName, FPSamplerStateData& SamplerStateData)
{
	this->SamplerStateData[SamplerStateName] = SamplerStateData;
}

bool FPAssetManager::HasSamplerStateData(const std::string& SamplerStateName)
{
	auto Iter = SamplerStateData.find(SamplerStateName);
	return Iter != SamplerStateData.end() && Iter->second.SamplerStateData != nullptr;
}

bool FPAssetManager::MakeSamplerState(FPSamplerStateInfo& SamplerStateInfo)
{
	FPSamplerStateData NewData = {};

	if (FAILED(RenderingDevice::GetRenderingDevice().CreateSamplerState(SamplerStateInfo, &NewData.SamplerStateData))) return false;

	auto OldData = SamplerStateData.find(SamplerStateInfo.Name);
	if (OldData != SamplerStateData.end()) ReleaseVoidCOM(OldData->second.SamplerStateData);

	SamplerStateData[SamplerStateInfo.Name] = NewData;
	return true;
}



FPMaterialData& FPAssetManager::GetMaterialData(const std::string& MaterialName)
{
	auto Iter = this->LoadedMaterialData.find(MaterialName);
	if (Iter != this->LoadedMaterialData.end())
	{
		return Iter->second;
	}

	return this->LoadedMaterialData[MaterialName];
}

void FPAssetManager::AddMaterialData(const std::string& MaterialName, FPMaterialData& MaterialData)
{
	this->LoadedMaterialData[MaterialName] = MaterialData;
}

bool FPAssetManager::HasMaterialData(const std::string& MaterialName)
{
	if (LoadedMaterialData.count(MaterialName) > 0)
	{
		return true;
	}

	return false;
}

FPMaterialData& FPAssetManager::GetBuiltInMaterialData(const std::string& MaterialName)
{
	auto Iter = this->LoadedBuiltinMaterialData.find(MaterialName);
	if (Iter != this->LoadedBuiltinMaterialData.end())
	{
		return Iter->second;
	}

	return this->LoadedBuiltinMaterialData[MaterialName];
}

void FPAssetManager::AddBuiltInMaterialData(const std::string& MaterialName, FPMaterialData& MaterialData)
{
	this->LoadedBuiltinMaterialData[MaterialName] = MaterialData;
}

bool FPAssetManager::HasBuiltInMaterialData(const std::string& MaterialName)
{
	if (LoadedBuiltinMaterialData.count(MaterialName) > 0)
	{
		return true;
	}

	return false;
}

bool FPAssetManager::HasGameSettingData()
{
	if (GameSettingData != nullptr)
	{
		return true;
	}

	return false;
}

void FPAssetManager::UpdateGameSettingData(FPGameSettingData& GameSettingData)
{
	if (!HasGameSettingData())
	{
		this->GameSettingData = new FPGameSettingData();
	}

	*(this->GameSettingData) = GameSettingData;
}

FPGameSettingData* FPAssetManager::GetGameSettingData()
{
	return GameSettingData;
}


////////////////////////////
//
// Level
//
bool FPAssetManager::HasLevelData(const std::string& LevelName)
{
	if (LevelData.count(LevelName) > 0)
	{
		return true;
	}

	return false;
}

void FPAssetManager::AddLevelData(const std::string& LevelName, FPActorData* ActorData)
{
	LevelData[LevelName].push_back(std::move(*ActorData));
}


std::vector<FPActorData>& FPAssetManager::GetLevelData(const std::string& LevelName)
{
	auto Iter = LevelData.find(LevelName);
	if (Iter != LevelData.end())
	{
		return Iter->second;
	}

	return LevelData[LevelName];
}

void FPAssetManager::SetStartLevelName(const std::string& LevelName)
{
	StartLevelName = LevelName;
}

const std::string& FPAssetManager::GetStartLevelName() const
{
	return StartLevelName;
}

////////////////////////////
//
// GameMode
//
void FPAssetManager::AddGameModeData(const std::string& LevelName, const std::string& GameModeName)
{
	GameModeData[LevelName] = GameModeName;
}

std::string FPAssetManager::GetGameModeData(const std::string& LevelName)
{
	auto Iter = GameModeData.find(LevelName);
	if (Iter != GameModeData.end())
	{
		return Iter->second;
	}

	return GameModeData[LevelName];
}

////////////////////////////
//
// Material
//
FPMaterialInterface* FPAssetManager::MakeMaterial(const std::string& MaterialName, bool bPostProcess)
{
	std::string ResolvedMaterialName = HasMaterialData(MaterialName) ? MaterialName : "DefaultPBRMaterial";
	FPMaterialData& MaterialData = GetMaterialData(ResolvedMaterialName);

	FPMaterial* Material = new FPMaterial();
	if (!InitializeMaterial(Material, MaterialData, bPostProcess))
	{
		delete Material;
		return nullptr;
	}

	return Material;
}

FPOceanMaterialData& FPAssetManager::GetOceanMaterialData(const std::string& OceanMaterialName)
{
	auto Iter = this->LoadedOceanMaterialData.find(OceanMaterialName);
	if (Iter != this->LoadedOceanMaterialData.end())
	{
		return Iter->second;
	}

	return this->LoadedOceanMaterialData[OceanMaterialName];
}

void FPAssetManager::AddOceanMaterialData(const std::string& OceanMaterialName, FPOceanMaterialData& OceanMaterialData)
{
	this->LoadedOceanMaterialData[OceanMaterialName] = OceanMaterialData;
}

bool FPAssetManager::HasOceanMaterialData(const std::string& OceanMaterialName)
{
	return LoadedOceanMaterialData.count(OceanMaterialName) > 0;
}

FPOceanMaterial* FPAssetManager::MakeOceanMaterial(const std::string& OceanMaterialName)
{
	if (!HasOceanMaterialData(OceanMaterialName))
	{
		std::cout << "[OceanMaterial] 등록되지 않은 OceanMaterial : " << OceanMaterialName << "\n";
		return nullptr;
	}

	const FPOceanMaterialData& OceanMaterialData = GetOceanMaterialData(OceanMaterialName);

	FPOceanMaterial* OceanMaterial = new FPOceanMaterial();
	//Ocean 은 Tile 별 MVP 만 GPU Instancing 으로 받고 Material 은 ConstantBuffer(b3)로 쓰므로 Mesh Material 로 분류하지 않음
	if (!InitializeMaterial(OceanMaterial, OceanMaterialData.MaterialData, false, true))
	{
		delete OceanMaterial;
		return nullptr;
	}

	OceanMaterial->ApplyOceanMaterialData(OceanMaterialData);

	return OceanMaterial;
}

bool FPAssetManager::InitializeMaterial(FPMaterial* Material, const FPMaterialData& MaterialData, bool bPostProcess, bool bConstantBufferMaterial)
{
	const std::string MaterialVertexShaderName = bPostProcess ? std::string("DefaultQuad2DVertexShader") : MaterialData.VertexShader;
	Material->SetVertexShader(MaterialVertexShaderName);
	Material->SetPixelShader(MaterialData.PixelShader);
	Material->SetTwoSided(MaterialData.TwoSided);
	Material->SetBlendState(MaterialData.BlendState);
	Material->SetDetail(MaterialData.Detail);
	Material->SetIsSky(MaterialData.bIsSky);
	Material->SetUsePlanarForwardReflections(MaterialData.bUsePlanarForwardReflections);
	
	const FPVertexShaderData& VS = GetVertexShaderData(MaterialData.VertexShader);
	const FPPixelShaderData& PS = GetPixelShaderData(MaterialData.PixelShader);

	//Shader Resource Layout 은 Shader Asset 생성 시 한 번 분석해 둔 것을 공유 (Material 마다 Reflection 을 반복하지 않음)
	const FPShaderResourceLayout& VSLayout = GetVertexShaderData(bPostProcess ? MaterialVertexShaderName : VS.Name).ResourceLayout;
	const FPShaderResourceLayout& PSLayout = PS.ResourceLayout;

	//MeshMVPBuffer 를 읽는 VS 를 쓰는 Material 은 Mesh GPU Instancing Material : ConstantBuffer Reflection 없이 Layout 으로 구성 (Ocean 처럼 Material 을 ConstantBuffer 로 쓰는 경우는 제외)
	const bool bInstancedMeshMaterial = !bPostProcess && !bConstantBufferMaterial && VSLayout.bReflected && PSLayout.bReflected && VSLayout.UsesMeshMVP();

	FPShaderReflectionData* ReflectionData = Material->GetReflectionData();

	if (bInstancedMeshMaterial)
	{
		//Texture / Sampler : PS Layout 에서 가져옴 (기존 Reflection 과 같은 항목 · 같은 이름 규칙)
		ReflectionData->Resources = PSLayout.Resources;
		ReflectionData->Samplers = PSLayout.Samplers;

		//Instance 별 StructuredBuffer 데이터 : Engine Material(PBR / PixelLight)과 사용자 정의 Buffer. Engine 전용 MVP / Shadow World 는 Renderer 가 만들므로 제외
		auto AddInstanceBuffers = [&](const FPShaderResourceLayout& Layout, const std::string& ShaderName)
		{
			for (const std::shared_ptr<const FPStructuredBufferLayout>& Buffer : Layout.StructuredBuffers)
			{
				//MVP / Shadow World / Decal Property 는 Renderer 가 Batch 마다 직접 만드는 Engine 전용 Buffer
				if (Buffer->Name == FPEngineMaterial::MeshMVPBufferName || Buffer->Name == FPEngineMaterial::ShadowWorldBufferName || Buffer->Name == FPEngineMaterial::DecalDataBufferName) continue;

				if (!Buffer->bEngineResource && !Buffer->bHasMemberLayout)
				{
					std::cout << "[Material] 사용자 정의 StructuredBuffer 의 Layout 이 Shader Asset JSON(InstanceBuffers)에 등록되지 않음 : " << ShaderName << "." << Buffer->Name << "\n";
				}
				Material->AddInstanceBuffer(Buffer);
			}
		};
		AddInstanceBuffers(VSLayout, MaterialVertexShaderName);
		AddInstanceBuffers(PSLayout, PS.Name);
	}
	else
	{
		//input
		void* VScode = std::get<1>(GetVertexShader(bPostProcess ? MaterialVertexShaderName : VS.Name));
		void* PScode = std::get<1>(GetPixelShader(PS.Name));
		std::set<std::pair<FPShaderType, std::string> > ManagedCBs;			//실수형 파라미터의 정보를 담은 자료구조
		for (const FPFloatParameterData& P : MaterialData.Parameters) ManagedCBs.insert({ P.Type, P.ConstantBufferName });

		//Reflection 결과 pointer를 활용해 객체에 바로 데이터를 갱신
		FPConstantBufferRenderData* VertexConstantBuffer = Material->GetVertexConstantBufferRenderData();
		FPConstantBufferRenderData* PixelConstantBuffer = Material->GetPixelConstantBufferRenderData();

		HRESULT hr = S_OK;
		//Reflection 분석은 RenderingDevice가 담당 (UI · Effect · PostProcess 등 Mesh 가 아닌 Material 의 ConstantBuffer Parameter)
		hr = RenderingDevice::GetRenderingDevice().ReflectionShader(VScode, PScode, ManagedCBs, ReflectionData, VertexConstantBuffer, PixelConstantBuffer);
		if (FAILED(hr)) { std::cout << "마테리얼 셰이더 리플렉션 Fail!" << "\n"; }
	}

	for (const FPFloatParameterData& P : MaterialData.Parameters)
	{
		if (!Material->SetParameter(P.Type, P.ConstantBufferName, P.ParameterName, P.Values))
		{
			std::cout << "Material parameter missing/type mismatch: "
				<< P.ConstantBufferName
				<< "." << P.ParameterName << "\n";
			return false;
		}
	}

	for (const FPTextureParameterData& T : MaterialData.NamedTextures)
	{
		bool AssetFound = false;
		if (T.TextureType == Texture2D) AssetFound = HasTextureData(T.Name) || LoadedTextureData.count(T.Name) > 0;
		if (T.TextureType == Texture2DArray) AssetFound = HasTextureArrayData(T.Name);
		if (T.TextureType == RenderTargetTexture2D) AssetFound = HasRenderTargetData(T.Name);
		if (T.TextureType == DepthStencilTexture2D) AssetFound = HastDepthStencilData(T.Name);
		if (T.TextureType == StencilTexture2D) AssetFound = HastDepthStencilData(T.Name);
		if (T.TextureType == CubeMap) AssetFound = HasTextureData(T.Name) || LoadedTextureData.count(T.Name) > 0;
		if (!AssetFound)
		{
			std::cout << "Material texture asset not loaded: " << T.Name << "\n";
			return false;
		}
		if (!Material->SetNamedTexture(T.Type, T.Parameter, T.Name,T.TextureType, T.ArrayIndex))
		{
			std::cout << "Material texture failed : " << T.Name << "\n";
			return false;
		}
	}

	for (const FPSamplerParameterData& S : MaterialData.NamedSamplers)
	{
		if (!Material->SetNamedSampler(S.Type, S.Parameter, S.SamplerType, S.ArrayIndex))
		{
			std::cout << "Material sampler failed \n";
			return false;
		}
	}

	return true;
}

FPVertexShaderData& FPAssetManager::GetVertexShaderData(const std::string& VertexShaderName)
{
	auto Iter = this->LoadedVertexShaderData.find(VertexShaderName);
	if (Iter != this->LoadedVertexShaderData.end())
	{
		return Iter->second;
	}

	return this->LoadedVertexShaderData[VertexShaderName];
}

void FPAssetManager::AddVertexShaderData(const std::string& VertexShaderName, FPVertexShaderData& VertexShaderData)
{
	this->LoadedVertexShaderData[VertexShaderName] = VertexShaderData;
}

bool FPAssetManager::HasVertexShaderData(const std::string& VertexShaderName)
{
	if (LoadedVertexShaderData.count(VertexShaderName) > 0)
	{
		return true;
	}

	return false;
}

FPVertexShaderData& FPAssetManager::GetBuiltInVertexShaderData(const std::string& VertexShaderName)
{
	auto Iter = this->LoadedBuiltInVertexShaderData.find(VertexShaderName);
	if (Iter != this->LoadedBuiltInVertexShaderData.end())
	{
		return Iter->second;
	}

	return this->LoadedBuiltInVertexShaderData[VertexShaderName];
}

void FPAssetManager::AddBuiltInVertexShaderData(const std::string& VertexShaderName, FPVertexShaderData& VertexShaderData)
{
	this->LoadedBuiltInVertexShaderData[VertexShaderName] = VertexShaderData;
}

bool FPAssetManager::HasBuiltInVertexShaderData(const std::string& VertexShaderName)
{
	if (LoadedBuiltInVertexShaderData.count(VertexShaderName) > 0)
	{
		return true;
	}

	return false;
}

FPPixelShaderData& FPAssetManager::GetPixelShaderData(const std::string& PixelShaderName)
{
	auto Iter = this->LoadedPixelShaderData.find(PixelShaderName);
	if (Iter != this->LoadedPixelShaderData.end())
	{
		return Iter->second;
	}

	return this->LoadedPixelShaderData[PixelShaderName];
}

void FPAssetManager::AddPixelShaderData(const std::string& PixelShaderName, FPPixelShaderData& PixelShaderData)
{
	this->LoadedPixelShaderData[PixelShaderName] = PixelShaderData;
}

bool FPAssetManager::HasPixelShaderData(const std::string& PixelShaderName)
{
	if (LoadedPixelShaderData.count(PixelShaderName) > 0)
	{
		return true;
	}

	return false;
}

FPPixelShaderData& FPAssetManager::GetBuiltInPixelShaderData(const std::string& PixelShaderName)
{
	auto Iter = this->LoadedBuiltInPixelShaderData.find(PixelShaderName);
	if (Iter != this->LoadedBuiltInPixelShaderData.end())
	{
		return Iter->second;
	}

	return this->LoadedBuiltInPixelShaderData[PixelShaderName];
}

void FPAssetManager::AddBuiltInPixelShaderData(const std::string& PixelShaderName, FPPixelShaderData& PixelShaderData)
{
	this->LoadedBuiltInPixelShaderData[PixelShaderName] = PixelShaderData;
}

bool FPAssetManager::HasBuiltInPixelShaderData(const std::string& PixelShaderName)
{
	if (LoadedBuiltInPixelShaderData.count(PixelShaderName) > 0)
	{
		return true;
	}

	return false;
}

////////////////////////////
//
// Shader
//
bool FPAssetManager::HasVertexShader(const std::string& ShaderName)
{
	auto Iter = VertexShaderData.find(ShaderName);
	return Iter != VertexShaderData.end() && std::get<0>(Iter->second) != nullptr;
}

bool FPAssetManager::HasPixelShader(const std::string& ShaderName)
{
	auto Iter = PixelShaderData.find(ShaderName);
	return Iter != PixelShaderData.end() && Iter->second.first != nullptr;
}

void FPAssetManager::AddVertexShader(const std::string& ShaderName, void* VertexShader, void* VSCode, void* VBLayout)
{
	VertexShaderData[ShaderName] = { VertexShader, VSCode, VBLayout };
}

void FPAssetManager::AddPixelShader(const std::string& ShaderName, void* PixelShader, void* PSCode)
{
	PixelShaderData[ShaderName] = { PixelShader, PSCode };
}

std::tuple<void*, void*, void*> FPAssetManager::GetVertexShader(const std::string& ShaderName)
{
	auto Iter = VertexShaderData.find(ShaderName);
	if (Iter == VertexShaderData.end())
	{
		std::cout << ShaderName << "의 Vertex Shader 데이터가 없습니다." << "\n";

		return {};
	}

	return Iter->second;
}

std::pair<void*, void*> FPAssetManager::GetPixelShader(const std::string& ShaderName)
{
	auto Iter = PixelShaderData.find(ShaderName);
	if (Iter == PixelShaderData.end())
	{
		std::cout << ShaderName << "의 Pixel Shader 데이터가 없습니다." << "\n";

		return {};
	}

	return Iter->second;
}

////////////////////////////
//
// Geometry Shader (Cascade Shadow Map Layered Rendering 전용)
//
FPGeometryShaderInfo& FPAssetManager::GetGeometryShaderInfo(const std::string& GeometryShaderName)
{
	auto Iter = this->LoadedGeometryShaderInfo.find(GeometryShaderName);
	if (Iter != this->LoadedGeometryShaderInfo.end())
	{
		return Iter->second;
	}

	return this->LoadedGeometryShaderInfo[GeometryShaderName];
}

void FPAssetManager::AddGeometryShaderInfo(const std::string& GeometryShaderName, FPGeometryShaderInfo& GeometryShaderInfo)
{
	this->LoadedGeometryShaderInfo[GeometryShaderName] = GeometryShaderInfo;
}

bool FPAssetManager::HasGeometryShaderInfo(const std::string& GeometryShaderName)
{
	if (LoadedGeometryShaderInfo.count(GeometryShaderName) > 0)
	{
		return true;
	}

	return false;
}

bool FPAssetManager::HasGeometryShader(const std::string& ShaderName)
{
	auto Iter = GeometryShaderData.find(ShaderName);
	return Iter != GeometryShaderData.end() && Iter->second.first != nullptr;
}

void FPAssetManager::AddGeometryShader(const std::string& ShaderName, void* GeometryShader, void* GSCode)
{
	GeometryShaderData[ShaderName] = { GeometryShader, GSCode };
}

std::pair<void*, void*> FPAssetManager::GetGeometryShader(const std::string& ShaderName)
{
	auto Iter = GeometryShaderData.find(ShaderName);
	if (Iter == GeometryShaderData.end())
	{
		std::cout << ShaderName << "의 Geometry Shader 데이터가 없습니다." << "\n";

		return {};
	}

	return Iter->second;
}

//Geometry Shader Pipeline Binding이 아닌, AssetManager가 보유한 Shader Asset 자체를 Release (ShadowResolution 변경 등으로 재생성이 필요할 때 사용)
void FPAssetManager::ReleaseGeometryShader(const std::string& ShaderName)
{
	if (!HasGeometryShader(ShaderName)) return;

	ID3D11GeometryShader* GS = static_cast<ID3D11GeometryShader*>(GeometryShaderData[ShaderName].first);
	if (GS != nullptr)
	{
		GS->Release();
	}

	GeometryShaderData.erase(ShaderName);
}

////////////////////////////
//
// Sound Info
//
FPSoundInfo& FPAssetManager::GetSoundInfoData(const std::string& SoundName)
{
	auto Iter = this->SoundInfoData.find(SoundName);
	if (Iter != this->SoundInfoData.end())
	{
		return Iter->second;
	}

	return this->SoundInfoData[SoundName];
}

void FPAssetManager::AddSoundInfoData(const std::string& SoundName, FPSoundInfo& SoundInfo)
{
	this->SoundInfoData[SoundName] = SoundInfo;
}

bool FPAssetManager::HasSoundInfoData(const std::string& SoundName)
{
	if (SoundInfoData.count(SoundName) > 0)
	{
		return true;
	}

	return false;
}

////////////////////////////
//
// Sound
//
bool FPAssetManager::MakeSound(FPSoundInfo& SoundInfo)
{
	if (HasSoundData(SoundInfo.Name))
	{
		return true;		//Sound 는 Device 복구와 무관하게 유지됨
	}

	FPAudioSystem* AudioSystem = static_cast<FPAudioSystem*>(FPGameInstance::Get().GetAudioSystem());

	if (AudioSystem == nullptr || !AudioSystem->IsInitialized())
	{
		std::cout << SoundInfo.Name << " : FMOD System이 초기화되어 있지 않았습니다." << "\n";
		return false;
	}

	std::string SoundResourcePath = SoundInfo.Path;

	if (SoundInfo.Owner == AssetOwner::Engine)
	{
		SoundResourcePath = FPPathManager::Get().GetEngineAssetPath("SoundResource/" + SoundResourcePath);
	}
	else
	{
		SoundResourcePath = FPPathManager::Get().GetAssetPath("SoundResource/" + SoundResourcePath);
	}

	FMOD_MODE Mode = SoundInfo.bSpatial ? FMOD_3D : FMOD_2D;
	Mode |= SoundInfo.bStreaming ? FMOD_CREATESTREAM : FMOD_CREATESAMPLE;

	FMOD::Sound* Sound = nullptr;
	FMOD_RESULT Result = AudioSystem->GetFMODSystem()->createSound(SoundResourcePath.c_str(), Mode, nullptr, &Sound);

	if (Result != FMOD_OK || Sound == nullptr)
	{
		std::cout << SoundResourcePath << " : Sound 로딩이 실패했습니다. (" << FMOD_ErrorString(Result) << ")" << "\n";
		return false;
	}

	FPSoundData Data;
	Data.SoundData = Sound;

	this->SoundData[SoundInfo.Name] = Data;
	return true;
}

FPSoundData& FPAssetManager::GetSoundData(const std::string& SoundName)
{
	auto Iter = this->SoundData.find(SoundName);
	if (Iter != this->SoundData.end())
	{
		return Iter->second;
	}

	return this->SoundData[SoundName];
}

bool FPAssetManager::HasSoundData(const std::string& SoundName)
{
	if (SoundData.count(SoundName) > 0)
	{
		return true;
	}

	return false;
}

void FPAssetManager::ReleaseSoundData(std::string SoundName)
{
	if (!HasSoundData(SoundName)) return;

	FPAudioSystem* AudioSystem = static_cast<FPAudioSystem*>(FPGameInstance::Get().GetAudioSystem());
	if (AudioSystem != nullptr)
	{
		//해당 Sound를 사용 중인 Channel을 모두 정지한 다음 해제
		AudioSystem->StopChannelsUsingSound(SoundData[SoundName].SoundData);
	}

	FMOD::Sound* Sound = static_cast<FMOD::Sound*>(SoundData[SoundName].SoundData);
	if (Sound != nullptr)
	{
		Sound->release();
	}

	SoundData.erase(SoundName);
}

////////////////////////////
//
// Font
//
FPFontInfo& FPAssetManager::GetFontInfoData(const std::string& FontName)
{
	auto Iter = this->LoadedFontInfoData.find(FontName);
	if (Iter != this->LoadedFontInfoData.end())
	{
		return Iter->second;
	}

	std::cout << FontName << " : 존재하지 않는 Font 설명 데이터입니다." << "\n";
	return this->LoadedFontInfoData[FontName];
}

void FPAssetManager::AddFontInfoData(const std::string& FontName, FPFontInfo& FontInfo)
{
	this->LoadedFontInfoData[FontName] = FontInfo;
}

bool FPAssetManager::HasFontInfoData(const std::string& FontName)
{
	return LoadedFontInfoData.count(FontName) > 0;
}

//FontInfo 로 SpriteFont 를 만들어 FontData 에 등록 (이미 만들어져 있으면 다시 만들지 않고 true)
bool FPAssetManager::MakeFont(FPFontInfo& FontInfo)
{
	if (HasFontData(FontInfo.Name)) return true;

	//Owner 에 맞는 Assets/Font 폴더 기준 경로. Path 는 JSON 의 UTF-8 문자열이므로 UTF-16 으로 바꿔 붙임 (경로 앞부분은 FPPathManager 가 주는 기존 방식)
	const std::filesystem::path FontRoot = std::filesystem::path(
		(FontInfo.Owner == AssetOwner::Engine) ? FPPathManager::Get().GetEngineAssetRoot() : FPPathManager::Get().GetAssetRoot()) / L"Font";

	std::wstring WidePath;
	if (!FontInfo.Path.empty())
	{
		const int WideLength = MultiByteToWideChar(CP_UTF8, 0, FontInfo.Path.c_str(), static_cast<int>(FontInfo.Path.size()), nullptr, 0);
		if (WideLength > 0)
		{
			WidePath.resize(static_cast<size_t>(WideLength));
			MultiByteToWideChar(CP_UTF8, 0, FontInfo.Path.c_str(), static_cast<int>(FontInfo.Path.size()), WidePath.data(), WideLength);
		}
	}

	if (WidePath.empty())
	{
		std::cout << "[FPAssetManager] Font 생성 실패 : " << FontInfo.Name << " : Path 를 읽을 수 없습니다\n";
		return false;
	}

	const std::wstring FilePath = (FontRoot / WidePath).lexically_normal().wstring();

	DirectX::SpriteFont* Font = RenderingDevice::GetRenderingDevice().CreateSpriteFont(FilePath);
	if (Font == nullptr)
	{
		std::cout << "[FPAssetManager] Font 생성 실패 : " << FontInfo.Name << " (" << FontInfo.Path << ")\n";
		return false;
	}

	//LineSpacing 이 0 이면 .sfont 에 저장된 값을 그대로 씀
	if (FontInfo.LineSpacing > 0.0f)
	{
		Font->SetLineSpacing(FontInfo.LineSpacing);
	}

	//대체 문자는 실제 Glyph 목록에 있을 때만 설정. 없으면 .sfont 에 저장된 대체 문자를 그대로 씀
	const wchar_t DefaultCharacter = static_cast<wchar_t>(FontInfo.DefaultCharacter);
	if (Font->ContainsCharacter(DefaultCharacter))
	{
		Font->SetDefaultCharacter(DefaultCharacter);
	}
	else
	{
		std::cout << "[FPAssetManager] Font " << FontInfo.Name << " : DefaultCharacter(U+" << std::hex << FontInfo.DefaultCharacter << std::dec << ") 가 Glyph 목록에 없어 .sfont 의 기본 대체 문자를 씁니다\n";
	}

	FPFontData Data;
	Data.Font = Font;
	this->FontData[FontInfo.Name] = Data;

	return true;
}

FPFontData& FPAssetManager::GetFontData(const std::string& FontName)
{
	auto Iter = this->FontData.find(FontName);
	if (Iter != this->FontData.end())
	{
		return Iter->second;
	}

	std::cout << FontName << " : 존재하지 않는 Font 입니다." << "\n";
	return this->FontData[FontName];
}

bool FPAssetManager::HasFontData(const std::string& FontName)
{
	return FontData.count(FontName) > 0;
}

void FPAssetManager::ReleaseFontData(const std::string& FontName)
{
	auto Iter = FontData.find(FontName);
	if (Iter == FontData.end()) return;

	delete Iter->second.Font;
	FontData.erase(Iter);
}

void FPAssetManager::ReleaseAllFontData()
{
	for (auto& Pair : FontData)
	{
		delete Pair.second.Font;
		Pair.second.Font = nullptr;
	}

	FontData.clear();
}

//문자열의 화면 크기 : SpriteFont::MeasureString (Scale 1 기준 Pixel) × FontScale
FPVector2 FPAssetManager::MeasureText(const std::string& FontName, const std::basic_string<TCHAR>& Text, float FontScale) const
{
	DirectX::SpriteFont* Font = GetFontOrDefault(FontName);
	if (Font == nullptr || Text.empty()) return FPVector2{ 0.0f, 0.0f };

	try
	{
		DirectX::XMFLOAT2 Size;
		DirectX::XMStoreFloat2(&Size, Font->MeasureString(Text.c_str()));
		return FPVector2{ Size.x * FontScale, Size.y * FontScale };
	}
	catch (...)
	{
		return FPVector2{ 0.0f, 0.0f };
	}
}

//Font 이름으로 SpriteFont 조회 : 없거나 아직 만들어지지 않았으면 DefaultFont, DefaultFont 도 없으면 nullptr
DirectX::SpriteFont* FPAssetManager::GetFontOrDefault(const std::string& FontName) const
{
	auto Iter = FontData.find(FontName);
	if (Iter != FontData.end()) return Iter->second.Font;

	//등록조차 되지 않은 Font 이름(오타 등)은 한 번만 알림. 등록은 됐고 아직 만들어지지 않았다면 Loading 중이라 조용히 DefaultFont 를 씀
	if (LoadedFontInfoData.count(FontName) == 0 && ReportedMissingFontNames.insert(FontName).second)
	{
		std::cout << "[FPAssetManager] 등록되지 않은 Font 입니다. DefaultFont 를 대신 씁니다 : " << FontName << "\n";
	}

	auto DefaultIter = FontData.find(FPDefaultAssetName::Font_Default);
	if (DefaultIter != FontData.end()) return DefaultIter->second.Font;

	if (ReportedMissingFontNames.insert(FPDefaultAssetName::Font_Default).second)
	{
		std::cout << "[FPAssetManager] DefaultFont 가 없어 글자를 그리지 않습니다\n";
	}

	return nullptr;
}











