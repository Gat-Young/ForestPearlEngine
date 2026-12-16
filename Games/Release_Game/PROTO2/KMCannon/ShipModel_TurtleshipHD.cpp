#include "ShipModel_TurtleshipHD.h"

//////////////////////////////////////////////////////////////////////////////
//
// 거북선 HD (TEST_TurtleShip) (id = turtleshipHD) : 배 종류 데이터 (코드 등록, json 은 안 읽음)
//
//  - Meshes    : 메쉬 에셋 이름 "turtleshipHD_<파일 이름>" (StaticMesh/KM/turtleshipHD/ 의 json 과 같음, 다른 배와 안 겹치게 id 로 시작)
//  - Muzzles   : 배 모델 기준 포구 위치 · 회전 (Blender 에서 내보낸 값을 엔진 축으로 바꾼 것)
//  - Camera    : V+숫자 카메라 위치표 (오른Shift + V 로 맞춘 값이 콘솔에 이 형식으로 나옴)
//  - 클래스 등록 · 에셋 로드(Texture · Material · StaticMesh 전부)는 GameProjectLoader.cpp 에 직접 적음
//
//////////////////////////////////////////////////////////////////////////////

namespace
{
using namespace ShipTypeBuild;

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
	"turtleshipHD_SM_Prop_Cannon_Box10_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Box11_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Box12_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Box13_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Box14_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Box15_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Box16_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Box2_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Box3_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Box4_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Box5_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Box6_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Box7_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Box8_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Box9_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Box_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Cannon10_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Cannon11_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Cannon12_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Cannon13_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Cannon14_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Cannon15_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Cannon16_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Cannon2_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Cannon3_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Cannon4_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Cannon5_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Cannon6_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Cannon7_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Cannon8_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Cannon9_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Cannon_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Cylinder10_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Cylinder11_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Cylinder12_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Cylinder13_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Cylinder14_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Cylinder15_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Cylinder16_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Cylinder2_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Cylinder3_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Cylinder4_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Cylinder5_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Cylinder6_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Cylinder7_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Cylinder8_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Cylinder9_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Cylinder_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Rope10_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Rope11_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Rope12_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Rope13_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Rope14_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Rope15_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Rope16_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Rope2_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Rope3_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Rope4_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Rope5_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Rope6_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Rope7_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Rope8_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Rope9_StaticMesh",
	"turtleshipHD_SM_Prop_Cannon_Rope_StaticMesh",
	"turtleshipHD_SM_Prop_Head_1F_Column_StaticMesh",
	"turtleshipHD_SM_Prop_Head_1F_Face_StaticMesh",
	"turtleshipHD_SM_Prop_Head_2F_StaticMesh",
	"turtleshipHD_SM_Prop_Head_Cannon_StaticMesh",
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
		T.Id = "turtleshipHD";
		T.Offset = { 0.0f, 0.0f, 0.0f };
		T.BowTexture = "ShipBowWaveFoamWideC";
		T.BowWidth = 1.0f;
		T.BowAhead = -0.07f;
		T.FoamSideOn = true;
		T.FoamSide = 0.26f;
		T.FoamSideBack = -0.1f;
		T.FoamCenterBack = 0.0f;
		T.ClassName = "ShipModel_TurtleshipHD";
		T.MeshNames.assign(std::begin(TurtleshipHD_Meshes), std::end(TurtleshipHD_Meshes));
		return T;
	}
}

const FShipType& ShipModel_TurtleshipHD::Type()
{
	static const FShipType T = Build();
	return T;
}
