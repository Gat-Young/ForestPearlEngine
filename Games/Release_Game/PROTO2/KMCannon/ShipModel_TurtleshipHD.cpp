#include "ShipModel_TurtleshipHD.h"

//////////////////////////////////////////////////////////////////////////////
//
// 거북선 HD (TEST_TurtleShip) (id = turtleshipHD) : 배 종류 데이터 (코드 등록, json 은 안 읽음)
//
//  - Meshes    : 메쉬 에셋 이름 "turtleshipHD_<파일 이름>" (StaticMesh/KM/turtleshipHD/ 의 json 과 같음, 다른 배와 안 겹치게 id 로 시작)
//  - 대포 배치는 선체 StaticMesh의 소켓에서 읽음
//  - Camera    : V+숫자 카메라 위치표 (오른Shift + V 로 맞춘 값이 콘솔에 이 형식으로 나옴)
//  - 클래스 등록 · 에셋 로드(Texture · Material · StaticMesh 전부)는 GameProjectLoader.cpp 에 직접 적음
//
//////////////////////////////////////////////////////////////////////////////

namespace
{
static const char* const TurtleshipHD_Meshes[] =
{
	"turtleshipHD_SKM_Flag_Subflag.001_StaticMesh",
	"turtleshipHD_SM_1F_Floor_StaticMesh",
	"turtleshipHD_SM_1F_LeftWall_01_StaticMesh",
	"turtleshipHD_SM_1F_LeftWall_02_StaticMesh",
	"turtleshipHD_SM_1F_Pole_StaticMesh",
	"turtleshipHD_SM_1F_PoleCap_01_StaticMesh",
	"turtleshipHD_SM_1F_PoleCap_02_StaticMesh",
	"turtleshipHD_SM_1F_RightWall_01_StaticMesh",
	"turtleshipHD_SM_1F_RightWall_02_StaticMesh",
	"turtleshipHD_SM_2F_Column_Acc_StaticMesh",
	"turtleshipHD_SM_2F_Floor_DownPallet_01_StaticMesh",
	"turtleshipHD_SM_2F_Floor_DownPallet_02_StaticMesh",
	"turtleshipHD_SM_2F_Floor_DownPallet_03_StaticMesh",
	"turtleshipHD_SM_2F_Floor_DownPallet_04_StaticMesh",
	"turtleshipHD_SM_2F_Floor_Frame_StaticMesh",
	"turtleshipHD_SM_2F_Floor_Hole_StaticMesh",
	"turtleshipHD_SM_2F_Floor_Nail_StaticMesh",
	"turtleshipHD_SM_2F_Floor_UpPallet_01_StaticMesh",
	"turtleshipHD_SM_2F_Floor_UpPallet_02_StaticMesh",
	"turtleshipHD_SM_2F_Floor_UpPallet_03_StaticMesh",
	"turtleshipHD_SM_2F_Floor_UpPallet_04_StaticMesh",
	"turtleshipHD_SM_2F_Floor_UpPallet_05_StaticMesh",
	"turtleshipHD_SM_2F_Floor_UpPallet_06_StaticMesh",
	"turtleshipHD_SM_2F_Floor_UpPallet_07_StaticMesh",
	"turtleshipHD_SM_2F_Interior_Column_01_StaticMesh",
	"turtleshipHD_SM_2F_Interior_Column_02_StaticMesh",
	"turtleshipHD_SM_2F_Interior_Pole_StaticMesh",
	"turtleshipHD_SM_2F_Interior_Shelves_StaticMesh",
	"turtleshipHD_SM_2F_Outside_Outside_StaticMesh",
	"turtleshipHD_SM_2F_Wall_Acc_01_StaticMesh",
	"turtleshipHD_SM_2F_Wall_Acc_02_StaticMesh",
	"turtleshipHD_SM_2F_Wall_Back_01_Door_StaticMesh",
	"turtleshipHD_SM_2F_Wall_Back_01_StaticMesh",
	"turtleshipHD_SM_2F_Wall_Back_02_Door_StaticMesh",
	"turtleshipHD_SM_2F_Wall_Back_02_StaticMesh",
	"turtleshipHD_SM_2F_Wall_Column_StaticMesh",
	"turtleshipHD_SM_2F_Wall_Front_StaticMesh",
	"turtleshipHD_SM_2F_Wall_Side_01_StaticMesh",
	"turtleshipHD_SM_2F_Wall_Side_02_StaticMesh",
	"turtleshipHD_SM_2F_Wall_Side_03_StaticMesh",
	"turtleshipHD_SM_2F_Wall_Side_04_01_StaticMesh",
	"turtleshipHD_SM_2F_Wall_Side_04_02_StaticMesh",
	"turtleshipHD_SM_2F_Wall_Side_04_03_StaticMesh",
	"turtleshipHD_SM_2F_Wall_Side_04_04_StaticMesh",
	"turtleshipHD_SM_2F_Wall_Side_05_01_StaticMesh",
	"turtleshipHD_SM_2F_Wall_Side_05_02_StaticMesh",
	"turtleshipHD_SM_2F_Wall_Side_05_03_StaticMesh",
	"turtleshipHD_SM_2F_Wall_Side_05_04_StaticMesh",
	"turtleshipHD_SM_2F_Wall_Side_06_StaticMesh",
	"turtleshipHD_SM_2F_Wall_Side_07_StaticMesh",
	"turtleshipHD_SM_2F_Wall_Side_08_StaticMesh",
	"turtleshipHD_SM_2F_Wall_Side_09_StaticMesh",
	"turtleshipHD_SM_2F_Wall_Side_10_StaticMesh",
	"turtleshipHD_SM_2F_Wall_Side_11_StaticMesh",
	"turtleshipHD_SM_2F_Wall_Side_12_StaticMesh",
	"turtleshipHD_SM_Cap_Nail_01_StaticMesh",
	"turtleshipHD_SM_Cap_Nail_02_StaticMesh",
	"turtleshipHD_SM_Cap_Pin_01_StaticMesh",
	"turtleshipHD_SM_Cap_Pin_02_StaticMesh",
	"turtleshipHD_SM_Cap_Road_01_Door01_StaticMesh",
	"turtleshipHD_SM_Cap_Road_01_Door02_StaticMesh",
	"turtleshipHD_SM_Cap_Road_01_StaticMesh",
	"turtleshipHD_SM_Cap_Road_02_Door01_StaticMesh",
	"turtleshipHD_SM_Cap_Road_02_Door02_StaticMesh",
	"turtleshipHD_SM_Cap_Road_02_StaticMesh",
	"turtleshipHD_SM_Cap_SteelShell_01_StaticMesh",
	"turtleshipHD_SM_Cap_SteelShell_02_StaticMesh",
	"turtleshipHD_SM_Cap_Wire_StaticMesh",
	"turtleshipHD_SM_Cap_WireFrame_01_StaticMesh",
	"turtleshipHD_SM_Cap_WireFrame_02_StaticMesh",
	"turtleshipHD_SM_Cap_WoodShell_01_StaticMesh",
	"turtleshipHD_SM_Cap_WoodShell_02_StaticMesh",
	"turtleshipHD_SM_Flag_Column_StaticMesh",
	"turtleshipHD_SM_Flag_MainFlag_StaticMesh",
	"turtleshipHD_SM_Flag_Pole_StaticMesh",
	"turtleshipHD_SM_Flag_Rope_01_StaticMesh",
	"turtleshipHD_SM_Flag_Rope_02_StaticMesh",
	"turtleshipHD_SM_Prop_Head_1F_Column_StaticMesh",
	"turtleshipHD_SM_Prop_Head_1F_Face_StaticMesh",
	"turtleshipHD_SM_Prop_Head_2F_StaticMesh",
	"turtleshipHD_SM_Prop_Head_Pallet_StaticMesh",
	"turtleshipHD_SM_Prop_Head_Wall_01_StaticMesh",
	"turtleshipHD_SM_Prop_Head_Wall_02_StaticMesh",
	"turtleshipHD_SM_Prop_Head_Wheel_StaticMesh",
	"turtleshipHD_SM_Prop_Paddle10_StaticMesh",
	"turtleshipHD_SM_Prop_Paddle11_StaticMesh",
	"turtleshipHD_SM_Prop_Paddle12_StaticMesh",
	"turtleshipHD_SM_Prop_Paddle13_StaticMesh",
	"turtleshipHD_SM_Prop_Paddle14_StaticMesh",
	"turtleshipHD_SM_Prop_Paddle15_StaticMesh",
	"turtleshipHD_SM_Prop_Paddle16_StaticMesh",
	"turtleshipHD_SM_Prop_Paddle2_StaticMesh",
	"turtleshipHD_SM_Prop_Paddle3_StaticMesh",
	"turtleshipHD_SM_Prop_Paddle4_StaticMesh",
	"turtleshipHD_SM_Prop_Paddle5_StaticMesh",
	"turtleshipHD_SM_Prop_Paddle6_StaticMesh",
	"turtleshipHD_SM_Prop_Paddle7_StaticMesh",
	"turtleshipHD_SM_Prop_Paddle8_StaticMesh",
	"turtleshipHD_SM_Prop_Paddle9_StaticMesh",
	"turtleshipHD_SM_Prop_Paddle_StaticMesh",
};

	FShipType Build()
	{
		FShipType T;
		T.SailSpeed = 10.0f;
		T.SailSpeedMultipliers[0] = 0.6f;
		T.SailSpeedMultipliers[1] = 1.0f;
		T.SailSpeedMultipliers[2] = 1.3f;
		T.CannonSettings.Front = { 15.0f, ShipMaxFireRange, ShipProjectileSpeed,  0.9375f };
		T.CannonSettings.Left = { 10.0f, ShipMaxFireRange, ShipProjectileSpeed,  5.0000f };
		T.CannonSettings.Right = { 10.0f, ShipMaxFireRange, ShipProjectileSpeed,  5.0000f };
		T.CannonSettings.Rear = {  8.0f, ShipMaxFireRange, ShipProjectileSpeed,  4.0000f }; // 포 없음
		T.DamageSettings = { 0.8f, 1.5f, 1, 1, 1.2f, 1 };
		T.RamConfig = {};
		T.RamCameraConfig.Offset = { 0, 8, -3 };
		T.Id = "turtleshipHD";
		T.DisplayName = u8"귀선";
		T.Offset = { 0.0f, 0.0f, 0.0f };
		T.BowTexture = "ShipBowWaveFoamWideC";
		T.BowTipU = 0.224f;
		T.FoamSideOn = true;
		T.FoamSide = 0.26f;
		T.FoamSideBack = -0.1f;
		T.FoamCenterBack = 0.0f;
		T.ClassName = "ShipModel_TurtleshipHD";
		T.MeshNames.assign(std::begin(TurtleshipHD_Meshes), std::end(TurtleshipHD_Meshes));

		//부력 설정 (예전 Assets/Model/KM/Buoyancy.json 값 - 이 종류는 항목이 없어 기본값을 쓰던 것)
		T.Buoyancy.MaxPitchDegrees = 20.0f;
		T.Buoyancy.MaxRollDegrees = 35.0f;
		T.Buoyancy.PointScale = 1.0f;
		T.Buoyancy.ReferenceDraft = 1.5f;
		T.Buoyancy.InertiaScale = { 1.0f, 1.0f };
		T.Buoyancy.bCustomCenterOfMass = false;
		T.Buoyancy.Front = { -0.1628f, 0.1026f, 21.3337f };
		T.Buoyancy.BackLeft = { -6.1912f, 0.1026f, -16.9427f };
		T.Buoyancy.BackRight = { 5.8656f, 0.1026f, -16.9427f };
		T.Buoyancy.FrontOffset = { 0.0f, 0.0f };
		T.Buoyancy.BackLeftOffset = { 0.0f, 0.0f };
		T.Buoyancy.BackRightOffset = { 0.0f, 0.0f };

		return T;
	}
}

const FShipType& ShipModel_TurtleshipHD::Type()
{
	static const FShipType T = Build();
	return T;
}
