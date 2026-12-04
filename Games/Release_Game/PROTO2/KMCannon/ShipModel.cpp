#include "ShipModel.h"
#include "EnemyShip.h"
#include "../Ship.h"
#include "ForestPearlEngine/FPStaticMeshComponent.h"
#include "ForestPearlEngine/Utility/FPGameplayStatics.h"
#include "ForestPearlEngine/FTransform.h"
#include "ForestPearlEngine/FPSceneComponent.h"
#include <iostream>

void ShipModel::BeginPlay()
{
	FPActor* Owner = nullptr;

	//적 : 이름이 "EnemyShip01_" 처럼 어떤 EnemyShip 이름 + "_" 로 시작
	std::vector<FPActor*> Enemies;
	FPGameplayStatics::GetAllActorsOfClass(GetWorld(), "EnemyShip", Enemies);
	for (FPActor* e : Enemies)
	{
		if (GetName().rfind(e->GetName() + "_", 0) != 0) continue;
		Owner = e;
		MyTeam = ETeam::Enemy;
		static_cast<EnemyShip*>(e)->SetModel(this);
		break;
	}

	//플레이어 : 나머지는 Ship 에
	if (Owner == nullptr)
	{
		Owner = FPGameplayStatics::GetActorOfClass(GetWorld(), "Ship");
		if (Owner == nullptr) return;
		MyTeam = ETeam::Player;
		static_cast<Ship*>(Owner)->SetModel(this);
	}

	//레벨에 적은 월드 transform 을 유지한 채 붙임
	FTransform World = GetActorTransform();
	AttachToActor(Owner);
	SetActorLocation(World.Location);
	SetActorRotation(World.Rotation);
	BaseRotation = RootComponent->GetRelativeRotation();	//주인 기준 회전 (SetRoll 이 이 위에 롤만 더함)
	SetActorScale3D(World.Scale);

	//모델의 위치값으로 잘 들어옴
	// std::cout << "ShipModel : " << this->GetName() << ":" << this->GetActorLocation().x << this->GetActorLocation().y << this->GetActorLocation().z << "\n";
}

FPVector3 ShipModel::ToLocal(const FPVector3& WorldPoint)
{
	FTransform T = GetActorTransform();
	return Rotate(Conjugate(T.QuaternionRotation), WorldPoint - T.Location);
}

//엔진 오일러 = 롤(z) 먼저 → 피치 → 요 : z 에 더하면 모델 자신의 앞뒤 축으로 기욺
//※ SetActorRotation 은 월드 회전 → 배가 돌거나 움직이면 모델이 따로 놂. 주인 기준(Relative) 으로 넣어야 같이 감
void ShipModel::SetRoll(float Degrees)
{
	RootComponent->SetRelativeRotation({ BaseRotation.x, BaseRotation.y, BaseRotation.z + Degrees });
}

void ShipModel::SetShown(bool bShown)
{
	for (FPStaticMeshComponent* m : Meshes) m->SetActive(bShown);
}