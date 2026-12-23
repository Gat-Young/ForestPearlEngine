#include "FPADecalActor.h"
#include "FPWorld.h"
#include "FPSceneComponent.h"

void FPADecalActor::Initialize()
{
	//Decal 하나만을 위한 Owner 역할만 수행하므로 별도의 초기화가 필요하지 않음
}

void FPADecalActor::BeginPlay()
{
	//Decal 하나만을 위한 Owner 역할만 수행하므로 별도의 로직이 필요하지 않음
}

void FPADecalActor::Tick()
{
	//RootComponent(Decal)가 아직 살아있다면 Tick 수행 (만료 시 내부에서 스스로 소멸을 요청)
	__super::Tick();

	FPSceneComponent* Root = GetRootComponent();

	if (Root == nullptr || Root->IsPendingDestroy())
	{
		//Decal이 소멸했거나 소멸 대기 중이므로, 이 전용 Actor도 더 이상 필요 없음
		FPWorld* World = GetWorld();

		if (World != nullptr)
		{
			World->DestroyActor(this);
		}
	}
}
