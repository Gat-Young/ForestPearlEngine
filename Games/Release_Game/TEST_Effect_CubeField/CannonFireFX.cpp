#include "CannonFireFX.h"
#include "CannonFireEffectSystem.h"
#include "ForestPearlEngine/FPSceneComponent.h"
#include "ForestPearlEngine/FPGameInstance.h"
#include "ForestPearlEngine/FPEffectSystemManager.h"

void CannonFireFX::Initialize()
{
	Root = new FPSceneComponent(this);
	SetRootComponent(Root);
}

void CannonFireFX::BeginPlay()
{
	//레벨 JSON의 위치와 상관없이 월드 원점에 둠 → 자식 상대 위치 = 월드 위치
	SetActorLocation({ 0.0f, 0.0f, 0.0f });
	SetActorRotation({ 0.0f, 0.0f, 0.0f });
	SetActorScale3D({ 1.0f, 1.0f, 1.0f });
}

void CannonFireFX::Fire(const FPVector3& Pos, const FPVector3& Dir)
{
	//연기 Billboard는 CannonFireEffectSystem에 위임 (Component/Material 생성 없음)
	CannonFireEffectSystem* FireEffect =
		static_cast<FPEffectSystemManager*>(FPGameInstance::Get().GetEffectSystemManager())->GetOrCreate<CannonFireEffectSystem>();

	if (FireEffect != nullptr) FireEffect->Fire(Pos, Dir);
}
