#include "FPEngineMaterial.h"

namespace
{
	FPStructuredBufferMember MakeMember(const char* Name, unsigned int Offset, unsigned int Components)
	{
		FPStructuredBufferMember Member;
		Member.Name = Name;
		Member.Offset = Offset;
		Member.Components = Components;
		Member.ArrayCount = 1;
		Member.Size = Components * sizeof(float);
		Member.ArrayStride = 0;
		return Member;
	}

	std::shared_ptr<const FPStructuredBufferLayout> BuildPBRLayout()
	{
		std::shared_ptr<FPStructuredBufferLayout> Layout = std::make_shared<FPStructuredBufferLayout>();
		Layout->Name = FPEngineMaterial::PBRMaterialBufferName;
		Layout->ShaderType = FPShaderType::PS;
		Layout->Slot = 121;
		Layout->StructureByteStride = sizeof(FPPBRMaterialData);
		Layout->bEngineResource = true;
		Layout->bHasMemberLayout = true;
		Layout->Aliases.push_back(FPEngineMaterial::LegacyMaterialBufferAlias);

		//Parameter 이름은 기존 Material JSON 의 "Material.XXX" 를 그대로 사용
		Layout->Members.push_back(MakeMember("Material.BaseColor", (unsigned int)offsetof(FPPBRMaterialData, BaseColor), 4));
		Layout->Members.push_back(MakeMember("Material.Metallic", (unsigned int)offsetof(FPPBRMaterialData, Metallic), 1));
		Layout->Members.push_back(MakeMember("Material.Roughness", (unsigned int)offsetof(FPPBRMaterialData, Roughness), 1));
		Layout->Members.push_back(MakeMember("Material.AmbientOcclusion", (unsigned int)offsetof(FPPBRMaterialData, AmbientOcclusion), 1));
		Layout->Members.push_back(MakeMember("Material.NormalStrength", (unsigned int)offsetof(FPPBRMaterialData, NormalStrength), 1));
		Layout->Members.push_back(MakeMember("Material.Emissive", (unsigned int)offsetof(FPPBRMaterialData, Emissive), 3));
		Layout->Members.push_back(MakeMember("Material.EmissiveIntensity", (unsigned int)offsetof(FPPBRMaterialData, EmissiveIntensity), 1));
		Layout->Members.push_back(MakeMember("Material.Specular", (unsigned int)offsetof(FPPBRMaterialData, Specular), 1));
		return Layout;
	}

	std::shared_ptr<const FPStructuredBufferLayout> BuildPixelLightLayout()
	{
		std::shared_ptr<FPStructuredBufferLayout> Layout = std::make_shared<FPStructuredBufferLayout>();
		Layout->Name = FPEngineMaterial::PixelLightMaterialBufferName;
		Layout->ShaderType = FPShaderType::PS;
		Layout->Slot = 119;
		Layout->StructureByteStride = sizeof(FPPixelLightMaterialData);
		Layout->bEngineResource = true;
		Layout->bHasMemberLayout = true;
		Layout->Aliases.push_back(FPEngineMaterial::LegacyMaterialBufferAlias);

		Layout->Members.push_back(MakeMember("Material.BaseColor", (unsigned int)offsetof(FPPixelLightMaterialData, BaseColor), 4));
		Layout->Members.push_back(MakeMember("Material.Diffuse", (unsigned int)offsetof(FPPixelLightMaterialData, Diffuse), 4));
		Layout->Members.push_back(MakeMember("Material.Ambient", (unsigned int)offsetof(FPPixelLightMaterialData, Ambient), 4));
		Layout->Members.push_back(MakeMember("Material.Specular", (unsigned int)offsetof(FPPixelLightMaterialData, Specular), 4));
		Layout->Members.push_back(MakeMember("Material.Roughness", (unsigned int)offsetof(FPPixelLightMaterialData, Roughness), 4));
		Layout->Members.push_back(MakeMember("Material.Emissive", (unsigned int)offsetof(FPPixelLightMaterialData, Emissive), 4));
		return Layout;
	}
}

const std::shared_ptr<const FPStructuredBufferLayout>& FPEngineMaterial::GetPBRMaterialLayout()
{
	static const std::shared_ptr<const FPStructuredBufferLayout> Layout = BuildPBRLayout();
	return Layout;
}

const std::shared_ptr<const FPStructuredBufferLayout>& FPEngineMaterial::GetPixelLightMaterialLayout()
{
	static const std::shared_ptr<const FPStructuredBufferLayout> Layout = BuildPixelLightLayout();
	return Layout;
}

bool FPEngineMaterial::IsEngineStructuredBuffer(const std::string& Name, unsigned int Slot, unsigned int Stride)
{
	if (Name == MeshMVPBufferName) return Slot == 120 && Stride == sizeof(RenderingData::MVPConstBuffer);
	if (Name == ShadowWorldBufferName) return Slot == 120 && Stride == 64;
	if (Name == DecalDataBufferName) return Slot == 118 && Stride == sizeof(RenderingData::FPDecalInstanceData);
	if (Name == PBRMaterialBufferName) return Slot == 121 && Stride == sizeof(FPPBRMaterialData);
	if (Name == PixelLightMaterialBufferName) return Slot == 119 && Stride == sizeof(FPPixelLightMaterialData);
	return false;
}
