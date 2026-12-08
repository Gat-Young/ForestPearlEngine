#include "EnemyAI.h"
#include "EnemyShip.h"
#include "ShipModel.h"
#include "ForestPearlEngine/Utility/FPGameplayStatics.h"
#include "ForestPearlEngine/FTransform.h"
#include <cstdlib>
#include <vector>

namespace
{
	const float FIRE_INTERVAL = 10.0f;		//사격 간격 (초)
}

EnemyAI::EnemyAI(EnemyShip* InOwner) : Owner(InOwner)
{
	Restart();
}

void EnemyAI::Restart()
{
	FireTimer = 1.0f + FIRE_INTERVAL * (rand() / (float)RAND_MAX);	//적 배끼리 첫 발 엇갈리게
}

void EnemyAI::Tick(float dTime)
{
	FireTimer -= dTime;
	if (FireTimer > 0) return;
	FireTimer += FIRE_INTERVAL;

	if (Target == nullptr) Target = FindTarget();	//플레이어 = Ship 액터 (어떤 배 모델이든)
	if (Target == nullptr) return;

	ShipModel* Model = Owner->GetModel();	//모델이 아직 안 붙음 (레벨에 짝 모델 없음) → 안 쏨
	if (Model == nullptr) return;
	Model->FireAt(Target->GetActorTransform().Location, false);	//0 문 = 그쪽에 포 없음 → 넘어감
}

FPActor* EnemyAI::FindTarget() const
{
	return FPGameplayStatics::GetActorOfClass(Owner->GetWorld(), "Ship");
}