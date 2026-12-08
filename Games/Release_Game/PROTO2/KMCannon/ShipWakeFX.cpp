#include "ShipWakeFX.h"
#include "ShipModel.h"
#include "ForestPearlEngine/FPSceneComponent.h"
#include "ForestPearlEngine/FPStaticMeshComponent.h"
#include "ForestPearlEngine/FPMaterialInterface.h"
#include "ForestPearlEngine/FPAssetManager.h"
#include "ForestPearlEngine/FPGameInstance.h"
#include "ForestPearlEngine/FPGameTimer.h"
#include "ForestPearlEngine/FPWorld.h"
#include "ForestPearlEngine/FTransform.h"
#include "ForestPearlEngine/Utility/FPGameplayStatics.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <vector>

//보면서 조절할 값들
namespace
{
	const float WAKE_PI = 3.14159265f;
	const float WATER_LIFT = 0.03f;			//수면보다 이만큼 위 (같은 높이면 깜빡임)
	const FPVector3 FOAM_COLOR(0.9f, 0.95f, 1.0f);
	const float SPEED_FULL = 5.0f;			//이 속도(m/s) 이상 = 거품 최대 (항해 속도 5)
	const float SPEED_SMOOTH = 3.0f;		//속도 따라가는 빠르기 (1/초). 켜지고 꺼지는 게 부드러움
	const float TELEPORT = 20.0f;			//한 프레임에 이보다 많이 움직이면 순간이동 (속도 · 거품 무시)

	//뱃머리 판 : Plane_StaticMesh = 1 × 1, 텍스처 왼쪽(뾰족한 끝) = 판 로컬 −X
	const float BOW_TIP_YAW = -90.0f;		//판 요 = 배 요 + 이 값. 판이 거꾸로(뾰족한 끝이 뒤) 보이면 −90
	const float BOW_LENGTH = 1.1f;			//판 길이 = 배 길이 × 이 값
	const float BOW_POWER = 0.8f;			//최대 밝기

	//고물 거품 조각 : 배가 FOAM_STEP 갈 때마다 가운데 1 + 양 옆 2 (양 옆 켜기 · 자리 = Ships.json FoamSideOn · FoamSide)
	const float FOAM_STEP = 1.5f;			//m
	const float FOAM_LIFE = 5.0f;			//초
	const float FOAM_SIZE0 = 0.5f;			//처음 지름 = 배 폭 × 이 값
	const float FOAM_SIZE1 = 1.6f;			//끝 지름 = 배 폭 × 이 값
	const float FOAM_DRIFT = 0.6f;			//양 옆 조각이 바깥으로 퍼지는 속도 (m/s) → V자로 벌어짐
	const float FOAM_POWER = 0.6f;			//최대 밝기

	float Rand01() { return static_cast<float>(std::rand()) / RAND_MAX; }

	FPStaticMeshComponent* MakePlane(FPActor* Owner, FPSceneComponent* Parent, const char* MaterialName, FPMaterialInterface*& OutMaterial)
	{
		FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
		FPStaticMeshComponent* Plane = new FPStaticMeshComponent(Owner, "Plane_StaticMesh");
		Plane->SetupAttachment(Parent);
		OutMaterial = AssetManager->MakeMaterial(MaterialName);	//판마다 하나 (세기가 다름)
		Plane->SetMaterial(OutMaterial);
		Plane->SetCastShadow(false);
		Plane->SetActive(false);
		return Plane;
	}

	void SetPower(FPMaterialInterface* M, float Power)
	{
		M->SetParameter(FPShaderType::PS, "WakeSettings", "WakeColor", FPVector4(FOAM_COLOR.x, FOAM_COLOR.y, FOAM_COLOR.z, Power));
	}
}

void ShipWakeFX::Initialize()
{
	Root = new FPSceneComponent(this);
	SetRootComponent(Root);

	for (Bow& B : Bows) B.Plane = MakePlane(this, Root, "ShipWake_Bow_Material", B.Material);
	for (Foam& F : Foams) F.Plane = MakePlane(this, Root, "ShipWake_Foam_Material", F.Material);
}

void ShipWakeFX::BeginPlay()
{
	//레벨 JSON 의 위치와 상관없이 월드 원점에 둠 → 자식 상대 위치 = 월드 위치
	SetActorLocation({ 0.0f, 0.0f, 0.0f });
	SetActorRotation({ 0.0f, 0.0f, 0.0f });
	SetActorScale3D({ 1.0f, 1.0f, 1.0f });

	FPActor* Water = FPGameplayStatics::GetActorOfClass(GetWorld(), "AWater");
	WaterY = (Water != nullptr) ? Water->GetActorLocation().y : 0.0f;

	std::vector<FPActor*> Models;
	FPGameplayStatics::GetAllActorsOfClass(GetWorld(), "ShipModel", Models);
	BowCount = (std::min)((int)Models.size(), BOW_MAX);
	for (int i = 0; i < BowCount; ++i) Bows[i].Model = static_cast<ShipModel*>(Models[i]);
}

void ShipWakeFX::Tick()
{
	float dt = GetWorld()->GetGameTimer()->DeltaTime();
	for (int i = 0; i < BowCount; ++i) UpdateBow(Bows[i], dt);
	UpdateFoams(dt);
	__super::Tick();
}

void ShipWakeFX::UpdateBow(Bow& B, float dt)
{
	FTransform T = B.Model->GetActorTransform();
	FPVector3 Pos(T.Location.x, WaterY + WATER_LIFT, T.Location.z);

	//속도 (수평) : 순간이동 · 첫 프레임은 무시
	float Moved = B.bHasLast ? (Pos - B.LastPos).Length() : 0.0f;
	if (Moved > TELEPORT) Moved = 0.0f;
	B.LastPos = Pos;
	B.bHasLast = true;
	float Now = (dt > 0.0f) ? Moved / dt : 0.0f;
	B.Speed += (Now - B.Speed) * (std::min)(1.0f, SPEED_SMOOTH * dt);
	float Power = std::clamp(B.Speed / SPEED_FULL, 0.0f, 1.0f);

	bool bShow = B.Model->IsShown() && Power > 0.01f;
	B.Plane->SetActive(bShow);
	if (!B.Model->IsShown()) { B.Travel = 0; return; }

	//배 앞 · 오른쪽 (수평) : 모델 앞 = 로컬 +Z. 롤 · 피치는 버림
	FPVector3 Fwd = Rotate(T.QuaternionRotation, FPVector3(0.0f, 0.0f, 1.0f));
	Fwd.y = 0.0f;
	float Len = Fwd.Length();
	if (Len < 1e-4f) return;
	Fwd = Fwd * (1.0f / Len);
	FPVector3 Right(Fwd.z, 0.0f, -Fwd.x);
	float YawDeg = std::atan2(Fwd.x, Fwd.z) * 180.0f / WAKE_PI;

	//배 크기 (월드) : 메쉬 상자 × 모델 크기
	FPBoxSphereBounds Hull = B.Model->GetHullBounds();
	float Length = Hull.BoxExtent.z * 2.0f * T.Scale.z;
	float Width = Hull.BoxExtent.x * 2.0f * T.Scale.x;
	FPVector3 Center = Pos + Fwd * (Hull.Origin.z * T.Scale.z) + Right * (Hull.Origin.x * T.Scale.x);
	FPVector3 BowTip = Center + Fwd * (Length * (0.5f + B.Model->GetCurrentType().BowAhead));
	FPVector3 Stern = Center - Fwd * (Length * 0.5f);

	//뱃머리 판 : 뾰족한 끝 = BowTip, 뒤로 BOW_LENGTH × 배 길이
	if (bShow)
	{
		float PlaneLength = Length * BOW_LENGTH;
		B.Plane->SetRelativeLocation(BowTip - Fwd * (PlaneLength * 0.5f));
		B.Plane->SetRelativeRotation({ 0.0f, YawDeg + BOW_TIP_YAW, 0.0f });
		B.Plane->SetRelativeScale3D({ PlaneLength, 1.0f, Width * B.Model->GetCurrentType().BowWidth });
		SetPower(B.Material, Power * BOW_POWER);

		//텍스처 : 배 종류마다 Ships.json "BowTexture". 바뀔 때만 다시 붙임
		const std::string& Texture = B.Model->GetCurrentType().BowTexture;
		if (Texture != B.Texture)
		{
			B.Texture = Texture;
			std::string Asset = Texture + "_png";
			FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
			if (AssetManager->HasTextureData(Asset))
				B.Material->SetNamedTexture(FPShaderType::PS, "TexDiff", Asset, Texture2D);
			else
				std::cout << "[ShipWakeFX] bow texture not loaded : " << Asset << std::endl;
		}
	}

	//고물 거품 : 간 거리만큼 쌓다가 FOAM_STEP 마다
	B.Travel += Moved;
	if (Power <= 0.05f) { B.Travel = 0; return; }
	while (B.Travel >= FOAM_STEP)
	{
		B.Travel -= FOAM_STEP;
		float P = Power * FOAM_POWER;
		const FShipType& Type = B.Model->GetCurrentType();
		Emit(Stern - Fwd * (Length * Type.FoamCenterBack), { 0, 0, 0 }, Width * FOAM_SIZE0, Width * FOAM_SIZE1, P);	//가운데 조각
		if (Type.FoamSideOn)
		{
			FPVector3 Side = Stern - Fwd * (Length * Type.FoamSideBack);	//양 옆 조각 앞뒤 자리
			Emit(Side + Right * (Width * Type.FoamSide), Right * FOAM_DRIFT, Width * FOAM_SIZE0, Width * FOAM_SIZE1, P);
			Emit(Side - Right * (Width * Type.FoamSide), Right * -FOAM_DRIFT, Width * FOAM_SIZE0, Width * FOAM_SIZE1, P);
		}
	}
}

void ShipWakeFX::Emit(const FPVector3& Pos, const FPVector3& Drift, float Size0, float Size1, float Power)
{
	Foam& F = Foams[NextFoam];
	NextFoam = (NextFoam + 1) % FOAM_MAX;

	F.Pos = Pos;
	F.Drift = Drift;
	F.Yaw = Rand01() * 360.0f;					//조각마다 돌려서 같은 무늬 반복 안 보이게
	F.Size0 = Size0 * (0.8f + 0.4f * Rand01());
	F.Size1 = Size1 * (0.8f + 0.4f * Rand01());
	F.Power = Power;
	F.Age = 0;
	F.Life = FOAM_LIFE * (0.8f + 0.4f * Rand01());
	F.Plane->SetActive(true);
}

void ShipWakeFX::UpdateFoams(float dt)
{
	for (Foam& F : Foams)
	{
		if (F.Life <= 0) continue;
		F.Age += dt;
		if (F.Age >= F.Life)
		{
			F.Life = 0;
			F.Plane->SetActive(false);
			continue;
		}

		float t = F.Age / F.Life;
		F.Pos = F.Pos + F.Drift * dt;
		float Size = F.Size0 + (F.Size1 - F.Size0) * std::sqrt(t);	//처음에 빨리 퍼지고 점점 느리게
		float Fade = (t < 0.1f) ? t / 0.1f : 1.0f - (t - 0.1f) / 0.9f;	//잠깐 켜지고 천천히 사라짐

		F.Plane->SetRelativeLocation(F.Pos);
		F.Plane->SetRelativeRotation({ 0.0f, F.Yaw, 0.0f });
		F.Plane->SetRelativeScale3D({ Size, 1.0f, Size });
		SetPower(F.Material, F.Power * Fade);
	}
}