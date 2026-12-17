#include "ShipModel_ShipPinnacePBR.h"

//////////////////////////////////////////////////////////////////////////////
//
// 핀네이스 (PBR) (id = shipPinnacePBR) : 배 종류 데이터 (코드 등록, json 은 안 읽음)
//
//  - Meshes    : 메쉬 에셋 이름 "shipPinnacePBR_<파일 이름>" (StaticMesh/KM/shipPinnacePBR/ 의 json 과 같음, 다른 배와 안 겹치게 id 로 시작)
//  - 대포 배치는 선체 StaticMesh의 소켓에서 읽음
//  - Camera    : V+숫자 카메라 위치표 (오른Shift + V 로 맞춘 값이 콘솔에 이 형식으로 나옴)
//  - 클래스 등록 · 에셋 로드(Texture · Material · StaticMesh 전부)는 GameProjectLoader.cpp 에 직접 적음
//
//////////////////////////////////////////////////////////////////////////////

namespace
{
static const char* const ShipPinnacePBR_Meshes[] =
{
	"shipPinnacePBR_geo_ship_pinnace_aft_StaticMesh",
	"shipPinnacePBR_geo_ship_pinnace_anchor.L_StaticMesh",
	"shipPinnacePBR_geo_ship_pinnace_anchor.R_StaticMesh",
	"shipPinnacePBR_geo_ship_pinnace_anchor_line.L_StaticMesh",
	"shipPinnacePBR_geo_ship_pinnace_anchor_line.R_StaticMesh",
	"shipPinnacePBR_geo_ship_pinnace_bowsprit_StaticMesh",
	"shipPinnacePBR_geo_ship_pinnace_deck.001_StaticMesh",
	"shipPinnacePBR_geo_ship_pinnace_details_StaticMesh",
	"shipPinnacePBR_geo_ship_pinnace_foremast_StaticMesh",
	"shipPinnacePBR_geo_ship_pinnace_hull_StaticMesh",
	"shipPinnacePBR_geo_ship_pinnace_interior_StaticMesh",
	"shipPinnacePBR_geo_ship_pinnace_main_mast_StaticMesh",
	"shipPinnacePBR_geo_ship_pinnace_mizzen_mast_StaticMesh",
	"shipPinnacePBR_geo_ship_pinnace_pavillion_mast_StaticMesh",
	"shipPinnacePBR_geo_ship_pinnace_rigging_fore_topgallantsail_StaticMesh",
	"shipPinnacePBR_geo_ship_pinnace_rigging_forecourse_down_StaticMesh",
	"shipPinnacePBR_geo_ship_pinnace_rigging_forecourse_StaticMesh",
	"shipPinnacePBR_geo_ship_pinnace_rigging_foretopsail_StaticMesh",
	"shipPinnacePBR_geo_ship_pinnace_rigging_main_course_StaticMesh",
	"shipPinnacePBR_geo_ship_pinnace_rigging_main_top_gallant.001_StaticMesh",
	"shipPinnacePBR_geo_ship_pinnace_rigging_main_top_gallant_down_StaticMesh",
	"shipPinnacePBR_geo_ship_pinnace_rigging_main_top_gallant_StaticMesh",
	"shipPinnacePBR_geo_ship_pinnace_rigging_mizzen_course_down_StaticMesh",
	"shipPinnacePBR_geo_ship_pinnace_rigging_mizzen_course_StaticMesh",
	"shipPinnacePBR_geo_ship_pinnace_rigging_mizzen_topgallant_down_StaticMesh",
	"shipPinnacePBR_geo_ship_pinnace_rigging_mizzen_topgallant_StaticMesh",
	"shipPinnacePBR_geo_ship_pinnace_rigging_mizzen_topsail_down_StaticMesh",
	"shipPinnacePBR_geo_ship_pinnace_rigging_mizzen_topsail_StaticMesh",
	"shipPinnacePBR_geo_ship_pinnace_rigging_sails_main_down_StaticMesh",
	"shipPinnacePBR_geo_ship_pinnace_rigging_sails_main_StaticMesh",
	"shipPinnacePBR_geo_ship_pinnace_rigging_spritsail_down_StaticMesh",
	"shipPinnacePBR_geo_ship_pinnace_rigging_spritsail_StaticMesh",
	"shipPinnacePBR_geo_ship_pinnace_rigging_spritsail_top_StaticMesh",
	"shipPinnacePBR_geo_ship_pinnace_rudder_StaticMesh",
	"shipPinnacePBR_geo_ship_pinnace_sails_fore_topgallant_down.001_StaticMesh",
	"shipPinnacePBR_geo_ship_pinnace_sails_fore_topgallant_down_StaticMesh",
	"shipPinnacePBR_geo_ship_pinnace_sails_fore_topgallant_top_StaticMesh",
	"shipPinnacePBR_geo_ship_pinnace_sails_fore_topsail_down_StaticMesh",
	"shipPinnacePBR_geo_ship_pinnace_sails_fore_topsail_top_StaticMesh",
	"shipPinnacePBR_GEO_ship_pinnace_sails_forecourse_down_StaticMesh",
	"shipPinnacePBR_geo_ship_pinnace_sails_forecourse_top_StaticMesh",
	"shipPinnacePBR_geo_ship_pinnace_sails_main_course_down_StaticMesh",
	"shipPinnacePBR_geo_ship_pinnace_sails_main_down_StaticMesh",
	"shipPinnacePBR_geo_ship_pinnace_sails_main_top_gallant_down_StaticMesh",
	"shipPinnacePBR_geo_ship_pinnace_sails_main_top_gallant_top_StaticMesh",
	"shipPinnacePBR_geo_ship_pinnace_sails_main_top_StaticMesh",
	"shipPinnacePBR_geo_ship_pinnace_sails_mizzen_course_down_StaticMesh",
	"shipPinnacePBR_geo_ship_pinnace_sails_mizzen_course_top_StaticMesh",
	"shipPinnacePBR_geo_ship_pinnace_sails_mizzen_topgallant_down_StaticMesh",
	"shipPinnacePBR_geo_ship_pinnace_sails_mizzen_topgallant_top_StaticMesh",
	"shipPinnacePBR_geo_ship_pinnace_sails_mizzen_topsail_down_StaticMesh",
	"shipPinnacePBR_geo_ship_pinnace_sails_mizzen_topsail_top_StaticMesh",
	"shipPinnacePBR_geo_ship_pinnace_sails_spritsail_down_StaticMesh",
	"shipPinnacePBR_geo_ship_pinnace_sails_spritsail_top_StaticMesh",
	"shipPinnacePBR_geo_ship_pinnace_sailsmain_course_top_StaticMesh",
};

static const FCameraPreset ShipPinnacePBR_Camera[] =
{
	{ 9.0f, { 0.0f, 9.0f, -10.0f }, { -5.0f, 0.0f, 0.0f } },
	{ 25.0f, { 0.0f, 12.0f, -10.0f }, { 5.0f, 0.0f, 0.0f } },
	{ 50.0f, { 0.0f, 19.0f, -10.0f }, { 7.5f, 0.0f, 0.0f } },
	{ 142.0f, { 0.0f, 8.0f, 0.0f }, { 12.0f, 0.0f, 0.0f } },
	{ 50.0f, { 0.0f, 13.0f, 0.0f }, { 12.0f, 0.0f, 0.0f } },
};

	FShipType Build()
	{
		FShipType T;
		T.SailSpeed = 10.0f;
		T.SailSpeedMultipliers[0] = 0.6f;
		T.SailSpeedMultipliers[1] = 1.0f;
		T.SailSpeedMultipliers[2] = 1.3f;
		T.CannonSettings.Front = { 15.0f, ShipMaxFireRange, ShipProjectileSpeed,  6.0000f }; // 포 없음
		T.CannonSettings.Left = { 10.0f, ShipMaxFireRange, ShipProjectileSpeed,  7.5000f };
		T.CannonSettings.Right = { 10.0f, ShipMaxFireRange, ShipProjectileSpeed,  7.5000f };
		T.CannonSettings.Rear = {  8.0f, ShipMaxFireRange, ShipProjectileSpeed,  1.0000f };
		T.DamageSettings = { 0.8f, 1.5f, 1, 1, 1.2f, 1 };
		T.RamConfig = {};
		T.RamCameraConfig.Offset = { 0, 6, -3 };
		T.Id = "shipPinnacePBR";
		T.DisplayName = u8"피나스";
		T.Offset = { 0.0f, -0.2f, 0.0f };
		T.BowTexture = "ShipBowWaveFoam";
		T.BowTipU = 0.177f;
		T.FoamSideOn = true;
		T.FoamSide = 0.35f;
		T.FoamSideBack = -0.2f;
		T.FoamCenterBack = -0.15f;
		T.ClassName = "ShipModel_ShipPinnacePBR";
		T.MeshNames.assign(std::begin(ShipPinnacePBR_Meshes), std::end(ShipPinnacePBR_Meshes));

		T.Camera.assign(std::begin(ShipPinnacePBR_Camera), std::end(ShipPinnacePBR_Camera));

		//부력 설정 (예전 Assets/Model/KM/Buoyancy.json 값)
		T.Buoyancy.MaxPitchDegrees = 20.0f;
		T.Buoyancy.MaxRollDegrees = 35.0f;
		T.Buoyancy.PointScale = 1.0f;
		T.Buoyancy.ReferenceDraft = 2.0f;
		T.Buoyancy.InertiaScale = { 1.0f, 100.0f };
		T.Buoyancy.bCustomCenterOfMass = false;
		T.Buoyancy.Front = { -0.024f, -2.5993f, 20.8129f };
		T.Buoyancy.BackLeft = { -4.7888f, -2.5993f, -18.9761f };
		T.Buoyancy.BackRight = { 4.7408f, -2.5993f, -18.9761f };
		T.Buoyancy.FrontOffset = { 0.0f, 0.0f };
		T.Buoyancy.BackLeftOffset = { 0.0f, 0.0f };
		T.Buoyancy.BackRightOffset = { 0.0f, 0.0f };

		return T;
	}
}

const FShipType& ShipModel_ShipPinnacePBR::Type()
{
	static const FShipType T = Build();
	return T;
}
