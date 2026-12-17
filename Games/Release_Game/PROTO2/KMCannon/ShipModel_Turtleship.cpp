#include "ShipModel_Turtleship.h"

//////////////////////////////////////////////////////////////////////////////
//
// 거북선 (기본) (id = turtleship) : 배 종류 데이터 (코드 등록, json 은 안 읽음)
//
//  - Meshes    : 메쉬 에셋 이름 "turtleship_<파일 이름>" (StaticMesh/KM/turtleship/ 의 json 과 같음, 다른 배와 안 겹치게 id 로 시작)
//  - 대포 배치는 선체 StaticMesh의 소켓에서 읽음
//  - Camera    : V+숫자 카메라 위치표 (오른Shift + V 로 맞춘 값이 콘솔에 이 형식으로 나옴)
//  - 클래스 등록 · 에셋 로드(Texture · Material · StaticMesh 전부)는 GameProjectLoader.cpp 에 직접 적음
//
//////////////////////////////////////////////////////////////////////////////

namespace
{
static const char* const Turtleship_Meshes[] =
{
	"turtleship_Object_11_StaticMesh",
	"turtleship_Object_13_StaticMesh",
	"turtleship_Object_15_StaticMesh",
	"turtleship_Object_17_StaticMesh",
	"turtleship_Object_19_StaticMesh",
	"turtleship_Object_21_StaticMesh",
	"turtleship_Object_22_StaticMesh",
	"turtleship_Object_24_StaticMesh",
	"turtleship_Object_25_StaticMesh",
	"turtleship_Object_27_StaticMesh",
	"turtleship_Object_29_StaticMesh",
	"turtleship_Object_31_StaticMesh",
	"turtleship_Object_33_StaticMesh",
	"turtleship_Object_35_StaticMesh",
	"turtleship_Object_7_StaticMesh",
	"turtleship_Object_9_StaticMesh",
};

static const FCameraPreset Turtleship_Camera[] =
{
	{ 9.0f, { 0.0f, 9.0f, -10.0f }, { -5.0f, 0.0f, 0.0f } },
	{ 25.0f, { 0.0f, 12.0f, -10.0f }, { 5.0f, 0.0f, 0.0f } },
	{ 50.0f, { 0.0f, 19.0f, -10.0f }, { 7.5f, 0.0f, 0.0f } },
	{ 60.0f, { 0.0f, 8.0f, 0.0f }, { 12.0f, 0.0f, 0.0f } },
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
		T.CannonSettings.Front = { 15.0f, ShipMaxFireRange, ShipProjectileSpeed,  3.7500f };
		T.CannonSettings.Left = { 10.0f, ShipMaxFireRange, ShipProjectileSpeed, 13.1250f };
		T.CannonSettings.Right = { 10.0f, ShipMaxFireRange, ShipProjectileSpeed, 13.1250f };
		T.CannonSettings.Rear = {  8.0f, ShipMaxFireRange, ShipProjectileSpeed,  2.0000f };
		T.DamageSettings = { 0.8f, 1.5f, 1, 1, 1.2f, 1 };
		T.RamConfig = {};
		T.RamCameraConfig.Offset = { 0, 7, -3 };
		T.Id = "turtleship";
		T.DisplayName = u8"거북선";
		T.Offset = { 0.0f, -1.3f, 0.0f };
		T.BowTexture = "ShipBowWaveFoamWideC";
		T.BowTipU = 0.211f;
		T.FoamSideOn = true;
		T.FoamSide = 0.26f;
		T.FoamSideBack = -0.1f;
		T.FoamCenterBack = 0.0f;
		T.ClassName = "ShipModel_Turtleship";
		T.MeshNames.assign(std::begin(Turtleship_Meshes), std::end(Turtleship_Meshes));

		T.Camera.assign(std::begin(Turtleship_Camera), std::end(Turtleship_Camera));

		//부력 설정 (예전 Assets/Model/KM/Buoyancy.json 값)
		T.Buoyancy.MaxPitchDegrees = 20.0f;
		T.Buoyancy.MaxRollDegrees = 35.0f;
		T.Buoyancy.PointScale = 1.0f;
		T.Buoyancy.ReferenceDraft = 2.0f;
		T.Buoyancy.InertiaScale = { 1.0f, 10.0f };
		T.Buoyancy.bCustomCenterOfMass = false;
		T.Buoyancy.Front = { 0.0108f, -1.9948f, 11.5816f };
		T.Buoyancy.BackLeft = { -5.5103f, -1.9948f, -12.8637f };
		T.Buoyancy.BackRight = { 5.5319f, -1.9948f, -12.8637f };
		T.Buoyancy.FrontOffset = { 0.0f, 0.0f };
		T.Buoyancy.BackLeftOffset = { 0.0f, 0.0f };
		T.Buoyancy.BackRightOffset = { 0.0f, 0.0f };

		return T;
	}
}

const FShipType& ShipModel_Turtleship::Type()
{
	static const FShipType T = Build();
	return T;
}
