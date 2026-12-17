#include "ShipWakeFX.h"
#include "ShipModel.h"
#include "ForestPearlEngine/FPSceneComponent.h"
#include "ShipWakeEffectSystem.h"
#include "ForestPearlEngine/FPEffectSystemManager.h"
#include "ForestPearlEngine/FPGameInstance.h"
#include "ForestPearlEngine/FPGameTimer.h"
#include "ForestPearlEngine/FPWorld.h"
#include "ForestPearlEngine/FTransform.h"
#include "ForestPearlEngine/Utility/FPGameplayStatics.h"
#include <algorithm>
#include <cmath>
#include <vector>

//보면서 조절할 값들
namespace
{
	const float WATER_LIFT = 0.03f;			//수면보다 이만큼 위 (같은 높이면 깜빡임)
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
}

void ShipWakeFX::BeginPlay()
{
	FPActor* Water = FPGameplayStatics::GetActorOfClass(GetWorld(), "AWater");
	WaterY = (Water != nullptr) ? Water->GetActorLocation().y : 0.0f;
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
	SyncBows();
	GetEffect()->ClearBows();
	for (int i = 0; i < BowCount; ++i) UpdateBow(Bows[i], dt);
	__super::Tick();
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
	B.Travel += Moved;
	if (Power <= 0.05f) { B.Travel = 0; return; }
	while (B.Travel >= FOAM_STEP)
	{
		B.Travel -= FOAM_STEP;
		float P = Power * FOAM_POWER;
		Effect->Emit(Stern - Fwd * (Length * Type.FoamCenterBack), FPVector3(0.0f, 0.0f, 0.0f), Width * FOAM_SIZE0, Width * FOAM_SIZE1, P);	//가운데 조각
		if (Type.FoamSideOn)
		{
			FPVector3 Side = Stern - Fwd * (Length * Type.FoamSideBack);	//양 옆 조각 앞뒤 자리
			Effect->Emit(Side + Right * (Width * Type.FoamSide), Right * FOAM_DRIFT, Width * FOAM_SIZE0, Width * FOAM_SIZE1, P);
			Effect->Emit(Side - Right * (Width * Type.FoamSide), Right * -FOAM_DRIFT, Width * FOAM_SIZE0, Width * FOAM_SIZE1, P);
		}
	}
}
