#include "Cannon.h"
#include "ShipModel.h"
#include "../Ship.h"
#include <cfloat>
#include "ForestPearlEngine/FPStaticMeshComponent.h"

#include "ForestPearlEngine/Utility/FPGameplayStatics.h"

//★ 총구 = 레벨에 월드 좌표로 놓은 CannonSocket 액터 "<대포이름>_Muzzle"
//  BeginPlay 에서 대포 메쉬에 "월드 위치 그대로" 붙임 → 그 뒤로는 배 · 대포를 따라감
//  위치 · 회전은 Assets/Level/KM_Cannon.json 에서 맞춤 (다시 빌드 안 해도 됨, 소켓의 +Z 가 포구 밖을 보게)
static const char* MUZZLE_SUFFIX = "_Muzzle";

//Child 를 Parent 에 붙이되 지금 월드 위치 · 회전 · 크기 유지 (엔진 AttachToComponent 는 상대값 유지 = 부모 자리로 튐)
static void AttachKeepWorld(FPActor* Child, FPSceneComponent* Parent)
{
	FTransform World = Child->GetActorTransform();
	Child->AttachToComponent(Parent);
	Child->SetActorLocation(World.Location);	//SetWorld* → 부모 기준 상대값 다시 계산
	Child->SetActorRotation(World.Rotation);
	Child->SetActorScale3D(World.Scale);
}

void Cannon::Initialize()
{
	Mesh = new FPStaticMeshComponent(this, "Canon_1_StaticMesh");
	//Mesh->SetupAttachment(RootComponent); //루트에 자식
	SetRootComponent(Mesh); //내가 루트
}

void Cannon::BeginPlay()
{

	//총구 소켓을 먼저 붙임 : 레벨 JSON 의 대포 · 소켓 자리 관계 그대로 대포의 자식이 됨
	//→ 아래에서 대포를 배 위 어디로 옮기든 총구 · 이펙트가 같이 따라감 (소켓 좌표를 다시 맞출 필요 없음)
	std::vector<FPActor*> Sockets;
	FPGameplayStatics::GetAllActorsOfClass(GetWorld(), "CannonSocket", Sockets);
	for (FPActor* Socket : Sockets)
	{
		if (Socket->GetName() == GetName() + MUZZLE_SUFFIX)
		{
			Muzzle = Socket;
			AttachKeepWorld(Muzzle, Mesh);
			break;
		}
	}

	FPActor* ShipActor = FPGameplayStatics::GetActorOfClass(GetWorld(), "Ship");

	//배가 있으면 배에 붙임 (배 없는 프로젝트에서도 대포 · 총구 · 발사는 동작)
	if (ShipActor != nullptr)
	{
		AttachToActor(ShipActor);

		// 배를 기준으로 한 상대 위치·회전·크기
		Mesh->SetRelativeLocation({ 2.8f, 3.45f, -8.0f });
		Mesh->SetRelativeRotation({ 0.0f, 0.0f, 0.0f });
		Mesh->SetRelativeScale3D({ 0.33f, 0.33f, 0.33f });
	}
}

void Cannon::Fire()
{
	if (!Muzzle) return;
	auto* Player = static_cast<Ship*>(FPGameplayStatics::GetActorOfClass(GetWorld(), "Ship"));
	auto* Model = Player ? Player->GetModel() : nullptr;
	if (!Model) return;
	const auto& All = Model->GetMuzzles();
	int Closest = -1;
	float Best = FLT_MAX;
	for (int i = 0; i < (int)All.size(); ++i)
	{
		FPVector3 Pos, Dir;
		Model->MuzzleWorld(Model->GetActorTransform(), All[i], Pos, Dir);
		float Distance = (Pos - Muzzle->GetActorLocation()).Length();
		if (Distance < Best) { Closest = i; Best = Distance; }
	}
	Model->TryFireMuzzle(Closest);
}
