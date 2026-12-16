#include "ATestModel.h"
#include "ForestPearlEngine/FPSceneComponent.h"
#include "ForestPearlEngine/FPStaticMeshComponent.h"
#include <string>

// shipPinnacePBR.fbx 노드 57개 = StaticMesh 57개 (FBXToStaticMeshPBRJsonTranslator가 노드 하나당 하나씩 뽑음)
// 여기 적힌 이름은 접미사(_png 등)를 뺀 공통 부분이며, Assets/StaticMesh/ShipPinnacePBR 안의
// "<이 이름>_<AssetSuffix>.json" 파일의 Name 필드와 그대로 일치해야 함
static const char* MeshNames[] = {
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
static const int MESH_COUNT = sizeof(MeshNames) / sizeof(MeshNames[0]);

void ATestModel::Initialize()
{
	Root = new FPSceneComponent(this);
	SetRootComponent(Root);

	// StaticMesh json이 자기 Material을 직접 들고 있어 컴포넌트만 만들면 자동 적용됨
	// 실제 로드된 StaticMesh 이름은 "<MeshNames[i]>_<AssetSuffix>" (예: ..._StaticMesh_dxt1)
	for (int i = 0; i < MESH_COUNT; ++i)
	{
		const std::string FullMeshName = std::string(MeshNames[i]) + "_" + AssetSuffix;

		FPStaticMeshComponent* Mesh = new FPStaticMeshComponent(this, FullMeshName);
		Mesh->SetupAttachment(Root);
		Meshes.push_back(Mesh);
	}
}

void ATestModel::BeginPlay()
{
}

void ATestModel::Tick()
{
	__super::Tick();
}
