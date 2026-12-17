#include "ShipModel_Frigate.h"

//////////////////////////////////////////////////////////////////////////////
//
// 프리깃 (id = frigate) : 배 종류 데이터 (코드 등록, json 은 안 읽음)
//
//  - Meshes    : 메쉬 에셋 이름 "frigate_<파일 이름>" (StaticMesh/KM/frigate/ 의 json 과 같음, 다른 배와 안 겹치게 id 로 시작)
//  - 대포 배치는 선체 StaticMesh의 소켓에서 읽음
//  - Camera    : V+숫자 카메라 위치표 (오른Shift + V 로 맞춘 값이 콘솔에 이 형식으로 나옴)
//  - 클래스 등록 · 에셋 로드(Texture · Material · StaticMesh 전부)는 GameProjectLoader.cpp 에 직접 적음
//
//////////////////////////////////////////////////////////////////////////////

namespace
{
static const char* const Frigate_Meshes[] =
{
	"frigate_Object_14_StaticMesh",
	"frigate_Object_15_StaticMesh",
	"frigate_Object_16_StaticMesh",
	"frigate_Object_17_StaticMesh",
	"frigate_Object_18_StaticMesh",
	"frigate_Object_19_StaticMesh",
	"frigate_Object_20_StaticMesh",
	"frigate_Object_21_StaticMesh",
	"frigate_Object_22_StaticMesh",
	"frigate_Object_23_StaticMesh",
	"frigate_Object_24_StaticMesh",
	"frigate_Object_25_StaticMesh",
	"frigate_Object_26_StaticMesh",
	"frigate_Object_27_StaticMesh",
	"frigate_Object_28_StaticMesh",
	"frigate_Object_29_StaticMesh",
	"frigate_Object_2_StaticMesh",
	"frigate_Object_30_StaticMesh",
	"frigate_Object_31_StaticMesh",
	"frigate_Object_32_StaticMesh",
	"frigate_Object_33_StaticMesh",
	"frigate_Object_34_StaticMesh",
	"frigate_Object_35_StaticMesh",
	"frigate_Object_36_StaticMesh",
	"frigate_Object_37_StaticMesh",
	"frigate_Object_38_StaticMesh",
	"frigate_Object_39_StaticMesh",
	"frigate_Object_3_StaticMesh",
	"frigate_Object_40_StaticMesh",
	"frigate_Object_41_StaticMesh",
	"frigate_Object_42_StaticMesh",
	"frigate_Object_4_StaticMesh",
	"frigate_Object_5_StaticMesh",
};

static const FCameraPreset Frigate_Camera[] =
{
	{ 3.0f, { 0.0f, 9.0f, -19.0f }, { -5.0f, 0.0f, 0.0f } },
	{ 14.0f, { 0.0f, 12.0f, -19.0f }, { 5.0f, 0.0f, 0.0f } },
	{ 42.0f, { 0.0f, 19.0f, -19.0f }, { 7.5f, 0.0f, 0.0f } },
	{ 142.0f, { 0.0f, 8.0f, 0.0f }, { 12.0f, 0.0f, 0.0f } },
	{ 42.0f, { 0.0f, 13.0f, 0.0f }, { 12.0f, 0.0f, 0.0f } },
};

	FShipType Build()
	{
		FShipType T;
		T.SailSpeed = 10.0f;
		T.SailSpeedMultipliers[0] = 0.6f;
		T.SailSpeedMultipliers[1] = 1.0f;
		T.SailSpeedMultipliers[2] = 1.3f;
		T.CannonSettings.Front = { 15.0f, ShipMaxFireRange, ShipProjectileSpeed,  1.8750f };
		T.CannonSettings.Left = { 10.0f, ShipMaxFireRange, ShipProjectileSpeed, 10.0000f };
		T.CannonSettings.Right = { 10.0f, ShipMaxFireRange, ShipProjectileSpeed, 11.2500f };
		T.CannonSettings.Rear = {  8.0f, ShipMaxFireRange, ShipProjectileSpeed,  4.0000f }; // 포 없음
		T.DamageSettings = { 0.8f, 1.5f, 1, 1, 1.2f, 1 };
		T.RamConfig = {};
		T.RamCameraConfig.Offset = { 0, 9, -3 };
		T.Id = "frigate";
		T.DisplayName = u8"프리깃";
		T.Offset = { 0.0f, -2.0f, 0.0f };
		T.BowTexture = "ShipBowWaveFoam";
		T.BowTipU = 0.167f;
		T.FoamSideOn = true;
		T.FoamSide = 0.25f;
		T.FoamSideBack = 0.0f;
		T.FoamCenterBack = 0.0f;
		T.ClassName = "ShipModel_Frigate";
		T.MeshNames.assign(std::begin(Frigate_Meshes), std::end(Frigate_Meshes));

		T.Camera.assign(std::begin(Frigate_Camera), std::end(Frigate_Camera));

		//부력 설정 (예전 Assets/Model/KM/Buoyancy.json 값)
		T.Buoyancy.MaxPitchDegrees = 20.0f;
		T.Buoyancy.MaxRollDegrees = 35.0f;
		T.Buoyancy.PointScale = 1.0f;
		T.Buoyancy.ReferenceDraft = 2.0f;
		T.Buoyancy.InertiaScale = { 1.0f, 100.0f };
		T.Buoyancy.bCustomCenterOfMass = false;
		T.Buoyancy.Front = { -0.0305f, -2.2342f, 30.133f };
		T.Buoyancy.BackLeft = { -9.2957f, -2.2342f, -25.0943f };
		T.Buoyancy.BackRight = { 9.2347f, -2.2342f, -25.0943f };
		T.Buoyancy.FrontOffset = { 0.0f, 0.0f };
		T.Buoyancy.BackLeftOffset = { 0.0f, 0.0f };
		T.Buoyancy.BackRightOffset = { 0.0f, 0.0f };

		return T;
	}
}

const FShipType& ShipModel_Frigate::Type()
{
	static const FShipType T = Build();
	return T;
}
