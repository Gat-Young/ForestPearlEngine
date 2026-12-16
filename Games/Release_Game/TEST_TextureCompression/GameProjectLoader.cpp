#include "ForestPearlEngine/GameProjectLoader.h"
#include "GameMode.h"
#include "GameController.h"
#include "ASkyLight.h"
#include "ASkySphere.h"
#include "ADirectionalLight.h"
#include "AFreeCam.h"
#include "ATestModel.h"

// 아래 세 목록은 전부 접미사(_png/_dxt1~5)를 뺀 공통 이름이며, 실제로는
// "<이름>_<ATestModel::AssetSuffix>.json" 파일을 읽는다 (ATestModel.cpp의 MeshNames와 동일한 셋)

// Texture(27) : FBXToStaticMeshPBRJsonTranslator가 shipPinnacePBR.fbx에서 뽑은 BaseColor/Normal/Metallic/Roughness/Alpha 맵
static const char* TextureBaseNames[] = {
	"Ship_pinnace_aft_diff_4k",
	"Ship_pinnace_aft_metal_4k",
	"Ship_pinnace_aft_nor_gl_4k",
	"Ship_pinnace_aft_rough_4k",
	"Ship_pinnace_deck_diff_4k",
	"Ship_pinnace_deck_nor_gl_4k",
	"Ship_pinnace_deck_rough_4k",
	"Ship_pinnace_details_diff_4k",
	"Ship_pinnace_details_metal_4k",
	"Ship_pinnace_details_nor_gl_4k",
	"Ship_pinnace_details_rough_4k",
	"Ship_pinnace_hull_diff_4k",
	"Ship_pinnace_hull_metal_4k",
	"Ship_pinnace_hull_nor_gl_4k",
	"Ship_pinnace_hull_rough_4k",
	"Ship_pinnace_interior_diff_4k",
	"Ship_pinnace_interior_nor_gl_4k",
	"Ship_pinnace_interior_rough_4k",
	"Ship_pinnace_rigging_diff_4k",
	"Ship_pinnace_rigging_metal_4k",
	"Ship_pinnace_rigging_nor_gl_4k",
	"Ship_pinnace_rigging_rough_4k",
	"Ship_pinnace_sails_alpha_4k",
	"Ship_pinnace_sails_diff_4k",
	"Ship_pinnace_sails_metal_4k",
	"Ship_pinnace_sails_nor_gl_4k",
	"Ship_pinnace_sails_rough_4k",
};

// Material(Instance)(55) : StaticMesh가 참조하는 쪽만 로드 (원본 _Material.json은 아무도 참조하지 않아 제외)
static const char* MaterialBaseNames[] = {
	"ship_pinnace_aft_geo_ship_pinnace_aft_StaticMesh_MaterialInstance",
	"ship_pinnace_aft_geo_ship_pinnace_sails_fore_topgallant_down.001_StaticMesh_MaterialInstance",
	"ship_pinnace_deck_geo_ship_pinnace_deck.001_StaticMesh_MaterialInstance",
	"ship_pinnace_details_geo_ship_pinnace_details_StaticMesh_MaterialInstance",
	"ship_pinnace_hull_geo_ship_pinnace_hull_StaticMesh_MaterialInstance",
	"ship_pinnace_hull_geo_ship_pinnace_rudder_StaticMesh_MaterialInstance",
	"ship_pinnace_interior_geo_ship_pinnace_interior_StaticMesh_MaterialInstance",
	"ship_pinnace_rigging_geo_ship_pinnace_anchor.L_StaticMesh_MaterialInstance",
	"ship_pinnace_rigging_geo_ship_pinnace_anchor.R_StaticMesh_MaterialInstance",
	"ship_pinnace_rigging_geo_ship_pinnace_anchor_line.L_StaticMesh_MaterialInstance",
	"ship_pinnace_rigging_geo_ship_pinnace_bowsprit_StaticMesh_MaterialInstance",
	"ship_pinnace_rigging_geo_ship_pinnace_foremast_StaticMesh_MaterialInstance",
	"ship_pinnace_rigging_geo_ship_pinnace_main_mast_StaticMesh_MaterialInstance",
	"ship_pinnace_rigging_geo_ship_pinnace_mizzen_mast_StaticMesh_MaterialInstance",
	"ship_pinnace_rigging_geo_ship_pinnace_pavillion_mast_StaticMesh_MaterialInstance",
	"ship_pinnace_rigging_geo_ship_pinnace_rigging_fore_topgallantsail_StaticMesh_MaterialInstance",
	"ship_pinnace_rigging_geo_ship_pinnace_rigging_forecourse_StaticMesh_MaterialInstance",
	"ship_pinnace_rigging_geo_ship_pinnace_rigging_forecourse_down_StaticMesh_MaterialInstance",
	"ship_pinnace_rigging_geo_ship_pinnace_rigging_foretopsail_StaticMesh_MaterialInstance",
	"ship_pinnace_rigging_geo_ship_pinnace_rigging_main_course_StaticMesh_MaterialInstance",
	"ship_pinnace_rigging_geo_ship_pinnace_rigging_main_top_gallant.001_StaticMesh_MaterialInstance",
	"ship_pinnace_rigging_geo_ship_pinnace_rigging_main_top_gallant_StaticMesh_MaterialInstance",
	"ship_pinnace_rigging_geo_ship_pinnace_rigging_main_top_gallant_down_StaticMesh_MaterialInstance",
	"ship_pinnace_rigging_geo_ship_pinnace_rigging_mizzen_course_StaticMesh_MaterialInstance",
	"ship_pinnace_rigging_geo_ship_pinnace_rigging_mizzen_course_down_StaticMesh_MaterialInstance",
	"ship_pinnace_rigging_geo_ship_pinnace_rigging_mizzen_topgallant_StaticMesh_MaterialInstance",
	"ship_pinnace_rigging_geo_ship_pinnace_rigging_mizzen_topgallant_down_StaticMesh_MaterialInstance",
	"ship_pinnace_rigging_geo_ship_pinnace_rigging_mizzen_topsail_StaticMesh_MaterialInstance",
	"ship_pinnace_rigging_geo_ship_pinnace_rigging_mizzen_topsail_down_StaticMesh_MaterialInstance",
	"ship_pinnace_rigging_geo_ship_pinnace_rigging_sails_main_StaticMesh_MaterialInstance",
	"ship_pinnace_rigging_geo_ship_pinnace_rigging_sails_main_down_StaticMesh_MaterialInstance",
	"ship_pinnace_rigging_geo_ship_pinnace_rigging_spritsail_StaticMesh_MaterialInstance",
	"ship_pinnace_rigging_geo_ship_pinnace_rigging_spritsail_down_StaticMesh_MaterialInstance",
	"ship_pinnace_rigging_geo_ship_pinnace_rigging_spritsail_top_StaticMesh_MaterialInstance",
	"ship_pinnace_sails_GEO_ship_pinnace_sails_forecourse_down_StaticMesh_MaterialInstance",
	"ship_pinnace_sails_geo_ship_pinnace_anchor_line.R_StaticMesh_MaterialInstance",
	"ship_pinnace_sails_geo_ship_pinnace_sails_fore_topgallant_down_StaticMesh_MaterialInstance",
	"ship_pinnace_sails_geo_ship_pinnace_sails_fore_topgallant_top_StaticMesh_MaterialInstance",
	"ship_pinnace_sails_geo_ship_pinnace_sails_fore_topsail_down_StaticMesh_MaterialInstance",
	"ship_pinnace_sails_geo_ship_pinnace_sails_fore_topsail_top_StaticMesh_MaterialInstance",
	"ship_pinnace_sails_geo_ship_pinnace_sails_forecourse_top_StaticMesh_MaterialInstance",
	"ship_pinnace_sails_geo_ship_pinnace_sails_main_course_down_StaticMesh_MaterialInstance",
	"ship_pinnace_sails_geo_ship_pinnace_sails_main_down_StaticMesh_MaterialInstance",
	"ship_pinnace_sails_geo_ship_pinnace_sails_main_top_StaticMesh_MaterialInstance",
	"ship_pinnace_sails_geo_ship_pinnace_sails_main_top_gallant_down_StaticMesh_MaterialInstance",
	"ship_pinnace_sails_geo_ship_pinnace_sails_main_top_gallant_top_StaticMesh_MaterialInstance",
	"ship_pinnace_sails_geo_ship_pinnace_sails_mizzen_course_down_StaticMesh_MaterialInstance",
	"ship_pinnace_sails_geo_ship_pinnace_sails_mizzen_course_top_StaticMesh_MaterialInstance",
	"ship_pinnace_sails_geo_ship_pinnace_sails_mizzen_topgallant_down_StaticMesh_MaterialInstance",
	"ship_pinnace_sails_geo_ship_pinnace_sails_mizzen_topgallant_top_StaticMesh_MaterialInstance",
	"ship_pinnace_sails_geo_ship_pinnace_sails_mizzen_topsail_down_StaticMesh_MaterialInstance",
	"ship_pinnace_sails_geo_ship_pinnace_sails_mizzen_topsail_top_StaticMesh_MaterialInstance",
	"ship_pinnace_sails_geo_ship_pinnace_sails_spritsail_down_StaticMesh_MaterialInstance",
	"ship_pinnace_sails_geo_ship_pinnace_sails_spritsail_top_StaticMesh_MaterialInstance",
	"ship_pinnace_sails_geo_ship_pinnace_sailsmain_course_top_StaticMesh_MaterialInstance",
};

// StaticMesh(57) : shipPinnacePBR.fbx 노드 하나당 하나씩 (ATestModel::MeshNames와 같은 목록)
static const char* StaticMeshBaseNames[] = {
	"GEO_ship_pinnace_sails_forecourse_down_StaticMesh",
	"cur_anchor_rope.L_StaticMesh",
	"cur_anchor_rope.R_StaticMesh",
	"geo_ship_pinnace_aft_StaticMesh",
	"geo_ship_pinnace_anchor.L_StaticMesh",
	"geo_ship_pinnace_anchor.R_StaticMesh",
	"geo_ship_pinnace_anchor_line.L_StaticMesh",
	"geo_ship_pinnace_anchor_line.R_StaticMesh",
	"geo_ship_pinnace_bowsprit_StaticMesh",
	"geo_ship_pinnace_deck.001_StaticMesh",
	"geo_ship_pinnace_details_StaticMesh",
	"geo_ship_pinnace_foremast_StaticMesh",
	"geo_ship_pinnace_hull_StaticMesh",
	"geo_ship_pinnace_interior_StaticMesh",
	"geo_ship_pinnace_main_mast_StaticMesh",
	"geo_ship_pinnace_mizzen_mast_StaticMesh",
	"geo_ship_pinnace_pavillion_mast_StaticMesh",
	"geo_ship_pinnace_rigging_fore_topgallantsail_StaticMesh",
	"geo_ship_pinnace_rigging_forecourse_StaticMesh",
	"geo_ship_pinnace_rigging_forecourse_down_StaticMesh",
	"geo_ship_pinnace_rigging_foretopsail_StaticMesh",
	"geo_ship_pinnace_rigging_main_course_StaticMesh",
	"geo_ship_pinnace_rigging_main_top_gallant.001_StaticMesh",
	"geo_ship_pinnace_rigging_main_top_gallant_StaticMesh",
	"geo_ship_pinnace_rigging_main_top_gallant_down_StaticMesh",
	"geo_ship_pinnace_rigging_mizzen_course_StaticMesh",
	"geo_ship_pinnace_rigging_mizzen_course_down_StaticMesh",
	"geo_ship_pinnace_rigging_mizzen_topgallant_StaticMesh",
	"geo_ship_pinnace_rigging_mizzen_topgallant_down_StaticMesh",
	"geo_ship_pinnace_rigging_mizzen_topsail_StaticMesh",
	"geo_ship_pinnace_rigging_mizzen_topsail_down_StaticMesh",
	"geo_ship_pinnace_rigging_sails_main_StaticMesh",
	"geo_ship_pinnace_rigging_sails_main_down_StaticMesh",
	"geo_ship_pinnace_rigging_spritsail_StaticMesh",
	"geo_ship_pinnace_rigging_spritsail_down_StaticMesh",
	"geo_ship_pinnace_rigging_spritsail_top_StaticMesh",
	"geo_ship_pinnace_rudder_StaticMesh",
	"geo_ship_pinnace_sails_fore_topgallant_down.001_StaticMesh",
	"geo_ship_pinnace_sails_fore_topgallant_down_StaticMesh",
	"geo_ship_pinnace_sails_fore_topgallant_top_StaticMesh",
	"geo_ship_pinnace_sails_fore_topsail_down_StaticMesh",
	"geo_ship_pinnace_sails_fore_topsail_top_StaticMesh",
	"geo_ship_pinnace_sails_forecourse_top_StaticMesh",
	"geo_ship_pinnace_sails_main_course_down_StaticMesh",
	"geo_ship_pinnace_sails_main_down_StaticMesh",
	"geo_ship_pinnace_sails_main_top_StaticMesh",
	"geo_ship_pinnace_sails_main_top_gallant_down_StaticMesh",
	"geo_ship_pinnace_sails_main_top_gallant_top_StaticMesh",
	"geo_ship_pinnace_sails_mizzen_course_down_StaticMesh",
	"geo_ship_pinnace_sails_mizzen_course_top_StaticMesh",
	"geo_ship_pinnace_sails_mizzen_topgallant_down_StaticMesh",
	"geo_ship_pinnace_sails_mizzen_topgallant_top_StaticMesh",
	"geo_ship_pinnace_sails_mizzen_topsail_down_StaticMesh",
	"geo_ship_pinnace_sails_mizzen_topsail_top_StaticMesh",
	"geo_ship_pinnace_sails_spritsail_down_StaticMesh",
	"geo_ship_pinnace_sails_spritsail_top_StaticMesh",
	"geo_ship_pinnace_sailsmain_course_top_StaticMesh",
};

void RegistProjectName()
{
	FPPathManager::Get().Initialize("TEST_TextureCompression");
	FPAssetLoader* AssetLoader = static_cast<FPAssetLoader*>(FPGameInstance::Get().GetAssetLoader());
	AssetLoader->LoadGameSetting("GameSetting.json");
}

void LoadLevel()
{
	FPAssetLoader* AssetLoader = static_cast<FPAssetLoader*>(FPGameInstance::Get().GetAssetLoader());
	AssetLoader->LoadLevelData("TestTextureCompression", "TestTextureCompression.json", AssetOwner::User);
}

void LoadClassRegist()
{
	FPGameProjectClassRegistry* ClassRegistry = static_cast<FPGameProjectClassRegistry*>(FPGameInstance::Get().GetClassRegister());
	ClassRegistry->Register<GameMode>("GameMode");
	ClassRegistry->Register<GameController>("GameController");
	ClassRegistry->Register<ASkyLight>("ASkyLight");
	ClassRegistry->Register<ASkySphere>("ASkySphere");
	ClassRegistry->Register<ADirectionalLight>("ADirectionalLight");
	ClassRegistry->Register<AFreeCam>("AFreeCam");
	ClassRegistry->Register<ATestModel>("ATestModel");
}

void LoadAssets()
{
	FPAssetLoader* AssetLoader = static_cast<FPAssetLoader*>(FPGameInstance::Get().GetAssetLoader());

	// TestModel(shipPinnacePBR) 전용 Pixel Shader : DiffuseColor/NormalMap/ReflectionFactor/ShininessExponent
	// (FBXToStaticMeshPBRJsonTranslator가 Material json에 뽑아주는 Parameter 이름과 그대로 일치)
	AssetLoader->LoadPixelShader("ShipPinnacePBRPixelShader.json", AssetOwner::User);

	// ATestModel::AssetSuffix("png"/"dxt1"~"dxt5")에 맞는 Texture/Material/StaticMesh json 세트만 로드
	// (Texture -> Material(Instance) -> StaticMesh 순서로 로드해야 참조가 풀림)
	const std::string Suffix = ATestModel::AssetSuffix;

	for (const char* BaseName : TextureBaseNames)
		AssetLoader->LoadTexture("ShipPinnacePBR/" + std::string(BaseName) + "_" + Suffix + ".json", AssetOwner::User);

	for (const char* BaseName : MaterialBaseNames)
		AssetLoader->LoadMaterial("ShipPinnacePBR/" + std::string(BaseName) + "_" + Suffix + ".json", AssetOwner::User);

	for (const char* BaseName : StaticMeshBaseNames)
		AssetLoader->LoadStaticMesh("ShipPinnacePBR/" + std::string(BaseName) + "_" + Suffix + ".json", AssetOwner::User);
}

std::string ReturnStartLevel()
{
	return "TestTextureCompression";
}
