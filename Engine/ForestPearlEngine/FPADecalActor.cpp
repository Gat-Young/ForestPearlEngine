#include "FPADecalActor.h"
#include "FPWorld.h"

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
	//Decal 이 소멸해 Root 가 비었으면(부착 대상과 함께 삭제된 경우 포함) 이 전용 Actor 도 제거
	if (GetRootComponent() == nullptr)
	{
		FPWorld* World = GetWorld();

		if (World != nullptr)
		{
			World->DestroyActor(this);
		}
		return;
	}

	//RootComponent(Decal) Tick (만료 시 내부에서 스스로 delete 하고 RootComponent 참조를 비움)
	__super::Tick();
}
