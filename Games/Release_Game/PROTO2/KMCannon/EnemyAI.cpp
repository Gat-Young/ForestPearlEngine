#include "EnemyAI.h"
#include "EnemyShip.h"
#include "ShipModel.h"
#include "KMSound.h"
#include "CannonBall.h"
#include "ForestPearlEngine/Utility/FPGameplayStatics.h"
#include "ForestPearlEngine/FTransform.h"
#include <cstdlib>
#include <vector>

namespace
{
	const float FIRE_INTERVAL = 5.0f;		//사격 간격 기준 (초) : 예고 시작 사이 간격
	const float FIRE_JITTER = 1.0f;			//간격 흔들기 (초) : 매번 FIRE_INTERVAL ± 이 값 사이에서 고름
	//사거리 : 플레이어 배가 이 수평 거리 (배 피벗끼리) 안일 때만 쏨. 플레이어와 같은 포탄 최대 사거리 (CannonBall.cpp AMMO 의 Speed 로 바꿈) × 이 비율
	const float FIRE_RANGE_SCALE = 1.0f;

	float Rand01() { return rand() / (float)RAND_MAX; }
	const float CHARGE_TIME = 2.0f;			//발포 예고 : 쏠 포 자리가 이만큼 서서히 빨개진 뒤 발사
}

EnemyAI::EnemyAI(EnemyShip* InOwner) : Owner(InOwner)
{
	Restart();
}

void EnemyAI::Restart()
{
	FireTimer = 1.0f + FIRE_INTERVAL * Rand01();	//적 배끼리 첫 발 엇갈리게
	ChargeTime = -1;
	Shots.clear();
}

void EnemyAI::Tick(float dTime)
{
	if (Target == nullptr) Target = FindTarget();	//플레이어 = Ship 액터 (어떤 배 모델이든)
	ShipModel* Model = Owner->GetModel();	//모델이 아직 안 붙음 (레벨에 짝 모델 없음) → 안 쏨
	if (Target == nullptr || Model == nullptr) { ChargeTime = -1; return; }

	FireTimer -= dTime;
	if (FireTimer <= 0 && ChargeTime < 0)
	{
		//사거리 밖 = 기다림 (타이머 0 에 멈춰 있다가 들어오는 순간 예고 시작)
		FPVector3 d = Target->GetActorTransform().Location - Model->GetActorTransform().Location;
		d.y = 0.0f;
		if (d.Length() > CannonBall::GetMaxRange() * FIRE_RANGE_SCALE) { FireTimer = 0; return; }

		FireTimer = FIRE_INTERVAL + FIRE_JITTER * (Rand01() * 2.0f - 1.0f);	//다음 사격까지 : 기준 ± 흔들기
		ChargeTime = 0;					//예고 시작
		Shots.clear();
	}
	if (ChargeTime < 0) return;

	//예고 첫 프레임 : 플레이어 쪽을 보는 포마다 지금 포신 방향으로 떨어질 자리를 정해 둠 (예고 동안 원이 그 자리에 고정)
	if (Shots.empty() && ChargeFire::Lock(*Model, Target->GetActorTransform().Location, Shots) == 0)
	{
		ChargeTime = -1;	//그쪽에 포 없음 → 이번엔 넘어감
		return;
	}

	//예고 : 쏠 포 자리가 서서히 빨개지고 원이 커짐 → 다 차면 정해 둔 자리로 발사
	ChargeTime += dTime;
	if (ChargeTime < CHARGE_TIME)
	{
		ChargeFire::Charge(*Model, Shots, ChargeTime / CHARGE_TIME);
		return;
	}
	ChargeTime = -1;
	if (ChargeFire::Fire(*Model, Shots) > 0)
		if (KMSound* Sound = static_cast<KMSound*>(FPGameplayStatics::GetActorOfClass(Owner->GetWorld(), "KMSound")))
			Sound->PlayEnemyFire(Model->GetActorTransform().Location);	//일제사격 한 번에 한 번, 쏜 배 자리에서
	Shots.clear();
}

FPActor* EnemyAI::FindTarget() const
{
	return FPGameplayStatics::GetActorOfClass(Owner->GetWorld(), "Ship");
}