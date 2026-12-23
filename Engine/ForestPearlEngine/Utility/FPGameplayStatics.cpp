#include "FPGameplayStatics.h"
#include "../Object/Actor.h"
#include "../FPWorld.h"
#include "../FPGameInstance.h"
#include "../FPGameProjectClassRegistry.h"
#include "../FPSceneComponent.h"
#include "../FPDecalComponent.h"
#include "../FPADecalActor.h"
#include <algorithm>
#include <typeindex>
#include <typeinfo>
#include <vector>


FPActor* FPGameplayStatics::GetActorOfClass(FPWorld* World, std::string ClassName)
{
	std::vector<FPActor*> Actors = World->GetGameActorList();

	FPGameProjectClassRegistry* ClassRegister = static_cast<FPGameProjectClassRegistry*>(FPGameInstance::Get().GetClassRegister());

	const std::type_index* TargetType = ClassRegister->GetClassType(ClassName);

	if (TargetType == nullptr)
	{
		return nullptr;
	}

	for (FPActor* LevelActor : Actors)
	{
		if (LevelActor == nullptr || LevelActor->IsPendingDestroy())
			continue;

		if (std::type_index(typeid(*LevelActor)) == *TargetType)
		{
			return LevelActor;
		}
	}


	return nullptr;
}

void FPGameplayStatics::GetAllActorsOfClass(FPWorld* World, std::string ClassName, std::vector<FPActor*>& OutActors)
{

	std::vector<FPActor*> Acotrs = World->GetGameActorList();

	FPGameProjectClassRegistry* ClassRegister = static_cast<FPGameProjectClassRegistry*>(FPGameInstance::Get().GetClassRegister());

	const std::type_index* TargetType = ClassRegister->GetClassType(ClassName);

	if (TargetType == nullptr)
	{
		return;
	}


	for (FPActor* LevelActor : Acotrs)
	{
		if (LevelActor == nullptr || LevelActor->IsPendingDestroy())
			continue;

		if (std::type_index(typeid(*LevelActor)) == *TargetType)
		{
			OutActors.push_back(LevelActor);
		}
	}
}

std::vector<class FPActor*> FPGameplayStatics::GetAllActors(FPWorld* World)
{
	std::vector<FPActor*> Acotrs = World->GetGameActorList();
	Acotrs.erase(std::remove_if(Acotrs.begin(), Acotrs.end(), [](FPActor* Actor) { return Actor->IsPendingDestroy(); }), Acotrs.end());
	return Acotrs;
}

FPDecalComponent* FPGameplayStatics::SpawnDecalAtLocation(
	FPWorld* World,
	FPMaterialInterface* Material,
	const FPVector3& DecalSize,
	const FPVector3& Location,
	const FPVector3& Rotation,
	float LifeTime,
	float FadeInDuration,
	float FadeOutDuration,
	float Opacity)
{
	if (World == nullptr || Material == nullptr) { return nullptr; }

	//이 Decal 하나만을 위한 빈 Actor를 생성하고, Decal을 그 Actor의 RootComponent로 설정
	//Actor는 World의 GameActorList에 등록되어 다른 Actor와 동일하게 관리/제거됨
	FPADecalActor* NewActor = new FPADecalActor();
	NewActor->SetOuter(World);
	NewActor->Initialize();
	NewActor->BeginPlay();

	FPDecalComponent* DecalPtr = new FPDecalComponent(NewActor);
	NewActor->SetRootComponent(DecalPtr);

	DecalPtr->SetMaterial(Material);
	DecalPtr->SetDecalSize(DecalSize);
	DecalPtr->SetLifeTime(LifeTime);
	DecalPtr->SetFadeInDuration(FadeInDuration);
	DecalPtr->SetFadeOutDuration(FadeOutDuration);
	DecalPtr->SetOpacity(Opacity);

	DecalPtr->SetWorldLocation(Location);
	DecalPtr->SetWorldRotation(Rotation);

	DecalPtr->SetActive(true);

	World->RegisterActor(NewActor);

	return DecalPtr;
}

FPDecalComponent* FPGameplayStatics::SpawnDecalAttached(
	FPSceneComponent* Parent,
	FPMaterialInterface* Material,
	const FPVector3& DecalSize,
	const FPVector3& RelativeLocation,
	const FPVector3& RelativeRotation,
	float LifeTime,
	float FadeInDuration,
	float FadeOutDuration,
	float Opacity)
{
	if (Parent == nullptr || Material == nullptr) { return nullptr; }

	FPActor* ParentOwner = Parent->GetOwner();
	if (ParentOwner == nullptr) { return nullptr; }
	if (Parent->IsPendingDestroy() || ParentOwner->IsPendingDestroy()) { return nullptr; }

	FPWorld* World = ParentOwner->GetWorld();
	if (World == nullptr) { return nullptr; }

	//Parent Component의 Owner를 논리적 소유 Actor로 사용
	//Parent의 자식으로 Attach되어 관리되므로(ChildComponent), 별도의 소유권 저장소가 필요하지 않음
	FPDecalComponent* DecalPtr = new FPDecalComponent(ParentOwner);

	DecalPtr->SetMaterial(Material);
	DecalPtr->SetDecalSize(DecalSize);
	DecalPtr->SetLifeTime(LifeTime);
	DecalPtr->SetFadeInDuration(FadeInDuration);
	DecalPtr->SetFadeOutDuration(FadeOutDuration);
	DecalPtr->SetOpacity(Opacity);

	//World Tick 중이면 Attach 는 Tick 이후에 적용됨 (상대 Transform 은 그대로 유지). 폐기되면 Decal 을 제거
	DecalPtr->SetDestroyIfAttachRejected(true);
	DecalPtr->SetupAttachment(Parent);
	DecalPtr->SetRelativeLocation(RelativeLocation);
	DecalPtr->SetRelativeRotation(RelativeRotation);

	DecalPtr->SetActive(true);

	return DecalPtr;
}
