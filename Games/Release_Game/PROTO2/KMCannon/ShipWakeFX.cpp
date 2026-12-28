#include "ShipWakeFX.h"
#include "ShipModel.h"
#include "ForestPearlEngine/FPSceneComponent.h"
#include "ForestPearlEngine/FPDecalComponent.h"
#include "ForestPearlEngine/FPOceanComponent.h"
#include "ForestPearlEngine/FPOceanMaterial.h"
#include "../AOcean.h"
#include "ForestPearlEngine/FPMaterialInterface.h"
#include "ForestPearlEngine/FPAssetManager.h"
#include "ForestPearlEngine/FPGameInstance.h"
#include "ForestPearlEngine/FPGameTimer.h"
#include "ForestPearlEngine/FPWorld.h"
#include "ForestPearlEngine/Utility/FPGameplayStatics.h"
#include "ForestPearlEngine/FTransform.h"
#include "ForestPearlEngine/Renderers/FPRenderingCommon.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <vector>

//보면서 조절할 값들
namespace
{
	const float WATER_LIFT = 0.03f;			//수면보다 이만큼 위 (같은 높이면 깜빡임). 뱃머리 판에만 씀 (고물 거품은 Decal 이라 필요 없음)

	const float SPEED_SMOOTH = 3.0f;		//속도 따라가는 빠르기 (1/초). 켜지고 꺼지는 게 부드러움
	const float TELEPORT = 20.0f;			//한 프레임에 이보다 많이 움직이면 순간이동 (속도 · 거품 무시)

	//뱃머리 판 (Decal) : 위치 · 방향 · 폭 · 길이는 BowWave 소켓에서 가져옴
	const float BOW_POWER = 0.8f;			//최대 투명도(Opacity)

	//고물 거품 조각 : 배가 FOAM_STEP 갈 때마다 가운데 1 + 양 옆 2 (양 옆 켜기 · 자리 = FShipType 의 FoamSideOn · FoamSide)
	const float FOAM_STEP = 1.5f;			//m
	const float FOAM_SIZE0 = 0.5f;			//처음 지름 = 배 폭 × 이 값
	const float FOAM_SIZE1 = 1.6f;			//끝 지름 = 배 폭 × 이 값
	const float FOAM_DRIFT = 0.6f;			//양 옆 조각이 바깥으로 퍼지는 속도 (m/s) → V자로 벌어짐
	const float FOAM_POWER = 0.6f;			//최대 밝기
	const float FOAM_LIFE = 5.0f;			//거품 조각 수명 (초) : 조각마다 ±20%
	const float FADE_IN = 0.1f;				//수명 앞 이 비율 동안 켜짐, 나머지 동안 사라짐
	const FPVector4 FOAM_COLOR(0.9f, 0.95f, 1.0f, 1.0f);	//Decal 색 (Lighting 을 받으므로 순백이 아니라 약간 푸른 흰색)

	//정지 상태 거품 : 배가 서 있어도 배 아래 수면 전면에서 거품이 조금씩 계속 생김 (고물 항적과는 따로)
	const float IDLE_RATE = 10.0f;			//초당 조각 수 (배 한 척, 완전 정지). 수명 FOAM_LIFE 동안 쌓이는 수 = 이 값 × FOAM_LIFE
	const float IDLE_POWER = 0.55f;			//정지 거품 세기 (고물 항적도 저속에서 이 값 이상으로 냄)
	const float IDLE_FADE_SPEED = 1.5f;		//이 속도(m/s)에 이르면 정지 거품이 0 (그 아래에서는 속도에 비례해 줄어듦)
	const float IDLE_AREA_LENGTH = 0.85f;	//선체 상자 길이 × 이 값 안에서 (선체 밖으로 많이 삐져나가지 않게)
	const float IDLE_AREA_WIDTH = 0.8f;		//선체 상자 폭 × 이 값 안에서
	const float IDLE_SIZE0 = 0.25f;			//처음 지름 = 배 폭 × 이 값
	const float IDLE_SIZE1 = 0.7f;			//끝 지름 = 배 폭 × 이 값
	const float IDLE_DRIFT = 0.2f;			//바깥으로 번지는 속도 (m/s)

	//Decal 투영 깊이 : Ocean 의 Gerstner Wave 변위 범위(± 이 값의 절반)를 충분히 포함해야 파도 표면이 Decal Volume 밖으로 벗어나지 않음
	const float FOAM_PROJECT_DEPTH = 8.0f;

	float Rand01() { return static_cast<float>(std::rand()) / RAND_MAX; }

	//Decal 로컬 X 축(= 텍스처 U 증가 방향)이 월드 수평 방향 Axis 를 향하게 하는 Roll(도)
	//Euler {90, 0, Roll} : Pitch 90 으로 투영 방향(로컬 Z)을 월드 -Y 로 눕히고, Roll 은 그 투영 축 둘레의 수평 회전
	//X 축은 수평면에서 Roll 에 따라 cos(Roll) · X0 + sin(Roll) · X90 으로 돌므로, 회전 규약을 가정하지 않고 엔진 함수로 두 기준 축을 구해 각도를 계산함
	float DecalRollForAxis(const FPVector3& Axis)
	{
		static const FPVector3 X0 = Rotate(FromEuler(FPVector3(90.0f, 0.0f, 0.0f)), FPVector3(1.0f, 0.0f, 0.0f));
		static const FPVector3 X90 = Rotate(FromEuler(FPVector3(90.0f, 0.0f, 90.0f)), FPVector3(1.0f, 0.0f, 0.0f));
		return std::atan2(Dot(Axis, X90), Dot(Axis, X0)) * (180.0f / 3.14159265f);
	}
}

void ShipWakeFX::Initialize()
{
	Root = new FPSceneComponent(this);
	SetRootComponent(Root);

	InitSternFoamPool();
	InitBowDecalPool();
}

//뱃머리 판 Decal Pool : BOW_MAX 개를 미리 만들어 비활성으로 둠 (배가 생기면 빌려 쓰고, 사라지면 반환)
//Material 은 텍스처마다 처음 쓸 때 GetBowMaterial 이 만듦. 고물 거품과 같은 Decal 설정(Ocean Stencil 에만 투영 · 자체 LifeTime 없음)
void ShipWakeFX::InitBowDecalPool()
{
	for (int i = 0; i < BOW_MAX; ++i)
	{
		FPDecalComponent* Decal = new FPDecalComponent(this);
		Decal->SetupAttachment(Root);
		Decal->SetStencilMask(OCEAN_STENCIL_MASK);
		Decal->SetDecalColor(FOAM_COLOR);
		Decal->SetLifeTime(-1.0f);
		Decal->SetActive(false);
		BowDecals[i] = Decal;
	}
}

int ShipWakeFX::AcquireBowDecal()
{
	for (int i = 0; i < BOW_MAX; ++i)
	{
		if (!bBowDecalUsed[i]) { bBowDecalUsed[i] = true; return i; }
	}
	return -1;
}

void ShipWakeFX::ReleaseBowDecal(Bow& B)
{
	if (B.DecalSlot < 0) return;
	BowDecals[B.DecalSlot]->SetActive(false);
	bBowDecalUsed[B.DecalSlot] = false;
	B.DecalSlot = -1;
}

//뱃머리 텍스처 하나당 Material 하나 : 고물 거품과 같은 Decal Material(ShipWake_FoamDecal_Material)을 만들어 BaseColor 텍스처만 뱃머리 것으로 바꿈
FPMaterialInterface* ShipWakeFX::GetBowMaterial(const std::string& Texture)
{
	auto It = BowMaterials.find(Texture);
	if (It != BowMaterials.end()) return It->second;

	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
	FPMaterialInterface* Material = AssetManager->MakeMaterial("ShipWake_FoamDecal_Material");
	std::string Asset = Texture + "_png";
	if (Material != nullptr && AssetManager->HasTextureData(Asset))
		Material->SetNamedTexture(FPShaderType::PS, "BaseColorTexture", Asset, Texture2D);
	else
		std::cout << "[ShipWakeFX] bow texture not loaded : " << Asset << std::endl;

	BowMaterials[Texture] = Material;
	return Material;
}

//고물 거품 Pool : Material 을 한 번 만들고 FPDecalComponent 를 FOAM_MAX 개 미리 만들어 둠 (거품이 날 때마다 만들고 지우지 않음)
//Component 는 생성자에서 FPDecalRenderProxyList 에 한 번 등록되며 소멸할 때 Actor 의 Component 생명주기에 따라 함께 해제됨
void ShipWakeFX::InitSternFoamPool()
{
	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
	FoamDecalMaterial = AssetManager->MakeMaterial("ShipWake_FoamDecal_Material");
	if (FoamDecalMaterial == nullptr) std::cout << "[ShipWakeFX] ShipWake_FoamDecal_Material 을 만들지 못함 : 고물 거품이 그려지지 않음" << std::endl;

	for (int i = 0; i < FOAM_MAX; ++i)
	{
		FPDecalComponent* Decal = new FPDecalComponent(this);
		Decal->SetupAttachment(Root);						//선박이 아니라 ShipWakeFX 에 붙임 (거품은 배를 따라가지 않음)
		Decal->SetMaterial(FoamDecalMaterial);
		Decal->SetStencilMask(OCEAN_STENCIL_MASK);		//Ocean 이 Stencil 을 기록한 Pixel(수면)에만 투영 : DecalRenderPass 의 Hardware Stencil Test
		Decal->SetDecalColor(FOAM_COLOR);
		Decal->SetLifeTime(-1.0f);							//수명은 ShipWakeFX 가 관리 : Decal 자체 LifeTime 으로 삭제되지 않게
		Decal->SetActive(false);
		Foams[i].Decal = Decal;
	}
}

void ShipWakeFX::BeginPlay()
{
	FindOcean();
}

//수면 높이 = 레벨의 AOcean 의 OceanComponent 가 가진 OceanMaterial 의 SurfaceLevel. OceanMaterial 이 없으면 bHasOcean = false 로 두고 Wake 를 새로 만들지 않음 (임의의 Y = 0 에 거품을 만들지 않음)
//OceanMaterial 이 BeginPlay 이후에 생기는 경우를 위해 Tick 에서 한 번 더 찾음
void ShipWakeFX::FindOcean()
{
	const FPOceanMaterial* Ocean = AOcean::FindOceanMaterial(GetWorld());
	bHasOcean = (Ocean != nullptr);
	if (bHasOcean) WaterY = Ocean->GetSurfaceReference().SurfaceLevel;
}

//모델은 주인의 BeginPlay 에서 만들어지므로 매 프레임 목록을 맞춤 : 새 모델은 넣고 사라진 모델은 뺌 (남은 모델의 속도 상태는 유지)
void ShipWakeFX::SyncBows()
{
	std::vector<ShipModel*> Models;
	ShipModel::GetAll(GetWorld(), Models);

	for (int i = 0; i < BowCount; )
	{
		if (std::find(Models.begin(), Models.end(), Bows[i].Model) == Models.end())
		{
			ReleaseBowDecal(Bows[i]);
			Bows[i] = Bows[--BowCount];
		}
		else ++i;
	}
	for (ShipModel* M : Models)
	{
		bool bHas = false;
		for (int i = 0; i < BowCount; ++i) if (Bows[i].Model == M) { bHas = true; break; }
		if (bHas || BowCount >= BOW_MAX) continue;
		Bows[BowCount] = Bow();
		Bows[BowCount].Model = M;
		Bows[BowCount].DecalSlot = AcquireBowDecal();
		++BowCount;
	}
}

void ShipWakeFX::Tick()
{
	float dt = GetWorld()->GetGameTimer()->DeltaTime();
	if (dt <= 0.0f) return;
	if (!bHasOcean) FindOcean();

	SyncBows();
	//OceanMaterial 이 없으면 새 Wake(뱃머리 판 · 고물 거품)를 만들지 않음. 이미 낸 고물 거품은 수명이 끝날 때까지 갱신함
	if (bHasOcean)
	{
		for (int i = 0; i < BowCount; ++i) UpdateBow(Bows[i], dt);
	}
	else
	{
		for (int i = 0; i < BOW_MAX; ++i) BowDecals[i]->SetActive(false);
	}
	UpdateSternFoams(dt);
	__super::Tick();
}

//고물 거품 하나 발생 : Pool 의 다음 칸을 (가득 찼으면 가장 오래된 칸을) 재사용
void ShipWakeFX::EmitSternFoam(const FPVector3& Position, const FPVector3& Drift, float Size0, float Size1, float Power)
{
	SternFoam& F = Foams[NextFoam];
	NextFoam = (NextFoam + 1) % FOAM_MAX;
	if (F.Decal == nullptr) return;

	F.Position = Position;
	F.Drift = Drift;
	F.Rotation = Rand01() * 360.0f;								//조각마다 돌려서 같은 무늬 반복 안 보이게
	F.Size0 = Size0 * (0.8f + 0.4f * Rand01());
	F.Size1 = Size1 * (0.8f + 0.4f * Rand01());
	F.Power = Power;
	F.Age = 0.0f;
	F.Life = FOAM_LIFE * (0.8f + 0.4f * Rand01());
	F.bActive = true;

	//Decal 의 로컬 +Z(투영 방향)가 월드 -Y(아래) 를 향하도록 Pitch 90 도, 로컬 Z 축(투영 축) 회전이 수평면 회전
	F.Decal->SetRelativeRotation({ 90.0f, 0.0f, F.Rotation });
	F.Decal->SetRelativeLocation(F.Position);
	F.Decal->SetDecalSize({ F.Size0, F.Size0, FOAM_PROJECT_DEPTH });
	F.Decal->SetOpacity(0.0f);									//첫 Update 에서 Fade 를 계산해 갱신
	F.Decal->SetActive(true);
}

//고물 거품 갱신 : 수명 · 위치 · 크기 · 투명도를 계산해 Decal 에 반영. 수명이 끝나면 Component 를 지우지 않고 Pool 에 반환만 함
void ShipWakeFX::UpdateSternFoams(float DeltaTime)
{
	for (SternFoam& F : Foams)
	{
		if (!F.bActive) continue;

		F.Age += DeltaTime;
		if (F.Age >= F.Life)
		{
			F.bActive = false;
			F.Decal->SetActive(false);
			continue;
		}

		//이미 낸 거품은 배를 따라가지 않고 월드 수평 방향으로만 퍼짐
		F.Position = F.Position + F.Drift * DeltaTime;

		float t = std::clamp(F.Age / F.Life, 0.0f, 1.0f);
		float Size = F.Size0 + (F.Size1 - F.Size0) * std::sqrt(t);								//처음에 빨리 퍼지고 점점 느리게
		float Fade = (t < FADE_IN) ? t / FADE_IN : 1.0f - (t - FADE_IN) / (1.0f - FADE_IN);	//잠깐 켜지고 천천히 사라짐

		F.Decal->SetRelativeLocation(F.Position);
		F.Decal->SetDecalSize({ Size, Size, FOAM_PROJECT_DEPTH });
		F.Decal->SetOpacity(F.Power * Fade);
	}
}

void ShipWakeFX::ResetSternFoams()
{
	for (Bow& B : Bows)
	{
		B.Speed = B.Travel = B.IdleAccum = 0.0f;
		B.bHasLast = false;
	}
	for (auto* Decal : BowDecals) if (Decal) Decal->SetActive(false);
	for (SternFoam& F : Foams)
	{
		F.bActive = false;
		F.Age = 0.0f;
		F.Life = 0.0f;
		if (F.Decal != nullptr) F.Decal->SetActive(false);
	}
	NextFoam = 0;
}

#if defined(_DEBUG)
void ShipWakeFX::ResetShipTravel(const ShipModel* Model)
{
	if (!Model) return;
	for (Bow& B : Bows)
	{
		if (B.Model != Model) continue;
		B.bHasLast = false;
		B.Speed = B.Travel = B.IdleAccum = 0.0f;
		return;
	}
}
#endif

void ShipWakeFX::UpdateBow(Bow& B, float dt)
{
	//뱃머리 판은 아래에서 그릴 때만 켬 (일찍 빠져나가는 경우 · 안 보이는 배 · 소켓이 없는 모델은 꺼진 채로 둠)
	FPDecalComponent* BowDecal = (B.DecalSlot >= 0) ? BowDecals[B.DecalSlot] : nullptr;
	if (BowDecal != nullptr) BowDecal->SetActive(false);

	FTransform T = B.Model->GetActorTransform();
	FPVector3 Pos(T.Location.x, WaterY + WATER_LIFT, T.Location.z);

	//속도 (수평) : 순간이동 · 첫 프레임은 무시
	float Moved = B.bHasLast ? (Pos - B.LastPos).Length() : 0.0f;
	if (Moved > TELEPORT) Moved = 0.0f;
	B.LastPos = Pos;
	B.bHasLast = true;
	float Now = (dt > 0.0f) ? Moved / dt : 0.0f;
	B.Speed += (Now - B.Speed) * (std::min)(1.0f, SPEED_SMOOTH * dt);
	const float Ratio = B.Speed / (std::max)(0.01f, B.Model->GetType().SailSpeed);
	const float Power = (std::min)(Ratio, 1.0f) + std::clamp((Ratio - 1.0f) * 0.32f, 0.0f, 0.35f);

	bool bShow = B.Model->IsShown() && Power > 0.01f;
	if (!B.Model->IsShown()) { B.Travel = 0; B.IdleAccum = 0; return; }

	//메쉬 축 (수평) : 모델 로컬 +Z · +X 를 월드로 옮긴 방향. 선체 경계 상자(메쉬 기준)를 월드로 옮길 때만 씀. 롤 · 피치는 버림
	//※ 배가 가는 앞 방향이 아님 : 모델은 배 기준으로 돌아서 붙고(Ship 은 180°) 뱃머리는 메쉬 -Z 쪽이라 이 방향은 오히려 고물 쪽임. 앞 방향은 아래 BowWave 소켓에서 구함
	FPVector3 MeshZ = Rotate(T.QuaternionRotation, FPVector3(0.0f, 0.0f, 1.0f));
	MeshZ.y = 0.0f;
	float Len = MeshZ.Length();
	if (Len < 1e-4f) return;
	MeshZ = MeshZ * (1.0f / Len);
	FPVector3 MeshX(MeshZ.z, 0.0f, -MeshZ.x);

	//배 크기 (월드) : 메쉬 상자 × 모델 크기
	const FPBoxSphereBounds& Hull = B.Model->GetHitBox();	//Setup 에서 GetHullBounds 로 한 번 채워 둔 값을 씀 (매 프레임 메쉬 상자를 다시 합치지 않게)
	float Length = Hull.BoxExtent.z * 2.0f * T.Scale.z;
	float Width = Hull.BoxExtent.x * 2.0f * T.Scale.x;
	FPVector3 Center = Pos + MeshZ * (Hull.Origin.z * T.Scale.z) + MeshX * (Hull.Origin.x * T.Scale.x);
	Center.y = WaterY;		//거품 높이는 기준 수면. 실제 수면 위치는 Decal 이 Scene Depth 에서 복원하므로 WATER_LIFT 를 더하지 않음

	//정지 상태 거품 : 배 아래(선체가 차지한 수면) 전면에 걸쳐 조금씩 계속 생김. 방향과 무관하므로 소켓이 없어도 나옴
	//속도가 IDLE_FADE_SPEED 에 가까워질수록 줄어들고, 그때부터는 고물 항적이 대신함
	const float IdleWeight = 1.0f - std::clamp(B.Speed / IDLE_FADE_SPEED, 0.0f, 1.0f);
	B.IdleAccum += IDLE_RATE * IdleWeight * dt;
	while (B.IdleAccum >= 1.0f)
	{
		B.IdleAccum -= 1.0f;
		EmitHullFoam(Center, MeshZ, MeshX, Length, Width);
	}

	//뱃머리 자리 · 방향 : 선체 StaticMesh 의 "BowWave" 소켓 (월드 Transform) 만 씀
	//  위치 = 판의 앞 끝(뾰족한 끝), 회전의 로컬 +Z = 뱃머리가 향하는 수평 방향, 스케일 X · Z = 판의 폭 · 길이(m)
	//  소켓이 없으면 뱃머리 판 · 고물 항적은 내지 않음 (선체 크기로 짐작해 엉뚱한 쪽에 내지 않기 위해)
	FTransform BowSocket;
	if (!B.Model->GetBowWaveSocket(BowSocket)) return;
	FPVector3 Fwd = Rotate(BowSocket.QuaternionRotation, FPVector3(0.0f, 0.0f, 1.0f));
	Fwd.y = 0.0f;
	float FwdLen = Fwd.Length();
	if (FwdLen < 1e-4f) return;
	Fwd = Fwd * (1.0f / FwdLen);
	FPVector3 Right(Fwd.z, 0.0f, -Fwd.x);
	FPVector3 BowTip(BowSocket.Location.x, Pos.y, BowSocket.Location.z);	//높이는 수면 기준 그대로
	FPVector3 Stern = Center - Fwd * (Length * 0.5f);

	//뱃머리 판 (Decal) : 텍스처는 앞 끝이 왼쪽(U = BowTipU)이고 오른쪽(U = 1)으로 갈수록 뒤로 퍼지는 V자
	//  → Decal 로컬 X(U 증가 방향)는 고물 쪽(-Fwd) 이어야 앞 끝이 소켓에 오고 팔이 선체 옆을 따라 뒤로 흐름
	//  Decal 의 Y 위치는 기준 수면. 실제 수면(Gerstner Wave) 위치는 Decal 이 Scene Depth 에서 복원하고, Ocean Stencil 이 기록된 Pixel 에만 나타남
	if (bShow && BowDecal != nullptr && BowSocket.Scale.x > 0.01f && BowSocket.Scale.z > 0.01f)
	{
		const FShipType& BowType = B.Model->GetCurrentType();
		const float PlaneWidth = BowSocket.Scale.x;
		const float PlaneLength = BowSocket.Scale.z;
		const FPVector3 TextureAxis = Fwd * -1.0f;
		const FPVector3 PlaneCenter = BowTip + TextureAxis * ((0.5f - BowType.BowTipU) * PlaneLength);	//U = BowTipU 인 자리가 BowTip

		if (B.DecalTexture != BowType.BowTexture)
		{
			BowDecal->SetMaterial(GetBowMaterial(BowType.BowTexture));
			B.DecalTexture = BowType.BowTexture;
		}
		BowDecal->SetRelativeRotation(FPVector3(90.0f, 0.0f, DecalRollForAxis(TextureAxis)));
		BowDecal->SetRelativeLocation(FPVector3(PlaneCenter.x, WaterY, PlaneCenter.z));
		BowDecal->SetDecalSize(FPVector3(PlaneLength, PlaneWidth, FOAM_PROJECT_DEPTH));
		BowDecal->SetOpacity(Power * BOW_POWER);
		BowDecal->SetActive(true);
	}

	//고물 거품 : 간 거리만큼 쌓다가 FOAM_STEP 마다 (정지 중에는 거리가 안 쌓임 : 위의 정지 거품이 대신함)
	//저속에서도 IDLE_POWER 이상의 세기로 내서 정지 거품과 끊김 없이 이어짐
	const FShipType& Type = B.Model->GetCurrentType();
	B.Travel += Moved;
	const float FoamPower = (std::max)(Power, IDLE_POWER);
	Stern.y = WaterY;
	while (B.Travel >= FOAM_STEP)
	{
		B.Travel -= FOAM_STEP;
		float P = FoamPower * FOAM_POWER;
		EmitSternFoam(Stern - Fwd * (Length * Type.FoamCenterBack), FPVector3(0.0f, 0.0f, 0.0f), Width * FOAM_SIZE0, Width * FOAM_SIZE1, P);	//가운데 조각
		if (Type.FoamSideOn)
		{
			FPVector3 Side = Stern - Fwd * (Length * Type.FoamSideBack);	//양 옆 조각 앞뒤 자리
			EmitSternFoam(Side + Right * (Width * Type.FoamSide), Right * FOAM_DRIFT, Width * FOAM_SIZE0, Width * FOAM_SIZE1, P);
			EmitSternFoam(Side - Right * (Width * Type.FoamSide), Right * -FOAM_DRIFT, Width * FOAM_SIZE0, Width * FOAM_SIZE1, P);
		}
	}
}

//정지 거품 하나 : 선체가 차지한 수면(길이 × 폭 타원 안) 아무 데나. 배 아래 전면에 고르게 퍼지도록 타원 안에서 면적 균등으로 뽑음
//AxisZ · AxisX = 메쉬 +Z · +X 의 월드 방향 (선체 상자가 메쉬 기준이라 이 축으로 펼침), Center = 선체 상자 중심
void ShipWakeFX::EmitHullFoam(const FPVector3& Center, const FPVector3& AxisZ, const FPVector3& AxisX, float Length, float Width)
{
	const float Angle = Rand01() * 6.28318531f;
	const float Radius = std::sqrt(Rand01());	//sqrt : 원 안에서 면적이 고르게
	const FPVector3 Offset = AxisZ * (std::cos(Angle) * Radius * Length * 0.5f * IDLE_AREA_LENGTH)
		+ AxisX * (std::sin(Angle) * Radius * Width * 0.5f * IDLE_AREA_WIDTH);

	//바깥으로 아주 조금씩 번져 나감 (배 밑에서 새어 나오는 느낌)
	float OffsetLen = Offset.Length();
	FPVector3 Drift = (OffsetLen > 1e-4f) ? Offset * (IDLE_DRIFT / OffsetLen) : FPVector3(0.0f, 0.0f, 0.0f);

	EmitSternFoam(Center + Offset, Drift, Width * IDLE_SIZE0, Width * IDLE_SIZE1, IDLE_POWER * FOAM_POWER);
}
