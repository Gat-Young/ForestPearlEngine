#pragma once
#include "Object/Actor.h"

////////////////////////////////////////////////////////////////////
//SpawnDecalAtLocation으로 생성되는, Decal 하나만을 위한 전용 빈 Actor
//생성된 FPDecalComponent가 이 Actor의 RootComponent가 되어 수명을 함께한다
//Decal마다 새로 생성되며, 별도의 Gameplay 로직을 가지지 않음
class FPADecalActor : public FPActor
{
	public:
		FPADecalActor() = default;

		virtual void Initialize() override;
		virtual void BeginPlay() override;

		//RootComponent(Decal)가 스스로 소멸해 Root가 비면, 이 Actor도 더 이상 필요 없으므로 스스로 제거를 요청함
		virtual void Tick() override;
};
