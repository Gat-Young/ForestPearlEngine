#pragma once

#include <filesystem>
#include <set>
#include <string>

#include "Libraries/Ufbx/ufbx.h"
#include "Libraries/nlohmann/json.hpp"

// FBX 파일을 읽어서 엔진이 사용하는 StaticMesh / Material / Texture json 양식으로
// 변환해주는 클래스. FbxToStaticMeshJsonTranslator와 동일하나, 기본 Material의
// MaterialConstBuffer를 PBR 데이터(PBR.hlsli의 MATERIAL 구조체)로 생성한다는 점만 다르다.
// - 지정된 입력 폴더의 FBX 파일들을 전부 읽는다.
// - 파일마다 메쉬를 가진 노드 단위로 StaticMesh json 파일을 생성한다. (파일명 = Name + ".json")
// - 머티리얼은 "기본 Material"(재질당 1개, Parameters만) + "Material Instance"(메쉬당 1개, Parameters 복제 + Textures/Samplers 배열) 두 가지로 나눠서 저장한다.
//   Shader Reflection은 하지 않으므로, 엔진이 항상 읽는 "MaterialConstBuffer"
//   (PS, Material.BaseColor/Metallic/Roughness/AmbientOcclusion/NormalStrength/Emissive/EmissiveIntensity/Specular) 파라미터 블록만 고정으로 생성한다.
// - 텍스처는 실제 이미지 파일 기준으로 중복 없이 한 번만 Texture.json으로 저장한다.
class FbxToStaticMeshPBRJsonTranslator
{
public:
	// FBX 입력 폴더 안의 모든 FBX 파일을 읽어서 Json 출력 폴더에 변환 결과를 저장한다.
	// FbxInputDirectory  : FBX 파일들이 위치한 폴더
	// JsonOutputDirectory : 변환된 StaticMesh/Material/Texture json 파일을 저장할 폴더 (하위에 StaticMesh, Material, Texture 폴더가 생성됨)
	static void TranslateDirectory(const std::filesystem::path& FbxInputDirectory, const std::filesystem::path& JsonOutputDirectory);

private:
	// FBX 파일 하나를 읽어서 그 안의 메쉬를 가진 노드들을 전부 StaticMesh json으로 변환한다.
	// ExportedMaterialNames / ExportedTextureNames : 입력 폴더 전체에서 이미 저장한 기본 Material / Texture 이름 집합 (중복 저장 방지용)
	// 반환값 : 하나 이상의 메쉬를 변환했으면 true
	static bool TranslateFbxFile(const std::filesystem::path& FbxFilePath, const std::filesystem::path& JsonOutputDirectory, std::set<std::string>& ExportedMaterialNames, std::set<std::string>& ExportedTextureNames);

	// 메쉬를 가진 노드 하나를 static_mesh.json 양식으로 변환한다. (Texture 필드는 포함하지 않음 - Material Instance 쪽에만 존재)
	// NodeName 필드는 "<FbxFileStem>_<FBX 노드 이름>" 형태로 만든다. 서로 다른 FBX 파일에 같은 노드 이름("Cube", "Plane" 등)이
	// 흔해서, 엔진이 NodeName만으로 메쉬 버퍼를 조회/캐싱할 때 다른 FBX의 메쉬와 충돌하는 것을 막기 위함.
	static nlohmann::ordered_json BuildStaticMeshJson(const ufbx_node& Node, const std::string& StaticMeshName, const std::string& FbxFileStem, const std::string& MeshDataPath, const nlohmann::ordered_json& SocketsJson, const nlohmann::ordered_json& MaterialJson);

	// 노드의 자식 노드들 중 메쉬가 없는 노드(로케이터/더미 노드)를 소켓 목록으로 변환한다.
	static nlohmann::ordered_json BuildSocketsJson(const ufbx_node& Node);

	// 메쉬에 연결된 첫번째 머티리얼을 처리한다.
	// - 기본 Material("<재질명>_Material.json")은 재질당 한 번만 저장한다. (Parameters: PBR MaterialConstBuffer만)
	// - 이 메쉬 전용 Material Instance("<재질명>_<StaticMeshName>_MaterialInstance.json")를 저장한다.
	//   (기본 머티리얼과 같은 Parameters + 이 메쉬가 쓰는 Textures/Samplers 배열)
	// - 두 json 모두 VertexShader/PixelShader는 FBX에 정보가 없으므로 기본값("DefaultVertexShader" / "DefaultPBRPixelShader")으로 채운다.
	// StaticMesh json에 들어갈 "Material" 참조 항목(Material Instance 이름만 있는 형태)을 반환한다.
	// 연결된 머티리얼이 없으면 이름이 빈 Material 항목만 반환한다.
	// ModelName : FBX 파일 이름(확장자 제외, 예: "Dwaf"). TextureResource/<ModelName>/ 폴더를 가리키는 Texture Path를 만드는 데 쓰인다.
	static nlohmann::ordered_json ExportMeshMaterial(const ufbx_mesh& Mesh, const std::string& StaticMeshName, const std::string& ModelName, const std::filesystem::path& JsonOutputDirectory, std::set<std::string>& ExportedMaterialNames, std::set<std::string>& ExportedTextureNames);

	// 머티리얼에 연결된 텍스처들을 실제 이미지 파일 기준으로 Texture.json으로 변환해서 저장한다. (같은 파일이면 한 번만 저장)
	// Material Instance json에 들어갈 "Textures" / "Samplers" 배열을 OutTextures / OutSamplers로 각각 채워서 돌려준다.
	// Shader Reflection은 하지 않으므로, 각 텍스처의 "Parameter" 이름은 ufbx가 알려주는 FBX 속성 이름(material_prop)을 그대로 사용한다.
	// 같은 Parameter를 여러 텍스처가 공유하면(예: 레이어 텍스처) "ArrayIndex"를 붙여 구분한다.
	// SamplerType은 FBX 텍스처의 Wrap 설정(Repeat/Clamp)을 엔진 FPSamplerType 이름으로 변환한 값이다.
	// Texture json의 "Path"는 실제 이미지가 있는 TextureResource/<ModelName>/ 폴더를 가리키도록 ModelName을 붙여서 저장한다.
	static void ExportMaterialTextures(const ufbx_material& Material, const std::string& ModelName, const std::filesystem::path& JsonOutputDirectory, std::set<std::string>& ExportedTextureNames, nlohmann::ordered_json& OutTextures, nlohmann::ordered_json& OutSamplers);

	// 머티리얼의 색상 맵(ufbx_material_map)을 [r,g,b,a] 배열 json으로 변환한다.
	// 값이 지정되어 있지 않으면 기본값(Default*)을 사용한다.
	static nlohmann::ordered_json MakeColorJson(const ufbx_material_map& ColorMap, double DefaultR, double DefaultG, double DefaultB, double DefaultA);

	// 머티리얼의 색상 맵(ufbx_material_map)을 [r,g,b] 배열 json으로 변환한다. (Emissive처럼 알파가 없는 float3 파라미터용)
	// 값이 지정되어 있지 않으면 기본값(Default*)을 사용한다.
	static nlohmann::ordered_json MakeColor3Json(const ufbx_material_map& ColorMap, double DefaultR, double DefaultG, double DefaultB);

	// 머티리얼의 스칼라 맵(ufbx_material_map)을 숫자 json 하나로 변환한다. (Metallic/Roughness/AmbientOcclusion/Specular처럼 float 하나인 PBR 파라미터용)
	// 값이 지정되어 있지 않으면 기본값(DefaultValue)을 사용한다. 값은 value_vec3.x를 사용한다.
	static double MakeScalarValue(const ufbx_material_map& ScalarMap, double DefaultValue);

	// ufbx_vec3를 {x,y,z} json으로 변환한다.
	static nlohmann::ordered_json MakeVec3Json(const ufbx_vec3& Vector);

	// json 데이터를 들여쓰기 4칸으로 지정된 경로에 파일로 저장한다. (상위 폴더는 자동 생성)
	static void SaveJsonToFile(const nlohmann::ordered_json& JsonData, const std::filesystem::path& FilePath);

	// 파일 이름으로 사용할 수 없는 문자를 '_'로 치환한다. 이름이 비어있으면 "Unnamed"를 사용한다.
	static std::string SanitizeFileName(const std::string& Name);

	// ufbx_string -> std::string 변환
	static std::string ConvertUfbxString(const ufbx_string& String);
};
