#include "EnemyAI.h"
#include "EnemyShip.h"
#include "ShipModel.h"
#include "ForestPearlEngine/Utility/FPGameplayStatics.h"
#include "ForestPearlEngine/FTransform.h"
#include <cstdlib>
#include <vector>

namespace
{
	const float FIRE_INTERVAL = 10.0f;		//사격 간격 (초) : 예고 시작 사이 간격
	const float CHARGE_TIME = 2.0f;			//발포 예고 : 쏠 포 자리가 이만큼 서서히 빨개진 뒤 발사
}

EnemyAI::EnemyAI(EnemyShip* InOwner) : Owner(InOwner)
{
	Restart();
}

void EnemyAI::Restart()
{
	FireTimer = 1.0f + FIRE_INTERVAL * (rand() / (float)RAND_MAX);	//적 배끼리 첫 발 엇갈리게
	ChargeTime = -1;
}

void EnemyAI::Tick(float dTime)
{
	FireTimer -= dTime;
	if (FireTimer <= 0 && ChargeTime < 0)
	{
		FireTimer += FIRE_INTERVAL;
		ChargeTime = 0;					//예고 시작
	}
	if (ChargeTime < 0) return;

	if (Target == nullptr) Target = FindTarget();	//플레이어 = Ship 액터 (어떤 배 모델이든)
	ShipModel* Model = Owner->GetModel();	//모델이 아직 안 붙음 (레벨에 짝 모델 없음) → 안 쏨
	if (Target == nullptr || Model == nullptr) { ChargeTime = -1; return; }

	//예고 : 쏠 포 자리가 서서히 빨개짐 → 다 차면 발사 (목표는 쏘는 순간 위치)
	ChargeTime += dTime;
	FPVector3 Aim = Target->GetActorTransform().Location;
	if (ChargeTime < CHARGE_TIME)
	{
		if (Model->ChargeAt(Aim, ChargeTime / CHARGE_TIME) == 0) ChargeTime = -1;	//그쪽에 포 없음 → 이번엔 넘어감
		return;
	}
	ChargeTime = -1;
	Model->FireAt(Aim, false);
}

FPActor* EnemyAI::FindTarget() const
{
	return FPGameplayStatics::GetActorOfClass(Owner->GetWorld(), "Ship");
}