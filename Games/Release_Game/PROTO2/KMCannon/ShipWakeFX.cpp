#include "ShipWakeFX.h"
#include "ShipModel.h"
#include "ForestPearlEngine/FPSceneComponent.h"
#include "ForestPearlEngine/FPDecalComponent.h"
#include "ForestPearlEngine/FPOceanComponent.h"
#include "../AOcean.h"
#include "ForestPearlEngine/FPMaterialInterface.h"
#include "ForestPearlEngine/FPAssetManager.h"
#include "ShipWakeEffectSystem.h"
#include "ForestPearlEngine/FPEffectSystemManager.h"
#include "ForestPearlEngine/FPGameInstance.h"
#include "ForestPearlEngine/FPGameTimer.h"
#include "ForestPearlEngine/FPWorld.h"
#include "ForestPearlEngine/FTransform.h"
#include "ForestPearlEngine/Utility/FPGameplayStatics.h"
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
	const float SPEED_FULL = 5.0f;			//이 속도(m/s) 이상 = 거품 최대 (항해 속도 5)
	const float SPEED_SMOOTH = 3.0f;		//속도 따라가는 빠르기 (1/초). 켜지고 꺼지는 게 부드러움
	const float TELEPORT = 20.0f;			//한 프레임에 이보다 많이 움직이면 순간이동 (속도 · 거품 무시)

	//뱃머리 판 (텍스처 방향 = ShipWakeEffectSystem 의 BOW_AXIS_SIGN)
	const float BOW_LENGTH = 1.1f;			//판 길이 = 배 길이 × 이 값
	const float BOW_POWER = 0.8f;			//최대 밝기

	//고물 거품 조각 : 배가 FOAM_STEP 갈 때마다 가운데 1 + 양 옆 2 (양 옆 켜기 · 자리 = FShipType 의 FoamSideOn · FoamSide)
	const float FOAM_STEP = 1.5f;			//m
	const float FOAM_SIZE0 = 0.5f;			//처음 지름 = 배 폭 × 이 값
	const float FOAM_SIZE1 = 1.6f;			//끝 지름 = 배 폭 × 이 값
	const float FOAM_DRIFT = 0.6f;			//양 옆 조각이 바깥으로 퍼지는 속도 (m/s) → V자로 벌어짐
	const float FOAM_POWER = 0.6f;			//최대 밝기
	const float FOAM_LIFE = 5.0f;			//거품 조각 수명 (초) : 조각마다 ±20%
	const float FADE_IN = 0.1f;				//수명 앞 이 비율 동안 켜짐, 나머지 동안 사라짐
	const FPVector4 FOAM_COLOR(0.9f, 0.95f, 1.0f, 1.0f);	//Decal 색 (Lighting 을 받으므로 순백이 아니라 약간 푸른 흰색)

	//정지 상태에서도 조금씩 나오는 거품 : 배가 서 있어도 물이 배에 부딪혀 아주 약한 거품이 계속 생김
	const float IDLE_POWER = 0.25f;			//속도가 0 일 때의 거품 세기 (움직이면 속도에 따른 세기와 비교해 큰 쪽)
	const float IDLE_TRAVEL_SPEED = 0.5f;	//정지 상태에서 거품 간격을 채우는 가상 속도 (m/s) : FOAM_STEP / 이 값 = 한 세트가 나오는 간격 (초)

	//Decal 투영 깊이 : Ocean 의 Gerstner Wave 변위 범위(± 이 값의 절반)를 충분히 포함해야 파도 표면이 Decal Volume 밖으로 벗어나지 않음
	const float FOAM_PROJECT_DEPTH = 8.0f;

	float Rand01() { return static_cast<float>(std::rand()) / RAND_MAX; }
	//물거품 그리기 담당 EffectSystem (Component/Material 생성 없음)
	ShipWakeEffectSystem* GetEffect()
	{
		return static_cast<FPEffectSystemManager*>(FPGameInstance::Get().GetEffectSystemManager())->GetOrCreate<ShipWakeEffectSystem>();
	}
}

void ShipWakeFX::Initialize()
{
	Root = new FPSceneComponent(this);
	SetRootComponent(Root);

	InitSternFoamPool();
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

//수면 높이 = 레벨의 AOcean 의 FPOceanComponent 월드 위치 Y. AOcean 이 없으면 bHasOcean = false 로 두고 Wake 를 새로 만들지 않음 (임의의 Y = 0 에 거품을 만들지 않음)
//AOcean 이 BeginPlay 이후에 생기는 경우를 위해 Tick 에서 한 번 더 찾음
void ShipWakeFX::FindOcean()
{
	AOcean* Ocean = static_cast<AOcean*>(FPGameplayStatics::GetActorOfClass(GetWorld(), "AOcean"));
	FPOceanComponent* OceanComponent = (Ocean != nullptr) ? Ocean->GetOceanComponent() : nullptr;
	bHasOcean = (OceanComponent != nullptr);
	if (bHasOcean) WaterY = OceanComponent->GetComponentLocation().y;
}

//모델은 주인의 BeginPlay 에서 만들어지므로 매 프레임 목록을 맞춤 : 새 모델은 넣고 사라진 모델은 뺌 (남은 모델의 속도 상태는 유지)
void ShipWakeFX::SyncBows()
{
	std::vector<ShipModel*> Models;
	ShipModel::GetAll(GetWorld(), Models);

	for (int i = 0; i < BowCount; )
	{
		if (std::find(Models.begin(), Models.end(), Bows[i].Model) == Models.end()) Bows[i] = Bows[--BowCount];
		else ++i;
	}
	for (ShipModel* M : Models)
	{
		bool bHas = false;
		for (int i = 0; i < BowCount; ++i) if (Bows[i].Model == M) { bHas = true; break; }
		if (bHas || BowCount >= BOW_MAX) continue;
		Bows[BowCount] = Bow();
		Bows[BowCount].Model = M;
		++BowCount;
	}
}

void ShipWakeFX::Tick()
{
	float dt = GetWorld()->GetGameTimer()->DeltaTime();
	if (!bHasOcean) FindOcean();

	SyncBows();
	GetEffect()->ClearBows();
	//AOcean 이 없으면 새 Wake(뱃머리 판 · 고물 거품)를 만들지 않음. 이미 낸 고물 거품은 수명이 끝날 때까지 갱신함
	if (bHasOcean)
	{
		for (int i = 0; i < BowCount; ++i) UpdateBow(Bows[i], dt);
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
	for (SternFoam& F : Foams)
	{
		F.bActive = false;
		F.Age = 0.0f;
		F.Life = 0.0f;
		if (F.Decal != nullptr) F.Decal->SetActive(false);
	}
	NextFoam = 0;
}

void ShipWakeFX::UpdateBow(Bow& B, float dt)
{
	ShipWakeEffectSystem* Effect = GetEffect();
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
	if (!B.Model->IsShown()) { B.Travel = 0; return; }

	//모델 축 (수평) : 모델 로컬 +Z · 오른쪽. 메쉬 경계 상자(모델 기준)를 월드로 옮길 때만 씀. 롤 · 피치는 버림
	FPVector3 ModelFwd = Rotate(T.QuaternionRotation, FPVector3(0.0f, 0.0f, 1.0f));
	ModelFwd.y = 0.0f;
	float Len = ModelFwd.Length();
	if (Len < 1e-4f) return;
	ModelFwd = ModelFwd * (1.0f / Len);
	FPVector3 ModelRight(ModelFwd.z, 0.0f, -ModelFwd.x);

	//배 크기 (월드) : 메쉬 상자 × 모델 크기
	FPBoxSphereBounds Hull = B.Model->GetHullBounds();
	float Length = Hull.BoxExtent.z * 2.0f * T.Scale.z;
	float Width = Hull.BoxExtent.x * 2.0f * T.Scale.x;
	FPVector3 Center = Pos + ModelFwd * (Hull.Origin.z * T.Scale.z) + ModelRight * (Hull.Origin.x * T.Scale.x);

	//뱃머리 자리 · 방향 : 선체 StaticMesh 의 "BowWave" 소켓 (월드 Transform). 위치 = 판의 뾰족한 끝, 회전의 로컬 +Z = 뱃머리가 향하는 수평 방향
	//소켓이 없는 모델은 예전처럼 메쉬 상자의 앞(+Z) 끝에서 BowAhead 만큼 떨어진 자리를 씀
	const FShipType& Type = B.Model->GetCurrentType();
	FPVector3 Fwd = ModelFwd;
	FPVector3 BowTip = Center + Fwd * (Length * (0.5f + Type.BowAhead));
	FTransform BowSocket;
	if (B.Model->GetBowWaveSocket(BowSocket))
	{
		FPVector3 SocketFwd = Rotate(BowSocket.QuaternionRotation, FPVector3(0.0f, 0.0f, 1.0f));
		SocketFwd.y = 0.0f;
		float SocketLen = SocketFwd.Length();
		if (SocketLen > 1e-4f)
		{
			Fwd = SocketFwd * (1.0f / SocketLen);
			BowTip = FPVector3(BowSocket.Location.x, Pos.y, BowSocket.Location.z);	//높이는 수면 기준 그대로
		}
	}
	FPVector3 Right(Fwd.z, 0.0f, -Fwd.x);
	FPVector3 Stern = Center - Fwd * (Length * 0.5f);

	//뱃머리 판 : 뾰족한 끝 = BowTip, 뒤로 BOW_LENGTH × 배 길이
	if (bShow)
	{
		float PlaneLength = Length * BOW_LENGTH;
		Effect->AddBow(BowTip - Fwd * (PlaneLength * 0.5f), Fwd, PlaneLength, Width * Type.BowWidth, Power * BOW_POWER, Type.BowTexture);
	}

	//고물 거품 : 간 거리만큼 쌓다가 FOAM_STEP 마다
	//정지 · 저속에서도 IDLE_TRAVEL_SPEED 만큼은 거리가 쌓이고 세기도 IDLE_POWER 이상이라, 서 있어도 조금씩 거품이 나옴
	B.Travel += Moved + IDLE_TRAVEL_SPEED * dt;
	const float FoamPower = (std::max)(Power, IDLE_POWER);

	//거품 높이는 기준 수면(WaterY). 실제 수면 위치는 Decal 이 Scene Depth 에서 복원하므로 WATER_LIFT 를 더하지 않음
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
