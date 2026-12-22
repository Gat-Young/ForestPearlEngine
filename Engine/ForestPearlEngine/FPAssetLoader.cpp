#include "FPAssetLoader.h"
#include "FPGameInstance.h"
#include "FPAssetManager.h"
#include <fstream>
#include <iostream>
#include <set>
#include <cstring>
#include <filesystem>
#include <algorithm>
#include <cctype>
#include <cmath>
#include "Libraries/nlohmann/json.hpp"
#include "Utility/FPPathManager.h"
#include "Renderers/RenderingDevice.h"

using json = nlohmann::json;

// 색상 JSON 읽기
COLOR_VERTEX ReadColor(const json& ColorJson)
{
	COLOR_VERTEX Color;

	Color.r = ColorJson.value("r", 1.0f);
	Color.g = ColorJson.value("g", 1.0f);
	Color.b = ColorJson.value("b", 1.0f);
	Color.a = ColorJson.value("a", 1.0f);

	return Color;
}

namespace
{
	//소유자에 따라 Asset 파일 경로를 한 번만 계산 (Engine = Engine Asset Root, 그 외 = Game Asset Root)
	std::string MakeAssetFilePath(const char* TypeDir, const std::string& AssetPath, AssetOwner Owner)
	{
		std::string RelativePath;
		RelativePath.reserve(std::strlen(TypeDir) + AssetPath.size());
		RelativePath.append(TypeDir).append(AssetPath);

		return (Owner == AssetOwner::Engine)
			? FPPathManager::Get().GetEngineAssetPath(RelativePath)
			: FPPathManager::Get().GetAssetPath(RelativePath);
	}

	//"GameSetting" 객체 -> FPGameSettingData (필수 Key 가 없거나 형식이 다르면 json::exception)
	//GameSetting.json 과 GameProject.json 이 같은 형식을 쓰므로 함께 사용
	FPGameSettingData ParseGameSetting(const json& GameSetting)
	{
		FPGameSettingData OutSetting;

		const auto& Graphics = GameSetting.at("Graphics");
		const auto& Resolution = Graphics.at("Resolution");

		// 게임 이름
		OutSetting.GameName = GameSetting.at("GameName").get<std::string>();

		// 그래픽 옵션
		OutSetting.MSAA = Graphics.at("MSAA").get<int>();
		if ((OutSetting.MSAA % 2 != 0) || OutSetting.MSAA > 8)
		{
			std::cout << "MSAA를 1로 설정 합니다." << "\n";
			OutSetting.MSAA = 1;
		}

		OutSetting.AnisotropicFiltering = Graphics.at("AnisotropicFiltering").get<int>();
		if ((OutSetting.AnisotropicFiltering % 2 != 0) || OutSetting.AnisotropicFiltering > 16)
		{
			std::cout << "AnisotropicFiltering을 1로 설정합니다." << "\n";
			OutSetting.AnisotropicFiltering = 1;
		}

		// 해상도
		OutSetting.Width = Resolution.at("Width").get<int>();
		OutSetting.Height = Resolution.at("Height").get<int>();

		// 전체 화면
		OutSetting.FullScreen = Graphics.at("FullScreen").get<bool>();

		// VSync / Refresh Rate
		OutSetting.VSync = Graphics.at("VSync").get<bool>();
		OutSetting.Hz = Graphics.at("Hz").get<int>();

		// 마우스 커서 표시 여부. 기존 GameSetting.json과의 호환을 위해 "Input" 항목이 없으면 기본값(true)을 사용한다.
		if (GameSetting.contains("Input") && GameSetting.at("Input").is_object())
		{
			OutSetting.bShowCursor = GameSetting.at("Input").value("ShowCursor", true);
		}

		// Device 복구 재시도 설정 (선택)
		if (GameSetting.contains("DeviceRecovery") && GameSetting.at("DeviceRecovery").is_object())
		{
			const auto& Recovery = GameSetting.at("DeviceRecovery");
			OutSetting.DeviceRecoveryMaxRetry = (std::max)(1, Recovery.value("MaxRetry", OutSetting.DeviceRecoveryMaxRetry));
			OutSetting.DeviceRecoveryRetryInterval = (std::max)(0.0f, Recovery.value("RetryInterval", OutSetting.DeviceRecoveryRetryInterval));
		}

		return OutSetting;
	}
}

//GameSetting Data를 저장
void FPAssetLoader::LoadGameSetting(std::string GameSettingPath)
{
	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	std::string Path = FPPathManager::Get().GetAssetPath("GameSetting/" + GameSettingPath);
	std::ifstream File(Path);

	if (!File.is_open())
	{
		std::cerr << "GameSetting 파일 열기 실패: " << Path << '\n';
	}

	try
	{
		json JsonData;
		File >> JsonData;

		FPGameSettingData OutSetting = ParseGameSetting(JsonData.at("GameSetting"));
		AssetManager->UpdateGameSettingData(OutSetting);
	}
	catch (const json::exception& e)
	{
		std::cerr << "GameSetting JSON 읽기 실패: " << e.what() << '\n';
	}
}

bool FPAssetLoader::LoadBuiltInStaticMesh(const std::string& BuiltInStaticMeshPath)
{
	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	std::ifstream File(FPPathManager::Get().GetEngineAssetPath("BuiltIn/StaticMesh/" + BuiltInStaticMeshPath));

	if (!File.is_open())
	{
		std::cerr << BuiltInStaticMeshPath << ".json 파일 열기 실패\n";
		return false;
	}

	json JsonStaticMeshData;

	try
	{
		File >> JsonStaticMeshData;
	}
	catch (const json::parse_error& Error)
	{
		std::cerr << "JSON 파싱 실패: "
			<< Error.what()
			<< '\n';

		return false;
	}

	FPMeshData MeshData;
	MeshData.Name = JsonStaticMeshData.at("Name").get<std::string>();
	MeshData.NodeName = JsonStaticMeshData.at("NodeName").get<std::string>();

	if (AssetManager->HasBuiltInMeshData(MeshData.Name))
	{
		std::cout << "같은 이름의 BuiltInMesh가 존재합니다." << "\n";
		return false;
	}

	if (JsonStaticMeshData.contains("Position_Vertices"))
	{
		for (const json& P : JsonStaticMeshData.at("Position_Vertices"))
		{
			POSITION_VERTEX Position;
			Position.x = P.value("x", 0.0f);
			Position.y = P.value("y", 0.0f);
			Position.z = P.value("z", 0.0f);
			MeshData.Position_Vertices.push_back(Position);
		}
	}

	if (JsonStaticMeshData.contains("Normal_Vertices"))
	{
		for (const json& N : JsonStaticMeshData.at("Normal_Vertices"))
		{
			NORMAL_VERTEX Normal;
			Normal.nx = N.value("nx", 0.0f);
			Normal.ny = N.value("ny", 0.0f);
			Normal.nz = N.value("nz", 0.0f);
			MeshData.Normal_Vertices.push_back(Normal);
		}
	}

	if (JsonStaticMeshData.contains("Color_Vertices"))
	{
		for (const json& C : JsonStaticMeshData.at("Color_Vertices"))
		{
			MeshData.Color_Vertices.push_back(ReadColor(C));
		}
	}

	if (JsonStaticMeshData.contains("UV_Vertices"))
	{
		for (const json& UV : JsonStaticMeshData.at("UV_Vertices"))
		{
			UV_VERTEX UVVertex;
			UVVertex.u = UV.value("u", 0.0f);
			UVVertex.v = UV.value("v", 0.0f);
			MeshData.UV_Vertices.push_back(UVVertex);
		}
	}

	if (JsonStaticMeshData.contains("Tangent_Vertices"))
	{
		for (const json& T : JsonStaticMeshData.at("Tangent_Vertices"))
		{
			TANGENT_VERTEX Tangent;
			Tangent.x = T.value("x", 0.0f);
			Tangent.y = T.value("y", 0.0f);
			Tangent.z = T.value("z", 0.0f);
			Tangent.w = T.value("w", 1.0f);
			MeshData.Tangent_Vertices.push_back(Tangent);
		}
	}

	if (JsonStaticMeshData.contains("Index"))
	{
		for (const json& I : JsonStaticMeshData.at("Index"))
		{
			INDEX_32BIT Index;
			Index.A = I.at("A").get<unsigned long>();
			Index.B = I.at("B").get<unsigned long>();
			Index.C = I.at("C").get<unsigned long>();
			MeshData.Index.push_back(Index);
		}
	}

	if (JsonStaticMeshData.contains("VertexAdjacency"))
	{
		for (const json& Adjacency : JsonStaticMeshData.at("VertexAdjacency"))
		{
			std::vector<uint32_t> AdjacencyList;
			for (const json& Value : Adjacency)
			{
				AdjacencyList.push_back(Value.get<uint32_t>());
			}
			MeshData.VertexAdjacency.push_back(std::move(AdjacencyList));
		}
	}

	AssetManager->AddBuiltInMeshData(MeshData.Name, MeshData);

	return true;
}

bool FPAssetLoader::LoadBuiltInMaterial(const std::string& BuiltInMaterialPath)
{
	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	std::ifstream File(FPPathManager::Get().GetEngineAssetPath("BuiltIn/Material/" + BuiltInMaterialPath));

	if (!File.is_open())
	{
		std::cerr << BuiltInMaterialPath << ".json 파일 열기 실패\n";
		return false;
	}

	json JsonMaterialData;

	try
	{
		File >> JsonMaterialData;
	}
	catch (const json::parse_error& Error)
	{
		std::cerr << "JSON 파싱 실패: "
			<< Error.what()
			<< '\n';

		return false;
	}

	FPMaterialData MaterialData;

	// Material 객체
	const json& Material = JsonMaterialData.at("Material");

	MaterialData.Name = Material.at("Name").get<std::string>();

	MaterialData.VertexShader = Material.at("VertexShader").get<std::string>();

	MaterialData.PixelShader = Material.at("PixelShader").get<std::string>();

	//Two Side
	MaterialData.TwoSided = Material.value("TwoSided", false);

	MaterialData.BlendState = Material.value("BlendState", std::string("BS_ADD"));
	MaterialData.Detail = StringToFPMaterialDetail(Material.value("Details", std::string("Opaque")));
	MaterialData.bIsSky = Material.value("bIsSky", false);
	MaterialData.bUsePlanarForwardReflections = Material.value("bUsePlanarForwardReflections", false);


	//Material Parameter 정보 가져오기
	//"Parameters"는 Textures/Samplers와 마찬가지로 선택 항목 (없으면 빈 배열로 취급)
	const json Groups = Material.contains("Parameters") ? Material.at("Parameters") : json::array();

	for (const json& Group : Groups)
	{
		//VS, PS 인지 구분
		const FPShaderType Stage = StringToFPShaderType(Group.at("Type").get<std::string>());
		if (Stage == FPShaderType::None) { std::cout << "Material의 Type은 VS or PS여야 합니다!" << "\n"; }

		//상수 버퍼이름 가져오기
		const std::string CB = Group.at("ConstantBuffer").get<std::string>();

		//상수 버퍼에 있는 실수 데이터(float, float2, float3, float4) 내부 요소 가져오기
		const json Values = Group.at("Values");

		for (json::const_iterator It = Values.begin(); It != Values.end(); ++It)
		{
			FPFloatParameterData Entry;
			Entry.Type = Stage;
			Entry.ConstantBufferName = CB;
			Entry.ParameterName = It.key();

			const json& Value = It.value();

			if (Value.is_number())		// float 타입 처리
			{
				Entry.Values.push_back(Value.get<float>());
			}
			else if (Value.is_array())	// float2, float3, float4 처리, float[] ,float2[], float3[], float4[] 처리
			{
				for (const json& X : Value)
				{
					Entry.Values.push_back(X.get<float>());
				}
			}

			MaterialData.Parameters.push_back(std::move(Entry));
		}
	}

	// Texture 처리
	if (Material.contains("Textures"))
	{
		const json& Textures = Material.at("Textures");

		for (const json& T : Textures)
		{
			FPTextureParameterData Entry;
			Entry.Type = StringToFPShaderType(T.at("Type").get<std::string>());
			Entry.Parameter = T.at("Parameter").get<std::string>();
			Entry.Name = T.at("Asset").get<std::string>();

			const std::string TextureType = T.at("TextureType").get<std::string>();
			if (TextureType != "Texture2D" && TextureType != "Texture2DArray" && TextureType != "RenderTargetTexture2D" && TextureType != "DepthStencilTexture2D" && TextureType != "StencilTexture2D" && TextureType != "CubeMap") { std::cout << "Texture2D, Texture2DArray, CubeMap외의 Type이 사용됨"; }

			Entry.TextureType = StringToTextureType(TextureType);

			//Texture 배열에 대한 처리
			json::const_iterator It = T.find("ArrayIndex");
			if (It == T.end()) Entry.ArrayIndex = 0;
			else
			{
				const uint64_t Raw = It->get<uint64_t>();
				Entry.ArrayIndex = static_cast<unsigned int>(Raw);
			}

			MaterialData.NamedTextures.push_back(std::move(Entry));
		}
	}

	// Sampler 처리
	if (Material.contains("Samplers"))
	{
		const json& Samplers = Material.at("Samplers");

		for (const json& S : Samplers)
		{
			FPSamplerParameterData Entry;
			Entry.Type = StringToFPShaderType(S.at("Type").get<std::string>());
			Entry.Parameter = S.at("Parameter").get<std::string>();

			//Sampler 배열에 대한 처리
			json::const_iterator It = S.find("ArrayIndex");
			if (It == S.end()) Entry.ArrayIndex = 0;
			else
			{
				const uint64_t Raw = It->get<uint64_t>();
				Entry.ArrayIndex = static_cast<unsigned int>(Raw);
			}

			Entry.SamplerType = S.at("SamplerType").get<std::string>();
			MaterialData.NamedSamplers.push_back(std::move(Entry));
		}
	}

	MaterialData.Owner = AssetOwner::Engine;

	AssetManager->AddBuiltInMaterialData(MaterialData.Name, MaterialData);

	return true;
}

//Shader Asset JSON 의 "InstanceBuffers" 를 읽어 사용자 정의 StructuredBuffer Layout 으로 변환
//Slot 은 JSON 에 쓰지 않고 Shader Reflection 이 확인한다. Offset 을 생략하면 앞 Member 뒤에 이어 붙이고, StructureByteStride 를 생략하면 마지막 Member 끝(4 Byte 단위)으로 계산한다
//(Matrix · 배열 · 중첩 구조체처럼 복잡한 Layout 은 HLSL 구조체와 맞는지 직접 Offset 과 Stride 를 명시해야 함)
static void ParseInstanceBufferDefs(const json& ShaderData, FPShaderType ShaderType, std::vector<FPStructuredBufferLayout>& OutDefs)
{
	OutDefs.clear();
	if (!ShaderData.contains("InstanceBuffers") || !ShaderData["InstanceBuffers"].is_array()) return;

	for (const json& BufferJson : ShaderData["InstanceBuffers"])
	{
		FPStructuredBufferLayout Layout;
		Layout.Name = BufferJson.at("Name").get<std::string>();
		Layout.ShaderType = ShaderType;
		Layout.bHasMemberLayout = true;

		if (BufferJson.contains("Aliases"))
		{
			for (const json& Alias : BufferJson["Aliases"]) Layout.Aliases.push_back(Alias.get<std::string>());
		}

		unsigned int RunningOffset = 0;
		if (BufferJson.contains("Members"))
		{
			for (const json& MemberJson : BufferJson["Members"])
			{
				FPStructuredBufferMember Member;
				Member.Name = MemberJson.at("Name").get<std::string>();

				const std::string Type = MemberJson.at("Type").get<std::string>();
				unsigned int Components = 0;
				bool bInteger = false;
				if (Type == "float") Components = 1;
				else if (Type == "float2") Components = 2;
				else if (Type == "float3") Components = 3;
				else if (Type == "float4") Components = 4;
				else if (Type == "float4x4" || Type == "matrix") Components = 16;
				else if (Type == "int" || Type == "uint") { Components = 1; bInteger = true; }
				else if (Type == "int2" || Type == "uint2") { Components = 2; bInteger = true; }
				else if (Type == "int3" || Type == "uint3") { Components = 3; bInteger = true; }
				else if (Type == "int4" || Type == "uint4") { Components = 4; bInteger = true; }
				else
				{
					std::cout << "InstanceBuffers 의 지원하지 않는 Member Type : " << Layout.Name << "." << Member.Name << " (" << Type << ")\n";
					continue;
				}

				Member.Components = Components;
				Member.bInteger = bInteger;
				Member.ArrayCount = MemberJson.value("ArrayCount", 1u);
				Member.ArrayStride = Components * sizeof(float);
				Member.Size = Member.ArrayStride * Member.ArrayCount;
				Member.Offset = MemberJson.contains("Offset") ? MemberJson["Offset"].get<unsigned int>() : RunningOffset;
				RunningOffset = Member.Offset + Member.Size;

				Layout.Members.push_back(Member);
			}
		}

		Layout.StructureByteStride = BufferJson.contains("StructureByteStride") ? BufferJson["StructureByteStride"].get<unsigned int>() : ((RunningOffset + 3) / 4) * 4;
		OutDefs.push_back(std::move(Layout));
	}
}

bool FPAssetLoader::LoadBuiltInVertexShader(const std::string& BuiltInVertexShaderPath)
{
	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	std::ifstream File(FPPathManager::Get().GetEngineAssetPath("BuiltIn/Shader/" + BuiltInVertexShaderPath));

	if (!File.is_open())
	{
		std::cerr << BuiltInVertexShaderPath << ".json 파일 열기 실패\n";
		return false;
	}

	json ShaderData;

	try
	{
		File >> ShaderData;
	}
	catch (const json::parse_error& Error)
	{
		std::cerr << "JSON 파싱 실패: "
			<< Error.what()
			<< '\n';

		return false;
	}

	FPVertexShaderData VertexShaderData;
	VertexShaderData.Name = ShaderData.at("Name").get<std::string>();
	VertexShaderData.Path = ShaderData.at("Path").get<std::string>();
	VertexShaderData.InputLayout = ShaderData.at("InputLayout").get<std::string>();
	VertexShaderData.Owner = AssetOwner::Engine;

	AssetManager->AddBuiltInVertexShaderData(VertexShaderData.Name, VertexShaderData);

	return true;
}

bool FPAssetLoader::LoadBuiltInPixelShader(const std::string& BuiltInPixelShaderPath)
{
	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	std::ifstream File(FPPathManager::Get().GetEngineAssetPath("BuiltIn/Shader/" + BuiltInPixelShaderPath));

	if (!File.is_open())
	{
		std::cerr << BuiltInPixelShaderPath << ".json 파일 열기 실패\n";
		return false;
	}

	json ShaderData;

	try
	{
		File >> ShaderData;
	}
	catch (const json::parse_error& Error)
	{
		std::cerr << "JSON 파싱 실패: "
			<< Error.what()
			<< '\n';

		return false;
	}

	FPPixelShaderData PixelShaderData;
	PixelShaderData.Name = ShaderData.at("Name").get<std::string>();
	PixelShaderData.Path = ShaderData.at("Path").get<std::string>();
	PixelShaderData.Owner = AssetOwner::Engine;

	AssetManager->AddBuiltInPixelShaderData(PixelShaderData.Name, PixelShaderData);

	return true;
}

bool FPAssetLoader::LoadBuiltInRenderTargetTexture2D(const std::string& BuiltInRenderTargetTexture2DPath)
{
	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	std::ifstream File(FPPathManager::Get().GetEngineAssetPath("BuiltIn/RenderTarget/" + BuiltInRenderTargetTexture2DPath));

	if (!File.is_open())
	{
		std::cerr << BuiltInRenderTargetTexture2DPath << ".json 파일 열기 실패\n";
		return false;
	}

	json JsonRenderTargetData;

	try
	{
		File >> JsonRenderTargetData;
	}
	catch (const json::parse_error& Error)
	{
		std::cerr << "JSON 파싱 실패: "
			<< Error.what()
			<< '\n';

		return false;
	}

	FPRenderTargetTexture2DInfo RenderTargetInfo;

	RenderTargetInfo.Name = JsonRenderTargetData["Name"].get<std::string>();
	RenderTargetInfo.Type = JsonRenderTargetData["Type"].get<std::string>();
	RenderTargetInfo.ScaleX = JsonRenderTargetData["ScaleX"].get<float>();
	RenderTargetInfo.ScaleY = JsonRenderTargetData["ScaleY"].get<float>();
	RenderTargetInfo.SizeX = 0;
	RenderTargetInfo.SizeY = 0;
	RenderTargetInfo.RenderTragetFormat = StringToFPRenderTargetFormat(JsonRenderTargetData["RenderTargetFormat"].get<std::string>());

	const json& ClearColor = JsonRenderTargetData["ClearColor"];
	RenderTargetInfo.ClearColor = FPVector4(ClearColor[0].get<float>(), ClearColor[1].get<float>(), ClearColor[2].get<float>(), ClearColor[3].get<float>());

	RenderTargetInfo.MipMap = JsonRenderTargetData["MipMap"].get<bool>();
	RenderTargetInfo.Owner = AssetOwner::Engine;

	if (AssetManager->HasBuiltInRenderTargetTexture2DData(RenderTargetInfo.Name))
	{
		std::cout << "같은 이름의 BuiltIn RenderTarget이 존재합니다." << "\n";
		return false;
	}

	AssetManager->AddBuiltInRenderTargetTexture2DData(RenderTargetInfo.Name, RenderTargetInfo);

	return true;
}

bool FPAssetLoader::LoadBuiltInDepthStencil(const std::string& BuiltInDepthStencilPath)
{
	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	std::ifstream File(FPPathManager::Get().GetEngineAssetPath("BuiltIn/DepthStencil/" + BuiltInDepthStencilPath));

	if (!File.is_open())
	{
		std::cerr << BuiltInDepthStencilPath << ".json 파일 열기 실패\n";
		return false;
	}

	json JsonDepthStencilData;

	try
	{
		File >> JsonDepthStencilData;
	}
	catch (const json::parse_error& Error)
	{
		std::cerr << "JSON 파싱 실패: "
			<< Error.what()
			<< '\n';

		return false;
	}

	FPDepthStencilInfo DepthStencilInfo;

	DepthStencilInfo.Name = JsonDepthStencilData["Name"].get<std::string>();
	DepthStencilInfo.ScaleX = JsonDepthStencilData["ScaleX"].get<float>();
	DepthStencilInfo.ScaleY = JsonDepthStencilData["ScaleY"].get<float>();
	DepthStencilInfo.SizeX = 0;
	DepthStencilInfo.SizeY = 0;
	DepthStencilInfo.DepthStencilFormat = StringToFPDepthStencilFormat(JsonDepthStencilData["DepthStencilFormat"].get<std::string>());
	DepthStencilInfo.ClearDepth = JsonDepthStencilData["ClearDepth"].get<float>();
	DepthStencilInfo.ClearStencil = JsonDepthStencilData["ClearStencil"].get<unsigned int>();
	DepthStencilInfo.ShaderResource = JsonDepthStencilData["ShaderResource"].get<bool>();
	DepthStencilInfo.Owner = AssetOwner::Engine;

	if (AssetManager->HasBuiltInDepthStencilInfoData(DepthStencilInfo.Name))
	{
		std::cout << "같은 이름의 BuiltIn DepthStencil이 존재합니다." << "\n";
		return false;
	}

	AssetManager->AddBuiltInDepthStencilInfoData(DepthStencilInfo.Name, DepthStencilInfo);

	return true;
}

//Level 정보를 저장
bool FPAssetLoader::LoadLevelData(const std::string& LevelName, const std::string& LevelPath, AssetOwner EngineAsset)
{
	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
	if (AssetManager->HasLevelData(LevelName))
	{
		std::cout << "같은 이름의 Level이 존재합니다." << "\n";
		return false;
	}

	std::ifstream File(MakeAssetFilePath("Level/", LevelPath, EngineAsset));

	if (!File.is_open())
	{
		std::cerr << LevelName << ".json 파일 열기 실패\n";
		return false;
	}

	json JsonLevelData;

	try
	{
		File >> JsonLevelData;
	}
	catch (const json::parse_error& Error)
	{
		std::cerr << "JSON 파싱 실패: "
			<< Error.what()
			<< '\n';

		return false;
	}

	std::string GameModeName = JsonLevelData["gamemode"];
	AssetManager->AddGameModeData(LevelName, GameModeName);

	for (const json& ActorData : JsonLevelData["actors"])
	{
		std::string ClassName = ActorData["class"];
		std::string ActorName = ActorData["name"];

		const json& Transform = ActorData["transform"];
		const json& Location = Transform["location"];
		const json& Rotation = Transform["rotation"];
		const json& Scale = Transform["scale"];

		float LocationX = Location["x"];
		float LocationY = Location["y"];
		float LocationZ = Location["z"];

		float RotationX = Rotation["x"];
		float RotationY = Rotation["y"];
		float RotationZ = Rotation["z"];

		float ScaleX = Scale["x"];
		float ScaleY = Scale["y"];
		float ScaleZ = Scale["z"];

		FPActorData Data;

		Data.ClassName = ClassName;
		Data.ActorName = ActorName;

		Data.Location_x = LocationX;
		Data.Location_y = LocationY;
		Data.Location_z = LocationZ;

		Data.Rotation_x = RotationX;
		Data.Rotation_y = RotationY;
		Data.Rotation_z = RotationZ;

		Data.Scale_x = ScaleX;
		Data.Scale_y = ScaleY;
		Data.Scale_Z = ScaleZ;

		AssetManager->AddLevelData(LevelName, &Data);
	}

	return true;
}

//VertexShader
bool FPAssetLoader::LoadVertexShader(const std::string& ShaderPath, AssetOwner EngineAsset)
{
	std::ifstream File(MakeAssetFilePath("Shader/", ShaderPath, EngineAsset));

	if (!File.is_open())
	{
		std::cerr << ShaderPath << ".json 파일 열기 실패\n";
		return false;
	}

	json ShaderData;

	try
	{
		File >> ShaderData;
	}
	catch (const json::parse_error& Error)
	{
		std::cerr << "JSON 파싱 실패: "
			<< Error.what()
			<< '\n';

		return false;
	}

	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	FPVertexShaderData VertexShaderData;
	VertexShaderData.Name = ShaderData.at("Name").get<std::string>();
	VertexShaderData.Path = ShaderData.at("Path").get<std::string>();
	VertexShaderData.InputLayout = ShaderData.at("InputLayout").get<std::string>();
	VertexShaderData.Owner = EngineAsset;
	ParseInstanceBufferDefs(ShaderData, FPShaderType::VS, VertexShaderData.InstanceBufferDefs);

	AssetManager->AddVertexShaderData(VertexShaderData.Name, VertexShaderData);

	return true;
}

//PixelShader
bool FPAssetLoader::LoadPixelShader(const std::string& ShaderPath, AssetOwner EngineAsset)
{
	std::ifstream File(MakeAssetFilePath("Shader/", ShaderPath, EngineAsset));

	if (!File.is_open())
	{
		std::cerr << ShaderPath << ".json 파일 열기 실패\n";
		return false;
	}

	json ShaderData;

	try
	{
		File >> ShaderData;
	}
	catch (const json::parse_error& Error)
	{
		std::cerr << "JSON 파싱 실패: "
			<< Error.what()
			<< '\n';

		return false;
	}

	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	FPPixelShaderData PixelShaderData;
	PixelShaderData.Name = ShaderData.at("Name").get<std::string>();
	PixelShaderData.Path = ShaderData.at("Path").get<std::string>();
	PixelShaderData.Owner = EngineAsset;
	ParseInstanceBufferDefs(ShaderData, FPShaderType::PS, PixelShaderData.InstanceBufferDefs);

	AssetManager->AddPixelShaderData(PixelShaderData.Name, PixelShaderData);

	return true;
}

//GeometryShader (Cascade Shadow Map Layered Rendering 전용)
bool FPAssetLoader::LoadGeometryShader(const std::string& ShaderPath, AssetOwner EngineAsset)
{
	std::ifstream File(MakeAssetFilePath("Shader/", ShaderPath, EngineAsset));

	if (!File.is_open())
	{
		std::cerr << ShaderPath << ".json 파일 열기 실패\n";
		return false;
	}

	json ShaderData;

	try
	{
		File >> ShaderData;
	}
	catch (const json::parse_error& Error)
	{
		std::cerr << "JSON 파싱 실패: "
			<< Error.what()
			<< '\n';

		return false;
	}

	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	FPGeometryShaderInfo GeometryShaderInfo;
	GeometryShaderInfo.Name = ShaderData.at("Name").get<std::string>();
	GeometryShaderInfo.Path = ShaderData.at("Path").get<std::string>();
	GeometryShaderInfo.Owner = EngineAsset;

	AssetManager->AddGeometryShaderInfo(GeometryShaderInfo.Name, GeometryShaderInfo);

	return true;
}


//StaticMesh
bool FPAssetLoader::LoadStaticMesh(const std::string& StaticMeshPath, AssetOwner EngineAsset)
{
	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	std::ifstream File(MakeAssetFilePath("StaticMesh/", StaticMeshPath, EngineAsset));

	if (!File.is_open())
	{
		std::cerr << StaticMeshPath << ".json 파일 열기 실패\n";
		return false;
	}

	json JsonStaticMeshData;

	try
	{
		File >> JsonStaticMeshData;
	}
	catch (const json::parse_error& Error)
	{
		std::cerr << "JSON 파싱 실패: "
			<< Error.what()
			<< '\n';

		return false;
	}

	FPStaticMeshData Data;
	Data.Name = JsonStaticMeshData.at("Name").get<std::string>();
	Data.NodeName = JsonStaticMeshData.at("NodeName").get<std::string>();

	if (AssetManager->HasStaticMeshData(Data.Name))
	{
		std::cout << "같은 이름의 StaticMesh가 존재합니다." << "\n";
		return false;
	}

	// MeshData 배열
	if (JsonStaticMeshData.contains("MeshData") && JsonStaticMeshData.at("MeshData").is_array())
	{
		for (const auto& Mesh : JsonStaticMeshData.at("MeshData"))
		{
			Data.MeshPath = Mesh.at("Path").get<std::string>();

			Data.MeshTopology = StringToTopology(Mesh.at("Topology").get<std::string>());
		}
	}

	if (JsonStaticMeshData.contains("Sockets") && JsonStaticMeshData["Sockets"].is_array())
	{
		for (const json& SocketData : JsonStaticMeshData["Sockets"])
		{
			std::string SocketName = SocketData["Name"];

			const json& Transform = SocketData["Transform"];
			const json& Location = Transform["Location"];
			const json& Rotation = Transform["Rotation"];
			const json& Scale = Transform["Scale"];

			float LocationX = Location["x"];
			float LocationY = Location["y"];
			float LocationZ = Location["z"];

			float RotationX = Rotation["x"];
			float RotationY = Rotation["y"];
			float RotationZ = Rotation["z"];

			float ScaleX = Scale["x"];
			float ScaleY = Scale["y"];
			float ScaleZ = Scale["z"];

			SOCKET_TRANSFORM SocketTransform;
			SocketTransform.SocketName = SocketName;
			SocketTransform.Location_x = LocationX;
			SocketTransform.Location_y = LocationY;
			SocketTransform.Location_z = LocationZ;

			SocketTransform.Rotation_x = RotationX;
			SocketTransform.Rotation_y = RotationY;
			SocketTransform.Rotation_z = RotationZ;

			SocketTransform.Scale_x = ScaleX;
			SocketTransform.Scale_y = ScaleY;
			SocketTransform.Scale_Z = ScaleZ;

			Data.Sockets.push_back(SocketTransform);
		}
	}


	//Material 값 일단 Maapping해서 들고 있기
	if (JsonStaticMeshData.contains("Material") && JsonStaticMeshData.at("Material").is_object())
	{
		const json& Material = JsonStaticMeshData.at("Material");

		Data.MaterialName = Material.value("Name", std::string{});
	}

	Data.Owner = EngineAsset;

	AssetManager->AddStaticMeshData(Data.Name, &Data);

	return true;
}

//Texture
bool FPAssetLoader::LoadTexture(const std::string& TexturePath, AssetOwner EngineAsset)
{
	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	std::ifstream File(MakeAssetFilePath("Texture/", TexturePath, EngineAsset));

	if (!File.is_open())
	{
		std::cerr << TexturePath << "파일 열기 실패\n";
		return false;
	}

	json JsonTextureData;

	try
	{
		File >> JsonTextureData;
	}
	catch (const json::parse_error& Error)
	{
		std::cerr << "JSON 파싱 실패: "
			<< Error.what()
			<< '\n';

		return false;
	}

	FPTextureInfo TextureInfo;

	TextureInfo.Name = JsonTextureData["Name"].get<std::string>();
	TextureInfo.Path = JsonTextureData["Path"].get<std::string>();
	TextureInfo.Type = JsonTextureData["Type"].get<std::string>();
	TextureInfo.CubeMap = JsonTextureData.value("CubeMap", false);
	TextureInfo.Owner = EngineAsset;

	if (AssetManager->HasTextureData(TextureInfo.Name))
	{
		std::cout << "같은 이름의 Texture가 존재합니다." << "\n";
		return false;
	}

	//AssetManager에 Load한 정보 등록
	AssetManager->AddTextureInfoData(TextureInfo.Name, TextureInfo);

	return true;
}

bool FPAssetLoader::LoadTexture2DArray(const std::string& Texture2DArrayPath, AssetOwner EngineAsset)
{
	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	std::ifstream File(MakeAssetFilePath("Texture2DArray/", Texture2DArrayPath, EngineAsset));

	if (!File.is_open())
	{
		std::cerr << Texture2DArrayPath << "파일 열기 실패\n";
		return false;
	}

	json JsonTextureArrayData;

	try
	{
		File >> JsonTextureArrayData;
	}
	catch (const json::parse_error& Error)
	{
		std::cerr << "JSON 파싱 실패: "
			<< Error.what()
			<< '\n';

		return false;
	}

	FPTextureArrayInfo TextureArrayInfo;

	TextureArrayInfo.Name = JsonTextureArrayData["Name"].get<std::string>();
	TextureArrayInfo.Width = JsonTextureArrayData["Width"].get<unsigned int>();
	TextureArrayInfo.Height = JsonTextureArrayData["Height"].get<unsigned int>();
	TextureArrayInfo.ArraySize = JsonTextureArrayData["ArraySize"].get<unsigned int>();

	for (const auto& SourceTexture : JsonTextureArrayData["SourceTextures"])
	{
		TextureArrayInfo.SourceTextures.push_back(SourceTexture.get<std::string>());
	}

	TextureArrayInfo.Owner = EngineAsset;

	if (AssetManager->HasTextureArrayInfoData(TextureArrayInfo.Name))
	{
		std::cout << "같은 이름의 Texture2DArray가 존재합니다." << "\n";
		return false;
	}

	//AssetManager에 Load한 정보 등록
	AssetManager->AddTextureArrayInfoData(TextureArrayInfo.Name, TextureArrayInfo);

	return true;
}

//Material Data Loader
namespace
{
	//Material JSON 의 "OceanMaterial" 항목을 읽고 검증함. 잘못된 값이 있으면 이유를 출력하고 false 를 반환함 (이 경우 Asset 을 등록하지 않음)
	bool ParseOceanMaterial(const json& OceanJson, const std::string& MaterialName, FPOceanMaterialData& Out)
	{
		auto Fail = [&](const std::string& Reason)
		{
			std::cerr << "[OceanMaterial] " << MaterialName << " : " << Reason << "\n";
			return false;
		};

		try
		{
			//Wave
			const json& Waves = OceanJson.at("Waves");
			if (!Waves.is_array() || Waves.empty() || Waves.size() > MaxOceanWaves)
			{
				return Fail("Waves 는 1 ~ " + std::to_string(MaxOceanWaves) + " 개의 배열이어야 합니다.");
			}

			Out.WaveCount = static_cast<uint32_t>(Waves.size());
			for (uint32_t i = 0; i < Out.WaveCount; ++i)
			{
				const json& WaveJson = Waves[i];
				const std::string Tag = "Waves[" + std::to_string(i) + "] ";

				const json& Direction = WaveJson.at("Direction");
				if (!Direction.is_array() || Direction.size() != 2) { return Fail(Tag + "Direction 은 [x, z] 여야 합니다."); }

				WaveParameter& Wave = Out.Waves[i];
				Wave.dx = Direction[0].get<float>();
				Wave.dz = Direction[1].get<float>();
				Wave.Amplitude = WaveJson.at("Amplitude").get<float>();
				Wave.Wavelength = WaveJson.at("Wavelength").get<float>();
				Wave.Steepness = WaveJson.at("Steepness").get<float>();
				Wave.Phase = WaveJson.at("Phase").get<float>();

				if (!std::isfinite(Wave.dx) || !std::isfinite(Wave.dz) || (Wave.dx == 0.0f && Wave.dz == 0.0f)) { return Fail(Tag + "Direction 이 올바르지 않습니다."); }
				if (!std::isfinite(Wave.Amplitude) || Wave.Amplitude < 0.0f) { return Fail(Tag + "Amplitude 는 0 이상이어야 합니다."); }
				if (!std::isfinite(Wave.Wavelength) || Wave.Wavelength <= 0.0f) { return Fail(Tag + "Wavelength 는 0 보다 커야 합니다."); }
				if (!std::isfinite(Wave.Steepness) || Wave.Steepness < 0.0f || Wave.Steepness > 1.0f) { return Fail(Tag + "Steepness 는 0 ~ 1 이어야 합니다."); }
				if (!std::isfinite(Wave.Phase)) { return Fail(Tag + "Phase 가 올바르지 않습니다."); }
			}

			//WaterBump
			const json& Bumps = OceanJson.at("WaterBumpParameters");
			if (!Bumps.is_array() || Bumps.empty() || Bumps.size() > MaxBumpTexSize)
			{
				return Fail("WaterBumpParameters 는 1 ~ " + std::to_string(MaxBumpTexSize) + " 개의 배열이어야 합니다.");
			}

			Out.WaterBumpCount = static_cast<uint32_t>(Bumps.size());
			for (uint32_t i = 0; i < Out.WaterBumpCount; ++i)
			{
				const json& BumpJson = Bumps[i];
				const std::string Tag = "WaterBumpParameters[" + std::to_string(i) + "] ";

				WaterBumpParameter& Bump = Out.WaterBumpParameters[i];
				Bump.RepeatCount = BumpJson.at("RepeatCount").get<float>();
				Bump.ScrollSpeedU = BumpJson.at("ScrollSpeedU").get<float>();
				Bump.ScrollSpeedV = BumpJson.at("ScrollSpeedV").get<float>();

				if (!std::isfinite(Bump.RepeatCount) || Bump.RepeatCount <= 0.0f) { return Fail(Tag + "RepeatCount 는 0 보다 커야 합니다."); }
				if (!std::isfinite(Bump.ScrollSpeedU) || !std::isfinite(Bump.ScrollSpeedV)) { return Fail(Tag + "ScrollSpeed 가 올바르지 않습니다."); }
			}

			//Wave 진폭의 동적 변화 (선택 항목)
			if (OceanJson.contains("WaveVariation"))
			{
				const json& VariationJson = OceanJson.at("WaveVariation");
				FPOceanWaveVariationData& Variation = Out.WaveVariation;

				Variation.Enabled = VariationJson.value("Enabled", false);
				if (Variation.Enabled)
				{
					std::set<uint32_t> UsedIndices;
					for (const json& IndexJson : VariationJson.at("WaveIndices"))
					{
						if (!IndexJson.is_number_unsigned()) { return Fail("WaveVariation.WaveIndices 는 0 이상의 정수여야 합니다."); }

						const uint32_t Index = IndexJson.get<uint32_t>();
						if (Index >= Out.WaveCount) { return Fail("WaveVariation.WaveIndices 가 Wave 개수를 넘었습니다."); }
						if (!UsedIndices.insert(Index).second) { return Fail("WaveVariation.WaveIndices 에 중복된 값이 있습니다."); }

						Variation.WaveIndices.push_back(Index);
					}
					if (Variation.WaveIndices.empty()) { return Fail("WaveVariation.WaveIndices 가 비어 있습니다."); }

					Variation.MinAmplitudeScale = VariationJson.at("MinAmplitudeScale").get<float>();
					Variation.MaxAmplitudeScale = VariationJson.at("MaxAmplitudeScale").get<float>();
					Variation.MinChangeInterval = VariationJson.at("MinChangeInterval").get<float>();
					Variation.MaxChangeInterval = VariationJson.at("MaxChangeInterval").get<float>();
					Variation.TransitionTime = VariationJson.at("TransitionTime").get<float>();
					Variation.InitialIntervalStep = VariationJson.at("InitialIntervalStep").get<float>();

					const json& SeedJson = VariationJson.at("RandomSeed");
					if (!SeedJson.is_number_unsigned()) { return Fail("WaveVariation.RandomSeed 는 0 이상의 정수여야 합니다."); }
					Variation.RandomSeed = SeedJson.get<uint32_t>();

					if (!std::isfinite(Variation.MinAmplitudeScale) || !std::isfinite(Variation.MaxAmplitudeScale) ||
						Variation.MinAmplitudeScale < 0.0f || Variation.MinAmplitudeScale > Variation.MaxAmplitudeScale)
					{
						return Fail("WaveVariation 의 AmplitudeScale 은 0 <= Min <= Max 여야 합니다.");
					}
					if (!std::isfinite(Variation.MinChangeInterval) || !std::isfinite(Variation.MaxChangeInterval) ||
						Variation.MinChangeInterval < 0.0f || Variation.MinChangeInterval > Variation.MaxChangeInterval)
					{
						return Fail("WaveVariation 의 ChangeInterval 은 0 <= Min <= Max 여야 합니다.");
					}
					if (!std::isfinite(Variation.TransitionTime) || Variation.TransitionTime <= 0.0f) { return Fail("WaveVariation.TransitionTime 은 0 보다 커야 합니다."); }
					if (!std::isfinite(Variation.InitialIntervalStep) || Variation.InitialIntervalStep < 0.0f) { return Fail("WaveVariation.InitialIntervalStep 은 0 이상이어야 합니다."); }
				}
			}
		}
		catch (const json::exception& Error)
		{
			return Fail(std::string("JSON 형식 오류 : ") + Error.what());
		}

		return true;
	}
}

bool FPAssetLoader::LoadMaterial(const std::string& MaterialPath, AssetOwner EngineAsset)
{
	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	std::ifstream File(MakeAssetFilePath("Material/", MaterialPath, EngineAsset));

	if (!File.is_open())
	{
		std::cerr << MaterialPath << "파일 열기 실패\n";
		return false;
	}

	json JsonMaterialData;

	try
	{
		File >> JsonMaterialData;
	}
	catch (const json::parse_error& Error)
	{
		std::cerr << "JSON 파싱 실패: "
			<< Error.what()
			<< '\n';

		return false;
	}

	FPMaterialData MaterialData;

	// Material 객체
	const json& Material = JsonMaterialData.at("Material");

	MaterialData.Name = Material.at("Name").get<std::string>();

	MaterialData.VertexShader = Material.at("VertexShader").get<std::string>();

	MaterialData.PixelShader = Material.at("PixelShader").get<std::string>();

	//Two Side
	MaterialData.TwoSided = Material.value("TwoSided", false);

	MaterialData.BlendState = Material.value("BlendState", std::string("BS_ADD"));
	MaterialData.Detail = StringToFPMaterialDetail(Material.value("Details", std::string("Opaque")));
	MaterialData.bIsSky = Material.value("bIsSky", false);
	MaterialData.bUsePlanarForwardReflections = Material.value("bUsePlanarForwardReflections", false);


	//Material Parameter 정보 가져오기
	//"Parameters"는 Textures/Samplers와 마찬가지로 선택 항목 (없으면 빈 배열로 취급)
	const json Groups = Material.contains("Parameters") ? Material.at("Parameters") : json::array();

	for (const json& Group : Groups)
	{
		//VS, PS 인지 구분
		const FPShaderType Stage = StringToFPShaderType(Group.at("Type").get<std::string>());
		if (Stage == FPShaderType::None) { std::cout << "Material의 Type은 VS or PS여야 합니다!" << "\n"; }

		//상수 버퍼이름 가져오기
		const std::string CB = Group.at("ConstantBuffer").get<std::string>();

		//상수 버퍼에 있는 실수 데이터(float, float2, float3, float4) 내부 요소 가져오기
		const json Values = Group.at("Values");

		for (json::const_iterator It = Values.begin(); It != Values.end(); ++It)
		{
			FPFloatParameterData Entry;
			Entry.Type = Stage;
			Entry.ConstantBufferName = CB;
			Entry.ParameterName = It.key();

			const json& Value = It.value();

			if (Value.is_number())		// float 타입 처리
			{
				Entry.Values.push_back(Value.get<float>());
			}
			else if (Value.is_array())	// float2, float3, float4 처리, float[] ,float2[], float3[], float4[] 처리
			{
				for (const json& X : Value)
				{
					Entry.Values.push_back(X.get<float>());
				}
			}

			MaterialData.Parameters.push_back(std::move(Entry));
		}
	}

	// Texture 처리
	if (Material.contains("Textures"))
	{
		const json& Textures = Material.at("Textures");

		for (const json& T : Textures)
		{
			FPTextureParameterData Entry;
			Entry.Type = StringToFPShaderType(T.at("Type").get<std::string>());
			Entry.Parameter = T.at("Parameter").get<std::string>();
			Entry.Name = T.at("Asset").get<std::string>();

			const std::string TextureType = T.at("TextureType").get<std::string>();
			if (TextureType != "Texture2D" && TextureType != "Texture2DArray" && TextureType != "RenderTargetTexture2D" && TextureType != "DepthStencilTexture2D" && TextureType != "StencilTexture2D" && TextureType != "CubeMap") { std::cout << "Texture2D, Texture2DArray, CubeMap외의 Type이 사용됨"; }

			Entry.TextureType = StringToTextureType(TextureType);

			//Texture 배열에 대한 처리
			json::const_iterator It = T.find("ArrayIndex");
			if (It == T.end()) Entry.ArrayIndex = 0;
			else
			{
				const uint64_t Raw = It->get<uint64_t>();
				Entry.ArrayIndex = static_cast<unsigned int>(Raw);
			}

			MaterialData.NamedTextures.push_back(std::move(Entry));
		}
	}

	// Sampler 처리
	if (Material.contains("Samplers"))
	{
		const json& Samplers = Material.at("Samplers");

		for (const json& S : Samplers)
		{
			FPSamplerParameterData Entry;
			Entry.Type = StringToFPShaderType(S.at("Type").get<std::string>());
			Entry.Parameter = S.at("Parameter").get<std::string>();

			//Sampler 배열에 대한 처리
			json::const_iterator It = S.find("ArrayIndex");
			if (It == S.end()) Entry.ArrayIndex = 0;
			else
			{
				const uint64_t Raw = It->get<uint64_t>();
				Entry.ArrayIndex = static_cast<unsigned int>(Raw);
			}

			Entry.SamplerType = S.at("SamplerType").get<std::string>();
			MaterialData.NamedSamplers.push_back(std::move(Entry));
		}
	}

	MaterialData.Owner = EngineAsset;

	//"OceanMaterial" 항목이 있으면 Ocean 전용 Asset 으로만 등록함 (일반 Material 로 중복 등록하지 않음)
	if (JsonMaterialData.contains("OceanMaterial"))
	{
		if (AssetManager->HasMaterialData(MaterialData.Name))
		{
			std::cerr << "[OceanMaterial] 일반 Material 로 이미 등록된 이름입니다 : " << MaterialData.Name << "\n";
			return false;
		}

		FPOceanMaterialData OceanData;
		if (!ParseOceanMaterial(JsonMaterialData.at("OceanMaterial"), MaterialData.Name, OceanData))
		{
			return false;
		}

		OceanData.MaterialData = std::move(MaterialData);
		AssetManager->AddOceanMaterialData(OceanData.MaterialData.Name, OceanData);

		return true;
	}

	if (AssetManager->HasOceanMaterialData(MaterialData.Name))
	{
		std::cerr << "[Material] OceanMaterial 로 이미 등록된 이름입니다 : " << MaterialData.Name << "\n";
		return false;
	}

	AssetManager->AddMaterialData(MaterialData.Name, MaterialData);

	return true;
}

bool FPAssetLoader::LoadRenderTargetTexture2D(const std::string& RenderTargetTexture2DPath, AssetOwner EngineAsset)
{
	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	std::ifstream File(MakeAssetFilePath("RenderTarget/", RenderTargetTexture2DPath, EngineAsset));

	if (!File.is_open())
	{
		std::cerr << RenderTargetTexture2DPath << "파일 열기 실패\n";
		return false;
	}

	json JsonRenderTargetData;

	try
	{
		File >> JsonRenderTargetData;
	}
	catch (const json::parse_error& Error)
	{
		std::cerr << "JSON 파싱 실패: "
			<< Error.what()
			<< '\n';

		return false;
	}

	FPRenderTargetTexture2DInfo RenderTargetInfo;

	RenderTargetInfo.Name = JsonRenderTargetData["Name"].get<std::string>();
	RenderTargetInfo.Type = JsonRenderTargetData["Type"].get<std::string>();
	RenderTargetInfo.SizeX = JsonRenderTargetData["SizeX"].get<unsigned int>();
	RenderTargetInfo.SizeY = JsonRenderTargetData["SizeY"].get<unsigned int>();
	RenderTargetInfo.RenderTragetFormat = StringToFPRenderTargetFormat(JsonRenderTargetData["RenderTargetFormat"].get<std::string>());

	const json& ClearColor = JsonRenderTargetData["ClearColor"];
	RenderTargetInfo.ClearColor = FPVector4(ClearColor[0].get<float>(), ClearColor[1].get<float>(), ClearColor[2].get<float>(), ClearColor[3].get<float>());

	RenderTargetInfo.MSAA = JsonRenderTargetData["MSAA"].get<unsigned int>();
	RenderTargetInfo.MipMap = JsonRenderTargetData["MipMap"].get<bool>();
	RenderTargetInfo.Owner = EngineAsset;

	if (AssetManager->HasRenderTargetTexture2DData(RenderTargetInfo.Name))
	{
		std::cout << "같은 이름의 RenderTarget이 존재합니다." << "\n";
		return false;
	}

	//AssetManager에 Load한 정보 등록
	AssetManager->AddRenderTargetTexture2DData(RenderTargetInfo.Name, RenderTargetInfo);

	return true;
}

bool FPAssetLoader::LoadDepthStencil(const std::string& DepthStencilPath, AssetOwner EngineAsset)
{
	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	std::ifstream File(MakeAssetFilePath("DepthStencil/", DepthStencilPath, EngineAsset));

	if (!File.is_open())
	{
		std::cerr << DepthStencilPath << "파일 열기 실패\n";
		return false;
	}

	json JsonDepthStencilData;

	try
	{
		File >> JsonDepthStencilData;
	}
	catch (const json::parse_error& Error)
	{
		std::cerr << "JSON 파싱 실패: "
			<< Error.what()
			<< '\n';

		return false;
	}

	FPDepthStencilInfo DepthStencilInfo;

	DepthStencilInfo.Name = JsonDepthStencilData["Name"].get<std::string>();
	DepthStencilInfo.SizeX = JsonDepthStencilData["SizeX"].get<unsigned int>();
	DepthStencilInfo.SizeY = JsonDepthStencilData["SizeY"].get<unsigned int>();
	DepthStencilInfo.DepthStencilFormat = StringToFPDepthStencilFormat(JsonDepthStencilData["DepthStencilFormat"].get<std::string>());
	DepthStencilInfo.ClearDepth = JsonDepthStencilData["ClearDepth"].get<float>();
	DepthStencilInfo.ClearStencil = JsonDepthStencilData["ClearStencil"].get<unsigned int>();
	DepthStencilInfo.MSAA = JsonDepthStencilData["MSAA"].get<unsigned int>();
	DepthStencilInfo.ShaderResource = JsonDepthStencilData["ShaderResource"].get<bool>();
	DepthStencilInfo.Owner = EngineAsset;

	if (AssetManager->HasDepthStencilInfoData(DepthStencilInfo.Name))
	{
		std::cout << "같은 이름의 DepthStencil이 존재합니다." << "\n";
		return false;
	}

	//AssetManager에 Load한 정보 등록
	AssetManager->AddDepthStencilInfoData(DepthStencilInfo.Name, DepthStencilInfo);

	return true;
}

bool FPAssetLoader::LoadDepthStencilArray(const std::string& DepthStencilArrayPath, AssetOwner EngineAsset)
{
	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	std::ifstream File(MakeAssetFilePath("DepthStencilArray/", DepthStencilArrayPath, EngineAsset));

	if (!File.is_open())
	{
		std::cerr << DepthStencilArrayPath << "파일 열기 실패\n";
		return false;
	}

	json JsonDepthStencilArrayData;

	try
	{
		File >> JsonDepthStencilArrayData;
	}
	catch (const json::parse_error& Error)
	{
		std::cerr << "JSON 파싱 실패: "
			<< Error.what()
			<< '\n';

		return false;
	}

	FPDepthStencilArrayInfo DepthStencilArrayInfo;

	DepthStencilArrayInfo.Name = JsonDepthStencilArrayData["Name"].get<std::string>();
	DepthStencilArrayInfo.SizeX = JsonDepthStencilArrayData["SizeX"].get<unsigned int>();
	DepthStencilArrayInfo.SizeY = JsonDepthStencilArrayData["SizeY"].get<unsigned int>();
	DepthStencilArrayInfo.DepthStencilFormat = StringToFPDepthStencilFormat(JsonDepthStencilArrayData["DepthStencilFormat"].get<std::string>());
	DepthStencilArrayInfo.ArraySize = JsonDepthStencilArrayData["ArraySize"].get<int>();
	DepthStencilArrayInfo.ClearDepth = JsonDepthStencilArrayData["ClearDepth"].get<float>();
	DepthStencilArrayInfo.ClearStencil = JsonDepthStencilArrayData["ClearStencil"].get<unsigned int>();
	DepthStencilArrayInfo.MSAA = JsonDepthStencilArrayData["MSAA"].get<unsigned int>();
	DepthStencilArrayInfo.ShaderResource = JsonDepthStencilArrayData["ShaderResource"].get<bool>();
	DepthStencilArrayInfo.Owner = EngineAsset;

	if (AssetManager->HasDepthStencilArrayInfoData(DepthStencilArrayInfo.Name))
	{
		std::cout << "같은 이름의 DepthStencil Array가 존재합니다." << "\n";
		return false;
	}

	//AssetManager에 Load한 정보 등록
	AssetManager->AddDepthStencilArrayInfoData(DepthStencilArrayInfo.Name, DepthStencilArrayInfo);

	return true;
}

bool FPAssetLoader::LoadDepthStencilState(const std::string& DepthStencilStatePath, AssetOwner EngineAsset)
{
	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	std::ifstream File(MakeAssetFilePath("DepthStencilState/", DepthStencilStatePath, EngineAsset));

	if (!File.is_open())
	{
		std::cerr << DepthStencilStatePath << "파일 열기 실패\n";
		return false;
	}

	json JsonDepthStencilStateData;

	try
	{
		File >> JsonDepthStencilStateData;
	}
	catch (const json::parse_error& Error)
	{
		std::cerr << "JSON 파싱 실패: "
			<< Error.what()
			<< '\n';

		return false;
	}

	FPDepthStencilStateInfo DepthStencilStateInfo;

	DepthStencilStateInfo.Name = JsonDepthStencilStateData["Name"].get<std::string>();

	DepthStencilStateInfo.DepthEnable = JsonDepthStencilStateData["DepthEnable"].get<bool>();
	DepthStencilStateInfo.DepthWriteMask = StringToFPDepthWriteMask(JsonDepthStencilStateData["DepthWriteMask"].get<std::string>());
	DepthStencilStateInfo.DepthFunc = StringToFPCompraisonFunc(JsonDepthStencilStateData["DepthFunc"].get<std::string>());

	DepthStencilStateInfo.StencilEnable = JsonDepthStencilStateData["StencilEnable"].get<bool>();
	DepthStencilStateInfo.StencilReadMask = JsonDepthStencilStateData["StencilReadMask"].get<unsigned int>();
	DepthStencilStateInfo.StencilWriteMask = JsonDepthStencilStateData["StencilWriteMask"].get<unsigned int>();

	const json& FrontFace = JsonDepthStencilStateData.at("FrontFace");
	DepthStencilStateInfo.FrontFaceStencilFailOp = StringToFPStencilOP(FrontFace["StencilFailOp"].get<std::string>());
	DepthStencilStateInfo.FrontStencilDepthFailOp = StringToFPStencilOP(FrontFace["StencilDepthFailOp"].get<std::string>());
	DepthStencilStateInfo.FrontStencilPassOp = StringToFPStencilOP(FrontFace["StencilPassOp"].get<std::string>());
	DepthStencilStateInfo.FrontStencilFunc = StringToFPCompraisonFunc(FrontFace["StencilFunc"].get<std::string>());

	const json& BackFace = JsonDepthStencilStateData.at("BackFace");
	DepthStencilStateInfo.BackFaceStencilFailOp = StringToFPStencilOP(BackFace["StencilFailOp"].get<std::string>());
	DepthStencilStateInfo.BackStencilDepthFailOp = StringToFPStencilOP(BackFace["StencilDepthFailOp"].get<std::string>());
	DepthStencilStateInfo.BackStencilPassOp = StringToFPStencilOP(BackFace["StencilPassOp"].get<std::string>());
	DepthStencilStateInfo.BackStencilFunc = StringToFPCompraisonFunc(BackFace["StencilFunc"].get<std::string>());

	DepthStencilStateInfo.Owner = EngineAsset;

	if (AssetManager->HasDepthStencilStateInfoData(DepthStencilStateInfo.Name))
	{
		std::cout << "같은 이름의 DepthStencilState가 존재합니다." << "\n";
		return false;
	}

	//AssetManager에 Load한 정보 등록
	AssetManager->AddDepthStencilStateInfoData(DepthStencilStateInfo.Name, DepthStencilStateInfo);

	return true;
}

bool FPAssetLoader::LoadBlendState(const std::string& BlendStatePath, AssetOwner EngineAsset)
{
	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	std::ifstream File(MakeAssetFilePath("BlendState/", BlendStatePath, EngineAsset));

	if (!File.is_open())
	{
		std::cerr << BlendStatePath << "파일 열기 실패\n";
		return false;
	}

	json JsonBlendStateData;

	try
	{
		File >> JsonBlendStateData;
	}
	catch (const json::parse_error& Error)
	{
		std::cerr << "JSON 파싱 실패: "
			<< Error.what()
			<< '\n';

		return false;
	}

	FPBlendStateInfo BlendStateInfo;

	BlendStateInfo.Name = JsonBlendStateData["Name"].get<std::string>();

	BlendStateInfo.AlphaToCoverageEnable = JsonBlendStateData["AlphaToCoverageEnable"].get<bool>();
	BlendStateInfo.IndependentBlendEnable = JsonBlendStateData["IndependentBlendEnable"].get<bool>();

	const json& RenderTargets = JsonBlendStateData.at("RenderTargets");
	for (const json& RenderTargetData : RenderTargets)
	{
		FPRenderTargetBlendDesc RTBlendDesc;

		RTBlendDesc.BlendEnable = RenderTargetData["BlendEnable"].get<bool>();
		RTBlendDesc.SrcBlend = StringToFPBlend(RenderTargetData["SrcBlend"].get<std::string>());
		RTBlendDesc.DestBlend = StringToFPBlend(RenderTargetData["DestBlend"].get<std::string>());
		RTBlendDesc.BlendOp = StringToFPBlendOp(RenderTargetData["BlendOp"].get<std::string>());

		RTBlendDesc.SrcBlendAlpha = StringToFPBlend(RenderTargetData["SrcBlendAlpha"].get<std::string>());
		RTBlendDesc.DestBlendAlpha = StringToFPBlend(RenderTargetData["DestBlendAlpha"].get<std::string>());
		RTBlendDesc.BlendOpAlpha = StringToFPBlendOp(RenderTargetData["BlendOpAlpha"].get<std::string>());

		for (const json& WriteMask : RenderTargetData.at("RenderTargetWriteMask"))
		{
			RTBlendDesc.RenderTargetWriteMask.push_back(StringToFPColorWriteMask(WriteMask.get<std::string>()));
		}

		BlendStateInfo.RenderTargets.push_back(RTBlendDesc);
	}

	BlendStateInfo.Owner = EngineAsset;

	if (AssetManager->HasBlendStateInfoData(BlendStateInfo.Name))
	{
		std::cout << "같은 이름의 BlendState가 존재합니다." << "\n";
		return false;
	}

	//AssetManager에 Load한 정보 등록
	AssetManager->AddBlendStateInfoData(BlendStateInfo.Name, BlendStateInfo);

	return true;
}

bool FPAssetLoader::LoadRasterizerState(const std::string& RasterizerStatePath, AssetOwner EngineAsset)
{
	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	std::ifstream File(MakeAssetFilePath("RasterizerState/", RasterizerStatePath, EngineAsset));

	if (!File.is_open())
	{
		std::cerr << RasterizerStatePath << " file open failed\n";
		return false;
	}

	json JsonRasterizerStateData;

	try
	{
		File >> JsonRasterizerStateData;
	}
	catch (const json::parse_error& Error)
	{
		std::cerr << "JSON parse error: "
			<< Error.what()
			<< '\n';

		return false;
	}

	FPRasterizerStateInfo RasterizerStateInfo;

	RasterizerStateInfo.Name = JsonRasterizerStateData["Name"].get<std::string>();

	RasterizerStateInfo.FillMode = StringToFPFillMode(JsonRasterizerStateData["FillMode"].get<std::string>());
	RasterizerStateInfo.CullMode = StringToFPCullMode(JsonRasterizerStateData["CullMode"].get<std::string>());
	RasterizerStateInfo.FrontCounterClockwise = JsonRasterizerStateData.value("FrontCounterClockwise", false);

	RasterizerStateInfo.DepthBias = JsonRasterizerStateData.value("DepthBias", 0);
	RasterizerStateInfo.DepthBiasClamp = JsonRasterizerStateData.value("DepthBiasClamp", 0.0f);
	RasterizerStateInfo.SlopeScaledDepthBias = JsonRasterizerStateData.value("SlopeScaledDepthBias", 0.0f);

	RasterizerStateInfo.DepthClipEnable = JsonRasterizerStateData.value("DepthClipEnable", true);
	RasterizerStateInfo.ScissorEnable = JsonRasterizerStateData.value("ScissorEnable", false);
	RasterizerStateInfo.MultisampleEnable = JsonRasterizerStateData.value("MultisampleEnable", true);
	RasterizerStateInfo.AntialiasedLineEnable = JsonRasterizerStateData.value("AntialiasedLineEnable", true);

	RasterizerStateInfo.Owner = EngineAsset;

	if (AssetManager->HasRasterizerStateInfoData(RasterizerStateInfo.Name))
	{
		std::cout << "Duplicate RasterizerState name." << "\n";
		return false;
	}

	AssetManager->AddRasterizerStateInfoData(RasterizerStateInfo.Name, RasterizerStateInfo);

	return true;
}

bool FPAssetLoader::LoadSamplerState(const std::string& SamplerStatePath, AssetOwner EngineAsset)
{
	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	std::ifstream File(MakeAssetFilePath("SamplerState/", SamplerStatePath, EngineAsset));

	if (!File.is_open())
	{
		std::cerr << SamplerStatePath << " file open failed\n";
		return false;
	}

	json JsonSamplerStateData;

	try
	{
		File >> JsonSamplerStateData;
	}
	catch (const json::parse_error& Error)
	{
		std::cerr << "JSON parse error: "
			<< Error.what()
			<< '\n';

		return false;
	}

	FPSamplerStateInfo SamplerStateInfo;

	SamplerStateInfo.Name = JsonSamplerStateData["Name"].get<std::string>();

	SamplerStateInfo.Filter = StringToFPSamplerFilterType(JsonSamplerStateData["Filter"].get<std::string>());
	SamplerStateInfo.AddressU = StringToFPTextureAddressMode(JsonSamplerStateData.value("AddressU", std::string("CLAMP")));
	SamplerStateInfo.AddressV = StringToFPTextureAddressMode(JsonSamplerStateData.value("AddressV", std::string("CLAMP")));
	SamplerStateInfo.AddressW = StringToFPTextureAddressMode(JsonSamplerStateData.value("AddressW", std::string("CLAMP")));

	SamplerStateInfo.ComparisonFunc = StringToFPCompraisonFunc(JsonSamplerStateData.value("ComparisonFunc", std::string("NERVER")));

	if (JsonSamplerStateData.contains("BorderColor"))
	{
		const json& BorderColor = JsonSamplerStateData["BorderColor"];
		SamplerStateInfo.BorderColor = FPVector4(BorderColor[0].get<float>(), BorderColor[1].get<float>(), BorderColor[2].get<float>(), BorderColor[3].get<float>());
	}
	else
	{
		SamplerStateInfo.BorderColor = FPVector4(1.0f, 1.0f, 1.0f, 1.0f);
	}

	SamplerStateInfo.MaxAnisotropy = JsonSamplerStateData.value("MaxAnisotropy", 1);
	SamplerStateInfo.MinLOD = JsonSamplerStateData.value("MinLOD", 0.0f);
	SamplerStateInfo.MaxLOD = JsonSamplerStateData.value("MaxLOD", 3.402823466e+38f);
	SamplerStateInfo.MipLODBias = JsonSamplerStateData.value("MipLODBias", 0.0f);

	SamplerStateInfo.Owner = EngineAsset;

	if (AssetManager->HasSamplerStateInfoData(SamplerStateInfo.Name))
	{
		std::cout << "Duplicate SamplerState name." << "\n";
		return false;
	}

	AssetManager->AddSamplerStateInfoData(SamplerStateInfo.Name, SamplerStateInfo);

	return true;
}

//Sound JSON 파일 로딩
bool FPAssetLoader::LoadSound(const std::string& SoundPath, AssetOwner EngineAsset)
{
	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	std::ifstream File(MakeAssetFilePath("Sound/", SoundPath, EngineAsset));

	if (!File.is_open())
	{
		std::cerr << SoundPath << " : 파일 열기 실패\n";
		return false;
	}

	json JsonSoundData;

	try
	{
		File >> JsonSoundData;
	}
	catch (const json::parse_error& Error)
	{
		std::cerr << "JSON 파싱 실패 : "
			<< Error.what()
			<< '\n';

		return false;
	}

	if (!JsonSoundData.contains("Name") || !JsonSoundData.contains("Path"))
	{
		std::cerr << SoundPath << " : Name 또는 Path 필드가 없습니다.\n";
		return false;
	}

	FPSoundInfo SoundInfo;

	SoundInfo.Name = JsonSoundData["Name"].get<std::string>();
	SoundInfo.Path = JsonSoundData["Path"].get<std::string>();
	SoundInfo.bStreaming = JsonSoundData.value("Streaming", false);
	SoundInfo.bSpatial = JsonSoundData.value("Spatial", true);
	SoundInfo.Owner = EngineAsset;

	if (AssetManager->HasSoundInfoData(SoundInfo.Name))
	{
		std::cout << SoundInfo.Name << " : 같은 이름의 Sound가 존재합니다." << "\n";
		return false;
	}

	//AssetManager에 Load한 정보 등록
	AssetManager->AddSoundInfoData(SoundInfo.Name, SoundInfo);

	return true;
}

////////////////////////////
//
// Font
//
//Font JSON : { "Name": "...", "Path": "<.sfont 상대 경로>", "LineSpacing": 0.0, "DefaultCharacter": 95 }
//  Path 는 Owner 의 Assets/Font 폴더 기준 상대 경로 (UTF-8). LineSpacing · DefaultCharacter 는 생략 가능
bool FPAssetLoader::LoadFont(const std::string& FontPath, AssetOwner Owner)
{
	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	std::ifstream File(MakeAssetFilePath("Font/", FontPath, Owner));

	if (!File.is_open())
	{
		std::cerr << FontPath << " : 파일 열기 실패\n";
		return false;
	}

	json JsonFontData;

	try
	{
		File >> JsonFontData;
	}
	catch (const json::parse_error& Error)
	{
		std::cerr << "JSON 파싱 실패 : " << Error.what() << '\n';
		return false;
	}

	if (!JsonFontData.contains("Name") || !JsonFontData.contains("Path") || !JsonFontData["Name"].is_string() || !JsonFontData["Path"].is_string())
	{
		std::cerr << FontPath << " : Name 또는 Path 필드가 없거나 문자열이 아닙니다.\n";
		return false;
	}

	FPFontInfo FontInfo;
	FontInfo.Name = JsonFontData["Name"].get<std::string>();
	FontInfo.Path = JsonFontData["Path"].get<std::string>();
	FontInfo.Owner = Owner;

	if (FontInfo.Name.empty())
	{
		std::cerr << FontPath << " : Name 이 비어 있습니다.\n";
		return false;
	}

	//Optional 필드 : 형식이 틀리면 조용히 기본값으로 두지 않고 실패로 알림
	if (JsonFontData.contains("LineSpacing"))
	{
		if (!JsonFontData["LineSpacing"].is_number() || JsonFontData["LineSpacing"].get<float>() < 0.0f)
		{
			std::cerr << FontPath << " : LineSpacing 은 0 이상의 숫자여야 합니다.\n";
			return false;
		}

		FontInfo.LineSpacing = JsonFontData["LineSpacing"].get<float>();
	}

	if (JsonFontData.contains("DefaultCharacter"))
	{
		if (!JsonFontData["DefaultCharacter"].is_number_unsigned() || JsonFontData["DefaultCharacter"].get<uint32_t>() > 0xFFFF)
		{
			std::cerr << FontPath << " : DefaultCharacter 는 0 ~ 65535 의 Unicode 값이어야 합니다.\n";
			return false;
		}

		FontInfo.DefaultCharacter = JsonFontData["DefaultCharacter"].get<uint32_t>();
	}

	//Font 파일 확장자와 경로 검증 : .sfont 만 허용하고 절대 경로 · Asset Root 밖으로 나가는 경로는 막음
	const std::filesystem::path RelativePath = std::filesystem::u8path(FontInfo.Path);
	std::string Extension = RelativePath.extension().string();
	std::transform(Extension.begin(), Extension.end(), Extension.begin(), [](unsigned char C) { return static_cast<char>(std::tolower(C)); });

	if (FontInfo.Path.empty() || Extension != ".sfont")
	{
		std::cerr << FontPath << " : Path 는 .sfont 파일이어야 합니다 : " << FontInfo.Path << '\n';
		return false;
	}

	if (RelativePath.is_absolute() || RelativePath.has_root_name() || RelativePath.has_root_directory())
	{
		std::cerr << FontPath << " : Path 는 Assets/Font 기준 상대 경로여야 합니다 : " << FontInfo.Path << '\n';
		return false;
	}

	for (const std::filesystem::path& Part : RelativePath.lexically_normal())
	{
		if (Part == "..")
		{
			std::cerr << FontPath << " : Path 가 Assets/Font 폴더를 벗어납니다 : " << FontInfo.Path << '\n';
			return false;
		}
	}

	if (AssetManager->HasFontInfoData(FontInfo.Name))
	{
		std::cout << FontInfo.Name << " : 같은 이름의 Font가 존재합니다." << "\n";
		return false;
	}

	//AssetManager에 Load한 정보만 등록 (SpriteFont 는 만들지 않음)
	AssetManager->AddFontInfoData(FontInfo.Name, FontInfo);

	return true;
}

////////////////////////////
//
// Asset Manifest
//
////////////////////////////

namespace
{
	//Manifest 에 쓸 수 있는 Asset Type. 처리 순서 = 이 표의 순서 (JSON 객체의 Key 순서에 의존하지 않음)
	//Asset 설명 데이터만 등록하는 단계라 Type 사이에 의존은 없지만, 기존 EngineLoader / GameProjectLoader 의 큰 흐름
	//(BuiltIn → Shader → RenderTarget · DepthStencil · State → Texture → StaticMesh → Material → Sound → Font) 을 유지함
	enum class EAssetKind
	{
		BuiltInStaticMesh,
		BuiltInMaterial,
		BuiltInVertexShader,
		BuiltInPixelShader,
		BuiltInRenderTargetTexture2D,
		BuiltInDepthStencil,
		VertexShader,
		PixelShader,
		GeometryShader,
		RenderTargetTexture2D,
		DepthStencil,
		DepthStencilArray,
		DepthStencilState,
		BlendState,
		RasterizerState,
		SamplerState,
		Texture,
		Texture2DArray,
		StaticMesh,
		Material,
		Sound,
		Font
	};

	struct FAssetKindInfo
	{
		const char* Key;	//Manifest 의 JSON Key = Type 이름
		EAssetKind Kind;
		bool bBuiltIn;		//BuiltIn Asset 은 AssetOwner::Engine 에서만 등록 가능
	};

	const FAssetKindInfo AssetKinds[] =
	{
		{ "BuiltInStaticMesh",              EAssetKind::BuiltInStaticMesh,              true },
		{ "BuiltInMaterial",                EAssetKind::BuiltInMaterial,                true },
		{ "BuiltInVertexShader",            EAssetKind::BuiltInVertexShader,            true },
		{ "BuiltInPixelShader",             EAssetKind::BuiltInPixelShader,             true },
		{ "BuiltInRenderTargetTexture2D",   EAssetKind::BuiltInRenderTargetTexture2D,   true },
		{ "BuiltInDepthStencil",            EAssetKind::BuiltInDepthStencil,            true },
		{ "VertexShader",                   EAssetKind::VertexShader,                   false },
		{ "PixelShader",                    EAssetKind::PixelShader,                    false },
		{ "GeometryShader",                 EAssetKind::GeometryShader,                 false },
		{ "RenderTargetTexture2D",          EAssetKind::RenderTargetTexture2D,          false },
		{ "DepthStencil",                   EAssetKind::DepthStencil,                   false },
		{ "DepthStencilArray",              EAssetKind::DepthStencilArray,              false },
		{ "DepthStencilState",              EAssetKind::DepthStencilState,              false },
		{ "BlendState",                     EAssetKind::BlendState,                     false },
		{ "RasterizerState",                EAssetKind::RasterizerState,                false },
		{ "SamplerState",                   EAssetKind::SamplerState,                   false },
		{ "Texture",                        EAssetKind::Texture,                        false },
		{ "Texture2DArray",                 EAssetKind::Texture2DArray,                 false },
		{ "StaticMesh",                     EAssetKind::StaticMesh,                     false },
		{ "Material",                       EAssetKind::Material,                       false },
		{ "Sound",                          EAssetKind::Sound,                          false },
		{ "Font",                           EAssetKind::Font,                           false },
	};

	//Asset Type 에 맞는 기존 Load 함수를 호출 (Manifest 는 Asset 설명 데이터 등록만 요청하고 GPU Resource 는 만들지 않음)
	bool DispatchLoad(FPAssetLoader& Loader, EAssetKind Kind, const std::string& AssetPath, AssetOwner Owner)
	{
		switch (Kind)
		{
		case EAssetKind::BuiltInStaticMesh:				return Loader.LoadBuiltInStaticMesh(AssetPath);
		case EAssetKind::BuiltInMaterial:				return Loader.LoadBuiltInMaterial(AssetPath);
		case EAssetKind::BuiltInVertexShader:			return Loader.LoadBuiltInVertexShader(AssetPath);
		case EAssetKind::BuiltInPixelShader:			return Loader.LoadBuiltInPixelShader(AssetPath);
		case EAssetKind::BuiltInRenderTargetTexture2D:	return Loader.LoadBuiltInRenderTargetTexture2D(AssetPath);
		case EAssetKind::BuiltInDepthStencil:			return Loader.LoadBuiltInDepthStencil(AssetPath);
		case EAssetKind::VertexShader:					return Loader.LoadVertexShader(AssetPath, Owner);
		case EAssetKind::PixelShader:					return Loader.LoadPixelShader(AssetPath, Owner);
		case EAssetKind::GeometryShader:				return Loader.LoadGeometryShader(AssetPath, Owner);
		case EAssetKind::RenderTargetTexture2D:			return Loader.LoadRenderTargetTexture2D(AssetPath, Owner);
		case EAssetKind::DepthStencil:					return Loader.LoadDepthStencil(AssetPath, Owner);
		case EAssetKind::DepthStencilArray:				return Loader.LoadDepthStencilArray(AssetPath, Owner);
		case EAssetKind::DepthStencilState:				return Loader.LoadDepthStencilState(AssetPath, Owner);
		case EAssetKind::BlendState:					return Loader.LoadBlendState(AssetPath, Owner);
		case EAssetKind::RasterizerState:				return Loader.LoadRasterizerState(AssetPath, Owner);
		case EAssetKind::SamplerState:					return Loader.LoadSamplerState(AssetPath, Owner);
		case EAssetKind::Texture:						return Loader.LoadTexture(AssetPath, Owner);
		case EAssetKind::Texture2DArray:				return Loader.LoadTexture2DArray(AssetPath, Owner);
		case EAssetKind::StaticMesh:					return Loader.LoadStaticMesh(AssetPath, Owner);
		case EAssetKind::Material:						return Loader.LoadMaterial(AssetPath, Owner);
		case EAssetKind::Sound:							return Loader.LoadSound(AssetPath, Owner);
		case EAssetKind::Font:							return Loader.LoadFont(AssetPath, Owner);
		}

		return false;
	}

	const char* OwnerName(AssetOwner Owner)
	{
		return (Owner == AssetOwner::Engine) ? "Engine" : "User";
	}

	//Asset 상대 경로를 검사하고 정규화 (Asset Root 밖으로 나가거나 절대 경로면 false)
	//흔한 경우("A/B.json" 처럼 이미 정규화된 경로)는 문자열을 훑기만 하고, 정규화가 필요할 때만 filesystem 을 씀
	bool NormalizeAssetPath(const std::string& AssetPath, std::string& OutPath)
	{
		if (AssetPath.empty()) return false;

		bool bNeedNormalize = (AssetPath.front() == '/');

		for (size_t i = 0; i < AssetPath.size() && !bNeedNormalize; ++i)
		{
			const char C = AssetPath[i];

			//역슬래시 · 드라이브(:) · "//" · "/./" · "../" 는 정규화 대상
			if (C == '\\' || C == ':') bNeedNormalize = true;
			else if (C == '/' && i + 1 < AssetPath.size() && AssetPath[i + 1] == '/') bNeedNormalize = true;
			else if (C == '.' && (i == 0 || AssetPath[i - 1] == '/') && i + 1 < AssetPath.size() && (AssetPath[i + 1] == '/' || AssetPath[i + 1] == '.')) bNeedNormalize = true;
		}

		if (!bNeedNormalize)
		{
			OutPath = AssetPath;
			return true;
		}

		const std::filesystem::path Path(AssetPath);
		if (Path.is_absolute() || Path.has_root_name() || Path.has_root_directory()) return false;

		const std::filesystem::path Normalized = Path.lexically_normal();
		for (const std::filesystem::path& Part : Normalized)
		{
			if (Part == "..") return false;
		}

		OutPath = Normalized.generic_string();
		return !OutPath.empty();
	}
}

void FPAssetLoader::ResetLoadError()
{
	bLoadError = false;
}

void FPAssetLoader::ReportLoadError(const std::string& ManifestPath, const char* AssetType, const std::string& AssetPath, AssetOwner Owner, const char* Reason)
{
	bLoadError = true;

	std::cerr << "[FPAssetLoader] 오류 : Manifest = " << ManifestPath
		<< " / Type = " << AssetType
		<< " / Path = " << AssetPath
		<< " / Owner = " << OwnerName(Owner)
		<< " / 원인 = " << Reason << '\n';
}

//Manifest 의 PreLoad / Load 그룹 하나 : { "<Asset Type>": [ "<Asset JSON 상대 경로>", ... ], ... }
//형식을 검사하고 정규화한 경로를 (Asset Type 순서 · 목록 순서대로) OutEntries 에 보관 (등록은 RegisterManifestEntry)
bool FPAssetLoader::ParseManifestGroup(const std::string& ManifestPath, const char* GroupName, const json& Group, AssetOwner Owner, std::vector<FPManifestEntry>& OutEntries)
{
	bool bSuccess = true;

	if (!Group.is_object())
	{
		ReportLoadError(ManifestPath, GroupName, "", Owner, "그룹이 JSON 객체가 아닙니다");
		return false;
	}

	//지원하지 않는 Asset Type 확인
	for (json::const_iterator It = Group.begin(); It != Group.end(); ++It)
	{
		bool bKnown = false;
		for (const FAssetKindInfo& Info : AssetKinds)
		{
			if (It.key() == Info.Key) { bKnown = true; break; }
		}

		if (!bKnown)
		{
			ReportLoadError(ManifestPath, It.key().c_str(), "", Owner, "지원하지 않는 Asset Type 입니다");
			bSuccess = false;
		}
	}

	std::string NormalizedPath;

	//코드에 정한 순서대로 Type 처리
	for (int KindIndex = 0; KindIndex < static_cast<int>(sizeof(AssetKinds) / sizeof(AssetKinds[0])); ++KindIndex)
	{
		const FAssetKindInfo& Info = AssetKinds[KindIndex];

		json::const_iterator Found = Group.find(Info.Key);
		if (Found == Group.end()) continue;

		const json& List = *Found;
		if (!List.is_array())
		{
			ReportLoadError(ManifestPath, Info.Key, "", Owner, "Asset 목록이 JSON 배열이 아닙니다");
			bSuccess = false;
			continue;
		}

		if (Info.bBuiltIn && Owner != AssetOwner::Engine)
		{
			ReportLoadError(ManifestPath, Info.Key, "", Owner, "BuiltIn Asset 은 AssetOwner::Engine 에서만 등록할 수 있습니다");
			bSuccess = false;
			continue;
		}

		for (const json& Element : List)
		{
			if (!Element.is_string())
			{
				ReportLoadError(ManifestPath, Info.Key, "", Owner, "Asset 경로가 문자열이 아닙니다");
				bSuccess = false;
				continue;
			}

			const std::string& AssetPath = Element.get_ref<const std::string&>();

			if (!NormalizeAssetPath(AssetPath, NormalizedPath))
			{
				ReportLoadError(ManifestPath, Info.Key, AssetPath, Owner, "Asset 경로가 비었거나 Asset Root 를 벗어납니다");
				bSuccess = false;
				continue;
			}

			FPManifestEntry Entry;
			Entry.KindIndex = KindIndex;
			Entry.Path = NormalizedPath;
			OutEntries.push_back(std::move(Entry));
		}
	}

	return bSuccess;
}

//보관한 Asset 한 건을 Asset Type 에 맞는 Load 함수로 등록
//같은 Owner · Type · 경로 요청은 한 번만 처리 (PreLoad 가 먼저 등록되므로 Load 에 중복 적혀 있어도 건너뜀)
bool FPAssetLoader::RegisterManifestEntry(const FPStoredManifest& Manifest, const char* GroupName, const FPManifestEntry& Entry)
{
	(void)GroupName;

	const FAssetKindInfo& Info = AssetKinds[Entry.KindIndex];

	std::string RequestKey;
	RequestKey.push_back(static_cast<char>('0' + static_cast<int>(Manifest.Owner)));
	RequestKey.push_back(static_cast<char>('A' + static_cast<int>(Info.Kind)));
	RequestKey.append(Entry.Path);

	//등록을 이미 요청했고 실패하지 않은 Asset 은 다시 처리하지 않음
	if (!RequestedAssetKeys.insert(RequestKey).second) return true;

	CurrentRegisteringAsset = Entry.Path;

	const char* FailReason = nullptr;
	std::string ExceptionText;

	try
	{
		if (!DispatchLoad(*this, Info.Kind, Entry.Path, Manifest.Owner))
		{
			FailReason = "Asset 등록 실패 (파일 없음 · JSON 파싱 실패 · 이름 충돌 : 위 Log 참고)";
		}
	}
	catch (const json::exception& Error)
	{
		ExceptionText = Error.what();
		FailReason = ExceptionText.c_str();
	}
	catch (const std::exception& Error)
	{
		ExceptionText = Error.what();
		FailReason = ExceptionText.c_str();
	}

	if (FailReason != nullptr)
	{
		ReportLoadError(Manifest.ManifestPath, Info.Key, Entry.Path, Manifest.Owner, FailReason);

		//요청 상태에서 빼서 나중에 다시 시도할 수 있게 하고, 실패 상태로 따로 기록
		RequestedAssetKeys.erase(RequestKey);
		FailedAssetKeys.insert(RequestKey);
		return false;
	}

	FailedAssetKeys.erase(RequestKey);
	return true;
}

bool FPAssetLoader::RegisterLevelEntry(const FPStoredManifest& Manifest, const FPManifestLevelEntry& Entry)
{
	CurrentRegisteringAsset = Entry.Path;

	try
	{
		if (!LoadLevelData(Entry.Name, Entry.Path, Manifest.Owner))
		{
			ReportLoadError(Manifest.ManifestPath, "Level", Entry.Path, Manifest.Owner, "Level 등록 실패 (파일 없음 · JSON 파싱 실패 · 이름 충돌 : 위 Log 참고)");
			return false;
		}
	}
	catch (const std::exception& Error)
	{
		ReportLoadError(Manifest.ManifestPath, "Level", Entry.Path, Manifest.Owner, Error.what());
		return false;
	}

	return true;
}

//EngineAssets.json / GameAssets.json : { "Levels": [ { "Name", "Path" } ], "PreLoad": { ... }, "Load": { ... } }  (Levels 는 선택)
//Manifest 를 한 번만 읽고 Parsing 해서 FPStoredManifest 로 보관 (문자열을 복사해 두므로 이 함수가 끝나 JSON 이 해제돼도 안전). Asset 등록은 하지 않음
bool FPAssetLoader::LoadAssetManifest(const std::string& ManifestPath, AssetOwner Owner)
{
	const std::string FilePath = (Owner == AssetOwner::Engine)
		? FPPathManager::Get().GetEngineAssetPath(ManifestPath)
		: FPPathManager::Get().GetAssetPath(ManifestPath);

	std::ifstream File(FilePath);
	if (!File.is_open())
	{
		ReportLoadError(ManifestPath, "Manifest", FilePath, Owner, "Manifest 파일을 열 수 없습니다");
		return false;
	}

	json Manifest;

	try
	{
		File >> Manifest;
	}
	catch (const json::parse_error& Error)
	{
		ReportLoadError(ManifestPath, "Manifest", FilePath, Owner, Error.what());
		return false;
	}

	if (!Manifest.is_object())
	{
		ReportLoadError(ManifestPath, "Manifest", FilePath, Owner, "최상위가 JSON 객체가 아닙니다");
		return false;
	}

	FPStoredManifest Stored;
	Stored.ManifestPath = ManifestPath;
	Stored.Owner = Owner;

	bool bSuccess = true;

	//PreLoad / Load 그룹 (비어 있거나 없으면 건너뜀)
	json::const_iterator PreLoadGroup = Manifest.find("PreLoad");
	if (PreLoadGroup != Manifest.end() && !ParseManifestGroup(ManifestPath, "PreLoad", *PreLoadGroup, Owner, Stored.PreLoad))
	{
		bSuccess = false;
	}

	json::const_iterator LoadGroup = Manifest.find("Load");
	if (LoadGroup != Manifest.end() && !ParseManifestGroup(ManifestPath, "Load", *LoadGroup, Owner, Stored.Load))
	{
		bSuccess = false;
	}

	//Levels : [ { "Name", "Path" } ] (없으면 건너뜀)
	json::const_iterator Levels = Manifest.find("Levels");
	if (Levels != Manifest.end())
	{
		if (!Levels->is_array())
		{
			ReportLoadError(ManifestPath, "Levels", "", Owner, "\"Levels\" 가 JSON 배열이 아닙니다");
			bSuccess = false;
		}
		else
		{
			std::string NormalizedPath;

			for (const json& Entry : *Levels)
			{
				json::const_iterator Name = Entry.is_object() ? Entry.find("Name") : Entry.end();
				json::const_iterator Path = Entry.is_object() ? Entry.find("Path") : Entry.end();

				if (Name == Entry.end() || Path == Entry.end() || !Name->is_string() || !Path->is_string())
				{
					ReportLoadError(ManifestPath, "Level", "", Owner, "Level 항목에 문자열 Name / Path 가 없습니다");
					bSuccess = false;
					continue;
				}

				const std::string& LevelPath = Path->get_ref<const std::string&>();
				if (!NormalizeAssetPath(LevelPath, NormalizedPath))
				{
					ReportLoadError(ManifestPath, "Level", LevelPath, Owner, "Level 경로가 비었거나 Asset Root 를 벗어납니다");
					bSuccess = false;
					continue;
				}

				FPManifestLevelEntry LevelEntry;
				LevelEntry.Name = Name->get_ref<const std::string&>();
				LevelEntry.Path = NormalizedPath;
				Stored.Levels.push_back(std::move(LevelEntry));
			}
		}
	}

	std::cout << "[FPAssetLoader] Manifest 읽기 : " << ManifestPath << " (" << OwnerName(Owner) << ") PreLoad " << Stored.PreLoad.size()
		<< "개 / Load " << Stored.Load.size() << "개 / Level " << Stored.Levels.size() << "개" << (bSuccess ? "" : " / 오류 있음") << "\n";

	StoredManifests.push_back(std::move(Stored));
	return bSuccess;
}

//모든 Manifest 의 PreLoad 그룹 등록 (Engine 먼저, Game 다음 : 호출된 순서)
bool FPAssetLoader::RegisterPreLoadAssets()
{
	bool bSuccess = true;

	for (FPStoredManifest& Manifest : StoredManifests)
	{
		while (Manifest.PreLoadIndex < Manifest.PreLoad.size())
		{
			if (!RegisterManifestEntry(Manifest, "PreLoad", Manifest.PreLoad[Manifest.PreLoadIndex]))
			{
				bSuccess = false;
			}

			++Manifest.PreLoadIndex;
		}
	}

	return bSuccess;
}

//모든 Manifest 의 Load 그룹 + Levels 를 MaxCount 개 · Deadline 까지 등록. Asset 한 건을 등록한 사이사이에서만 제한을 검사함
bool FPAssetLoader::RegisterLoadAssets(unsigned int MaxCount, std::chrono::steady_clock::time_point Deadline, unsigned int* OutRegisteredCount)
{
	unsigned int Registered = 0;
	bool bAllRegistered = true;

	for (FPStoredManifest& Manifest : StoredManifests)
	{
		while (Manifest.LoadIndex < Manifest.Load.size() || Manifest.LevelIndex < Manifest.Levels.size())
		{
			//한 건 이상은 반드시 처리 (제한이 아주 작아도 Loading 이 멈추지 않도록)
			if (Registered > 0 && (Registered >= MaxCount || std::chrono::steady_clock::now() >= Deadline))
			{
				bAllRegistered = false;
				break;
			}

			if (Manifest.LoadIndex < Manifest.Load.size())
			{
				RegisterManifestEntry(Manifest, "Load", Manifest.Load[Manifest.LoadIndex]);
				++Manifest.LoadIndex;
			}
			else
			{
				RegisterLevelEntry(Manifest, Manifest.Levels[Manifest.LevelIndex]);
				++Manifest.LevelIndex;
			}

			++Registered;
		}

		if (!bAllRegistered) break;
	}

	if (OutRegisteredCount != nullptr) *OutRegisteredCount = Registered;
	return bAllRegistered;
}

bool FPAssetLoader::RegisterAllLoadAssets()
{
	const bool bPrevError = bLoadError;
	bLoadError = false;

	unsigned int Registered = 0;
	RegisterLoadAssets(0xFFFFFFFFu, (std::chrono::steady_clock::time_point::max)(), &Registered);

	const bool bSuccess = !bLoadError;
	bLoadError = bLoadError || bPrevError;

	std::cout << "[FPAssetLoader] Load 그룹 등록 : " << Registered << "개" << (bSuccess ? "" : " / 오류 있음") << "\n";
	return bSuccess;
}

unsigned int FPAssetLoader::GetTotalLoadEntryCount() const
{
	size_t Total = 0;
	for (const FPStoredManifest& Manifest : StoredManifests)
	{
		Total += Manifest.Load.size() + Manifest.Levels.size();
	}
	return static_cast<unsigned int>(Total);
}

unsigned int FPAssetLoader::GetRegisteredLoadEntryCount() const
{
	size_t Done = 0;
	for (const FPStoredManifest& Manifest : StoredManifests)
	{
		Done += Manifest.LoadIndex + Manifest.LevelIndex;
	}
	return static_cast<unsigned int>(Done);
}

//GameLevels.json : { "Levels": [ { "Name": "<LevelName>", "Path": "<Level 폴더 기준 상대 경로>" } ] }
bool FPAssetLoader::LoadLevelManifest(const std::string& ManifestPath, AssetOwner Owner)
{
	const std::string FilePath = (Owner == AssetOwner::Engine)
		? FPPathManager::Get().GetEngineAssetPath(ManifestPath)
		: FPPathManager::Get().GetAssetPath(ManifestPath);

	std::ifstream File(FilePath);
	if (!File.is_open())
	{
		ReportLoadError(ManifestPath, "LevelManifest", FilePath, Owner, "Manifest 파일을 열 수 없습니다");
		return false;
	}

	json Manifest;

	try
	{
		File >> Manifest;
	}
	catch (const json::parse_error& Error)
	{
		ReportLoadError(ManifestPath, "LevelManifest", FilePath, Owner, Error.what());
		return false;
	}

	json::const_iterator Levels = Manifest.is_object() ? Manifest.find("Levels") : Manifest.end();
	if (Levels == Manifest.end() || !Levels->is_array())
	{
		ReportLoadError(ManifestPath, "LevelManifest", FilePath, Owner, "\"Levels\" 배열이 없습니다");
		return false;
	}

	return LoadLevelList(ManifestPath, *Levels, Owner);
}

//Level 목록 [ { "Name": "<LevelName>", "Path": "<Level 폴더 기준 상대 경로>" } ] 을 LoadLevelData 로 등록 (GameLevels.json 과 GameProject.json 이 함께 사용)
bool FPAssetLoader::LoadLevelList(const std::string& ManifestPath, const json& Levels, AssetOwner Owner)
{
	bool bSuccess = true;
	std::string NormalizedPath;

	for (const json& Entry : Levels)
	{
		json::const_iterator Name = Entry.is_object() ? Entry.find("Name") : Entry.end();
		json::const_iterator Path = Entry.is_object() ? Entry.find("Path") : Entry.end();

		if (Name == Entry.end() || Path == Entry.end() || !Name->is_string() || !Path->is_string())
		{
			ReportLoadError(ManifestPath, "Level", "", Owner, "Level 항목에 문자열 Name / Path 가 없습니다");
			bSuccess = false;
			continue;
		}

		const std::string& LevelName = Name->get_ref<const std::string&>();
		const std::string& LevelPath = Path->get_ref<const std::string&>();

		if (!NormalizeAssetPath(LevelPath, NormalizedPath))
		{
			ReportLoadError(ManifestPath, "Level", LevelPath, Owner, "Level 경로가 비었거나 Asset Root 를 벗어납니다");
			bSuccess = false;
			continue;
		}

		try
		{
			if (!LoadLevelData(LevelName, NormalizedPath, Owner))
			{
				ReportLoadError(ManifestPath, "Level", NormalizedPath, Owner, "Level 등록 실패 (파일 없음 · JSON 파싱 실패 · 이름 충돌 : 위 Log 참고)");
				bSuccess = false;
			}
		}
		catch (const std::exception& Error)
		{
			ReportLoadError(ManifestPath, "Level", NormalizedPath, Owner, Error.what());
			bSuccess = false;
		}
	}

	return bSuccess;
}

namespace
{
	//GameProject.json "Loading" 항목의 색 [r, g, b, a] 읽기 (4개 숫자가 아니면 json::exception)
	void ReadColor4(const json& Array, float (&Out)[4])
	{
		if (!Array.is_array() || Array.size() != 4) throw json::type_error::create(302, "색은 숫자 4개의 배열이어야 합니다", &Array);
		for (int i = 0; i < 4; ++i) Out[i] = Array[i].get<float>();
	}

	//"Loading" 객체 -> FPAssetLoadingSettings : 모든 키가 선택 (없으면 기본값 유지)
	void ParseLoadingSettings(const json& Loading, FPAssetLoadingSettings& Out)
	{
		if (Loading.contains("Async")) Out.bAsync = Loading.at("Async").get<bool>();
		if (Loading.contains("WorkerThreadCount")) Out.WorkerThreadCount = Loading.at("WorkerThreadCount").get<unsigned int>();
		if (Loading.contains("TextureWorker")) Out.bTextureWorker = Loading.at("TextureWorker").get<bool>();
		if (Loading.contains("FrameBudgetMs")) Out.FrameBudgetMs = Loading.at("FrameBudgetMs").get<float>();
		if (Loading.contains("MaxRegisterPerTick")) Out.MaxRegisterPerTick = Loading.at("MaxRegisterPerTick").get<unsigned int>();
		if (Loading.contains("MaxCompletedCount")) Out.MaxCompletedCount = Loading.at("MaxCompletedCount").get<unsigned int>();
		if (Loading.contains("MaxCompletedMegabytes")) Out.MaxCompletedBytes = static_cast<size_t>(Loading.at("MaxCompletedMegabytes").get<unsigned int>()) * 1024 * 1024;
		if (Loading.contains("StrictAssetCheck")) Out.bStrictAssetCheck = Loading.at("StrictAssetCheck").get<bool>();
		if (Loading.contains("LoadingMaterial")) Out.LoadingMaterial = Loading.at("LoadingMaterial").get<std::string>();
		if (Loading.contains("ShowProgressBar")) Out.bShowProgressBar = Loading.at("ShowProgressBar").get<bool>();
		if (Loading.contains("BarColor")) ReadColor4(Loading.at("BarColor"), Out.BarColor);
		if (Loading.contains("BarBackColor")) ReadColor4(Loading.at("BarBackColor"), Out.BarBackColor);
		if (Loading.contains("BackgroundColor")) ReadColor4(Loading.at("BackgroundColor"), Out.BackgroundColor);
	}
}

//GameProject.json : { "ProjectName": "<이름>", "StartLevel": "<Level 이름>", "GameSetting": { ... }, "Loading": { ... } (선택) }
//  GameSetting 은 GameSetting.json 의 "GameSetting" 값과 같은 형식
//  Level 목록은 여기가 아니라 GameAssets.json 의 "Levels" 에 있음 (LoadAssetManifest 가 등록) : StartLevel 이 등록되었는지는 Asset 을 모두 읽은 뒤 엔진이 확인
//  이 파일을 찾으려면 Asset Root 가 먼저 정해져야 하므로, FPPathManager::Initialize 는 이 함수보다 먼저 (Project 이름을 코드에 적어) 호출해야 함
//  하나라도 실패하면 false (누적 오류 상태도 켬)
bool FPAssetLoader::LoadGameProject(const std::string& ProjectPath)
{
	const AssetOwner Owner = AssetOwner::User;
	const std::string FilePath = FPPathManager::Get().GetAssetPath(ProjectPath);

	std::ifstream File(FilePath);
	if (!File.is_open())
	{
		ReportLoadError(ProjectPath, "GameProject", FilePath, Owner, "GameProject 파일을 열 수 없습니다");
		return false;
	}

	json Project;

	try
	{
		File >> Project;
	}
	catch (const json::parse_error& Error)
	{
		ReportLoadError(ProjectPath, "GameProject", FilePath, Owner, Error.what());
		return false;
	}

	if (!Project.is_object())
	{
		ReportLoadError(ProjectPath, "GameProject", FilePath, Owner, "최상위가 JSON 객체가 아닙니다");
		return false;
	}

	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
	bool bSuccess = true;

	//ProjectName : Asset Root 는 코드에 적은 이름으로 이미 정해졌으므로, 다르면 경고만 함 (JSON 을 다른 Project 에서 복사해 온 경우)
	json::const_iterator ProjectName = Project.find("ProjectName");
	if (ProjectName == Project.end() || !ProjectName->is_string() || ProjectName->get_ref<const std::string&>().empty())
	{
		ReportLoadError(ProjectPath, "ProjectName", "", Owner, "\"ProjectName\" 문자열이 없습니다");
		bSuccess = false;
	}
	else if (ProjectName->get_ref<const std::string&>() != FPPathManager::Get().GetProjectName())
	{
		std::cerr << "[FPAssetLoader] 경고 : GameProject 의 ProjectName(" << ProjectName->get_ref<const std::string&>()
			<< ") 이 FPPathManager 에 설정한 Project 이름(" << FPPathManager::Get().GetProjectName() << ") 과 다릅니다\n";
	}

	//StartLevel
	std::string StartLevel;
	json::const_iterator StartLevelFound = Project.find("StartLevel");
	if (StartLevelFound == Project.end() || !StartLevelFound->is_string() || StartLevelFound->get_ref<const std::string&>().empty())
	{
		ReportLoadError(ProjectPath, "StartLevel", "", Owner, "\"StartLevel\" 문자열이 없습니다");
		bSuccess = false;
	}
	else
	{
		StartLevel = StartLevelFound->get_ref<const std::string&>();
	}

	//GameSetting
	json::const_iterator GameSetting = Project.find("GameSetting");
	if (GameSetting == Project.end() || !GameSetting->is_object())
	{
		ReportLoadError(ProjectPath, "GameSetting", "", Owner, "\"GameSetting\" 객체가 없습니다");
		bSuccess = false;
	}
	else
	{
		try
		{
			FPGameSettingData OutSetting = ParseGameSetting(*GameSetting);
			AssetManager->UpdateGameSettingData(OutSetting);
		}
		catch (const json::exception& Error)
		{
			ReportLoadError(ProjectPath, "GameSetting", "", Owner, Error.what());
			bSuccess = false;
		}
	}

	//Loading (선택) : 비동기 Asset Loading · Loading Screen 설정
	json::const_iterator LoadingFound = Project.find("Loading");
	if (LoadingFound != Project.end())
	{
		if (!LoadingFound->is_object())
		{
			ReportLoadError(ProjectPath, "Loading", "", Owner, "\"Loading\" 가 JSON 객체가 아닙니다");
			bSuccess = false;
		}
		else
		{
			try
			{
				ParseLoadingSettings(*LoadingFound, LoadingSettings);
			}
			catch (const json::exception& Error)
			{
				ReportLoadError(ProjectPath, "Loading", "", Owner, Error.what());
				bSuccess = false;
			}
		}
	}

	if (!StartLevel.empty())
	{
		AssetManager->SetStartLevelName(StartLevel);
	}

	std::cout << "[FPAssetLoader] GameProject 로드 : " << ProjectPath << " / StartLevel = " << StartLevel << (bSuccess ? "" : " / 오류 있음") << "\n";

	return bSuccess;
}
