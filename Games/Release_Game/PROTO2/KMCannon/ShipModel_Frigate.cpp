#include "ShipModel_Frigate.h"

//////////////////////////////////////////////////////////////////////////////
//
// 프리깃 (id = frigate) : 배 종류 데이터 (코드 등록, json 은 안 읽음)
//
//  - Meshes    : 메쉬 에셋 이름 "frigate_<파일 이름>" (StaticMesh/KM/frigate/ 의 json 과 같음, 다른 배와 안 겹치게 id 로 시작)
//  - Muzzles   : 배 모델 기준 포구 위치 · 회전 (Blender 에서 내보낸 값을 엔진 축으로 바꾼 것)
//  - Camera    : V+숫자 카메라 위치표 (오른Shift + V 로 맞춘 값이 콘솔에 이 형식으로 나옴)
//  - 클래스 등록 · 에셋 로드(Texture · Material · StaticMesh 전부)는 GameProjectLoader.cpp 에 직접 적음
//
//////////////////////////////////////////////////////////////////////////////

namespace
{
using namespace ShipTypeBuild;

static const char* const Frigate_Meshes[] =
{
	"frigate_Object_10_StaticMesh",
	"frigate_Object_11_StaticMesh",
	"frigate_Object_12_StaticMesh",
	"frigate_Object_13_StaticMesh",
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
	"frigate_Object_6_StaticMesh",
	"frigate_Object_7_StaticMesh",
	"frigate_Object_8_StaticMesh",
	"frigate_Object_9_StaticMesh",
};

static const FShipMuzzle Frigate_Muzzles[] =
{
	Muz(4.34094f, 7.9475832f, -15.4181919f,  0.660986066f, -0.573286355f, -0.365779012f, -0.317247421f),
	Muz(-3.95262623f, 7.96431017f, -15.2764235f,  0.664569139f, -0.57534951f, 0.360462666f, 0.312069744f),
	Muz(5.17978382f, 7.77415705f, -12.0061932f,  0.523137867f, -0.461366534f, -0.53742379f, -0.473965555f),
	Muz(-4.87251377f, 7.78060722f, -12.0670824f,  0.537194133f, -0.474407732f, 0.522733927f, 0.461637467f),
	Muz(5.20292997f, 7.69992065f, -9.52569485f,  0.522553623f, -0.460958183f, -0.537885785f, -0.474482954f),
	Muz(-4.87249041f, 7.66712952f, -9.59573364f,  0.537258029f, -0.474458724f, 0.522673666f, 0.461578935f),
	Muz(5.28082037f, 5.67406607f, -12.6785269f,  0.52880311f, -0.466773272f, -0.531443119f, -0.469103634f),
	Muz(-4.97087145f, 5.675107f, -12.6429739f,  0.530217111f, -0.467973679f, 0.530079782f, 0.467852473f),
	Muz(5.34285069f, 5.53641844f, -9.2179718f,  0.529641449f, -0.467465907f, -0.530654669f, -0.468360215f),
	Muz(-5.11154079f, 5.55106258f, -9.30684471f,  0.530216873f, -0.467973381f, 0.53008002f, 0.467852652f),
	Muz(-5.12690878f, 5.48338223f, -5.83617592f,  0.530250371f, -0.467997909f, 0.530051768f, 0.467822462f),
	Muz(-5.1269083f, 5.45005274f, -2.45445657f,  0.530051827f, -0.467821926f, 0.530250907f, 0.46799764f),
	Muz(5.30767059f, 7.67231369f, 2.13416553f,  0.525621831f, -0.462840587f, -0.535705686f, -0.471719921f),
	Muz(-4.87250853f, 7.78060675f, 2.15215039f,  0.537192345f, -0.474408329f, 0.522733569f, 0.461639345f),
	Muz(5.3049593f, 7.67232752f, 8.26671982f,  0.517042816f, -0.455288827f, -0.54398787f, -0.479015738f),
	Muz(-4.99911785f, 7.66112137f, 8.00486851f,  0.544723213f, -0.481937349f, 0.514008045f, 0.45476234f),
	Muz(5.30502796f, 7.77466011f, 12.8338184f,  0.516843617f, -0.455104768f, -0.544185758f, -0.479180723f),
	Muz(-4.83270788f, 7.79034853f, 12.575057f,  0.544885397f, -0.482082486f, 0.513834536f, 0.454610407f),
	Muz(4.68580532f, 7.95896196f, 15.9406824f,  0.519144118f, -0.456116766f, -0.542997897f, -0.477074623f),
	Muz(-4.63530636f, 7.8906436f, 15.6809616f,  0.545517325f, -0.484030783f, 0.511781693f, 0.454097539f),
	Muz(3.88250303f, 8.16838646f, 19.5712605f,  0.518985689f, -0.455950618f, -0.543176115f, -0.477202982f),
	Muz(-3.92396903f, 8.17012978f, 19.3120155f,  0.545487225f, -0.483991474f, 0.511826456f, 0.454125315f),
	Muz(5.52117157f, 5.39805222f, 0.754204631f,  0.528355002f, -0.470073134f, -0.528220057f, -0.46995303f),
	Muz(-5.12689972f, 5.41697407f, 0.937641144f,  0.530250371f, -0.46799767f, 0.530052066f, 0.467822403f),
	Muz(5.51829052f, 5.45876265f, 4.349998f,  0.528355598f, -0.47007376f, -0.528219402f, -0.469952524f),
	Muz(-5.12690067f, 5.47768545f, 4.48630619f,  0.530252099f, -0.4679977f, 0.530051589f, 0.467820734f),
	Muz(5.51001406f, 5.4760375f, 7.65201378f,  0.528076649f, -0.469830394f, -0.528493464f, -0.470201135f),
	Muz(-5.1269002f, 5.49326277f, 7.74226856f,  0.530052543f, -0.467821807f, 0.530250907f, 0.467996746f),
	Muz(5.40600061f, 5.55849028f, 11.1726112f,  0.531092405f, -0.468764454f, -0.529184759f, -0.467080653f),
	Muz(-5.11837435f, 5.53701448f, 11.2084322f,  0.530052781f, -0.467821926f, 0.530250728f, 0.467996597f),
	Muz(5.05631399f, 5.68680429f, 14.8491144f,  0.531669915f, -0.469320834f, -0.528558314f, -0.466574073f),
	Muz(-4.86183691f, 5.67719603f, 14.9019527f,  0.530217409f, -0.467974633f, 0.530078948f, 0.467852265f),
	Muz(4.71860647f, 5.83964348f, 18.5977535f,  0.531384647f, -0.469039649f, -0.528874218f, -0.466823697f),
	Muz(-4.47327518f, 5.83685017f, 18.5615826f,  0.531576157f, -0.469223171f, 0.52866745f, 0.466655523f),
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
		T.Id = "frigate";
		T.Offset = { 0.0f, -2.0f, 0.0f };
		T.BowTexture = "ShipBowWaveFoam";
		T.BowWidth = 1.8f;
		T.BowAhead = -0.03f;
		T.FoamSideOn = true;
		T.FoamSide = 0.25f;
		T.FoamSideBack = 0.0f;
		T.FoamCenterBack = 0.0f;
		T.ClassName = "ShipModel_Frigate";
		T.MeshNames.assign(std::begin(Frigate_Meshes), std::end(Frigate_Meshes));
		T.Muzzles.assign(std::begin(Frigate_Muzzles), std::end(Frigate_Muzzles));
		T.Camera.assign(std::begin(Frigate_Camera), std::end(Frigate_Camera));
		return T;
	}
}

const FShipType& ShipModel_Frigate::Type()
{
	static const FShipType T = Build();
	return T;
}
