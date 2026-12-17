#include "EnemyShip.h"
#include "EnemyFormationMove.h"
#include "EnemySteerMove.h"
#include "ShipModel.h"
#include "ForestPearlEngine/FPSceneComponent.h"
#include "ForestPearlEngine/FPGameTimer.h"
#include "ForestPearlEngine/FPWorld.h"
#include "ForestPearlEngine/Utility/FPGameplayStatics.h"
#include <algorithm>
#include <cmath>

namespace
{
	const int SCARE_HITS = 4;			//이 횟수 이상 맞히면 (Space 한 번 = 포탄 여러 개여도 1번)
	const float SCARE_WINDOW = 1.5f;	//이 시간 (초) 안에 → 빠르게 도망 (속도 · 시간 = EnemySteerMove.cpp SCARE_*)
	const float SAME_VOLLEY_GAP = 0.1f;	//직전 포탄과 이 시간 (초) 안에 맞으면 같은 사격 (순차 발사 간격 0.05 보다 길고, 연타 간격 ~0.19 보다 짧게)

	//앞 = (sin, cos) 이므로 배 기준 +x → (cos, -sin), +z → (sin, cos)
	FPVector3 TurnByYaw(const FPVector3& V, float YawDeg)
	{
		float r = YawDeg * PI / 180.0f, c = cosf(r), s = sinf(r);
		return { V.x * c + V.z * s, V.y, -V.x * s + V.z * c };
	}
}

EnemyShip::EnemyShip() = default;
EnemyShip::~EnemyShip() = default;

void EnemyShip::Initialize()
{
	Root = new FPSceneComponent(this);
	SetRootComponent(Root);
	AI = std::make_unique<EnemyAI>(this);
	Moves[(int)EEnemyMove::Formation] = std::make_unique<EnemyFormationMove>();
	Moves[(int)EEnemyMove::Steer] = std::make_unique<EnemySteerMove>();
}

void EnemyShip::BeginPlay()
{
	Buoyancy.BindOcean();
	InitSlot();
}

//자리 = 지금 몸통 위치를 플레이어 배 기준으로 (플레이어가 돌아 있으면 되돌려 놓음)
void EnemyShip::InitSlot()
{
	Leader = FPGameplayStatics::GetActorOfClass(GetWorld(), "Ship");
	Slot = GetActorLocation();
	if (Leader != nullptr)
		Slot = TurnByYaw(Slot - Leader->GetActorLocation(), -Leader->GetActorRotation().y);
	Slot.y = 0;

	Others.clear();
	std::vector<FPActor*> All;
	FPGameplayStatics::GetAllActorsOfClass(GetWorld(), "EnemyShip", All);
	for (FPActor* a : All) if (a != this) Others.push_back(static_cast<EnemyShip*>(a));

	GetMove().Start(*this, true);
}

//레벨에선 몸통은 (0,0,0), 자리는 모델 위치에 적혀 있음 → 몸통을 모델 자리로 옮겨서
//  모델이 몸통 가운데에 붙게 함 (안 그러면 몸통이 돌 때 모델이 멀리서 크게 휘둘림)
void EnemyShip::SetModel(ShipModel* M)
{
	Model = M;
	if (M == nullptr) return;
	FPVector3 P = M->GetActorLocation();	//아직 안 붙음 = 레벨 월드 위치
	SetActorLocation({ P.x, GetActorLocation().y, P.z });
	InitSlot();
}

float EnemyShip::LeaderYaw() const
{
	return (Leader != nullptr) ? Leader->GetActorRotation().y : 0.0f;
}

void EnemyShip::SetMoveMode(EEnemyMove M)
{
	if (M == MoveMode || M == EEnemyMove::COUNT) return;
	MoveMode = M;
	GetMove().Start(*this, !bShown);	//보이는 중이면 지금 자리에서 이어서 (진형 고정은 언제나 바로 자리로)
}

void EnemyShip::Tick()
{
	float dt = GetWorld()->GetGameTimer()->DeltaTime();
	Clock += dt;
	if (!bMoveStopped) GetMove().Tick(*this, dt);
	Buoyancy.UpdatePose(Model, *Root, 0.0f, 0.0f);
	if (Model != nullptr) Model->ApplyHitRock();	//근처 착수 파도 흔들림 (부력 뒤에 모양으로만)

	if (bAIActive) AI->Tick(dt);
	__super::Tick();
}

void EnemyShip::SetShown(bool bShow)
{
	bShown = bShow;
	if (Model != nullptr) Model->SetShown(bShow);
}

void EnemyShip::SetSailingLocation(const FPVector3& Position)
{
	SetActorLocation({ Position.x, GetActorLocation().y, Position.z });
}

void EnemyShip::SetAIActive(bool bActive)
{
	if (bActive && !bAIActive) AI->Restart();	//켜질 때마다 첫 발 엇갈리게
	bAIActive = bActive;
}

void EnemyShip::BeginEntry(float Duration)
{
	GetMove().BeginEntry(*this, Duration);
}

void EnemyShip::OnHit()
{
	bool bSameVolley = Clock - LastHitClock < SAME_VOLLEY_GAP;
	LastHitClock = Clock;
	if (bSameVolley) return;	//같은 사격의 포탄들 = 1번만
	HitTimes.erase(std::remove_if(HitTimes.begin(), HitTimes.end(), [this](float t) { return Clock - t > SCARE_WINDOW; }), HitTimes.end());
	HitTimes.push_back(Clock);
	if ((int)HitTimes.size() < SCARE_HITS) return;
	HitTimes.clear();
	GetMove().Scare(*this);
}

void EnemyShip::EndEntry(bool bSnap)
{
	GetMove().EndEntry(*this, bSnap);
}