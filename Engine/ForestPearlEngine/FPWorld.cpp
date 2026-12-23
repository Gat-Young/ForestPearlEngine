#include "FPWorld.h"
#include "FPAssetManager.h"
#include "FPAGameMode.h"
#include "Object/Actor.h"
#include "FPSceneComponent.h"
#include "FPGameTimer.h"
#include <iostream>
#include <algorithm>

namespace
{
	//한 번의 대기 작업 처리에서 허용하는 최대 작업 수 (넘으면 남은 작업은 다음 처리로 미룸)
	constexpr size_t MaxPendingOperationsPerProcess = 100000;
}

FPWorld::FPWorld() = default;

FPWorld::~FPWorld() = default;

void FPWorld::Initialize()
{
	GameMode->Initialize();
	for (FPActor* actor : GameActorList)
	{
		actor->Initialize();
	}
}

void FPWorld::BeginPlay()
{
	bBeginningPlay = true;

	GameMode->BeginPlay();

	//BeginPlay 안에서 SpawnActor 를 불러도(GameActorList 에 추가) 순회가 깨지지 않게 복사본을 사용
	std::vector<FPActor*> GameActorListSnapshot = GameActorList;

	for (FPActor* actor : GameActorListSnapshot)
	{
		if (actor->IsPendingDestroy()) { continue; }
		actor->BeginPlay();
	}

	bBeginningPlay = false;

	ProcessPendingOperations();
}

void FPWorld::Tick()
{
	//GameMode 에서 발생하는 요청도 지연 처리 대상
	bTicking = true;

	GameMode->Tick();

	//Tick 중 SpawnActor 가 GameActorList 에 추가할 수 있으므로 복사본을 순회
	TickSnapshot.assign(GameActorList.begin(), GameActorList.end());

	for (FPActor* actor : TickSnapshot)
	{
		if (actor->IsPendingDestroy()) { continue; }
		actor->Tick();
	}

	TickSnapshot.clear();
	bTicking = false;

	ProcessPendingOperations();
}

void FPWorld::UpdateBounds()
{
	if (GameActorList.empty()) { return; }

	Bounds = GameActorList[0]->GetBounds();

	for (size_t i = 1; i < GameActorList.size(); i++)
	{
		Bounds = CombineBounds(Bounds, GameActorList[i]->GetBounds());
	}
}

FPBoxSphereBounds FPWorld::GetBounds()
{
	UpdateBounds();
	return Bounds;
}

void FPWorld::UnLoadData()
{
	//실행되지 않을 Attach · Detach 는 취소 (대상 Component 는 계층이나 Actor 의 DetachedComponents 가 계속 소유)
	PendingAttachmentOperations.clear();

	bUnloading = true;

	//남은 Component 소멸 요청을 먼저 처리 (앞의 삭제에 딸려 소멸한 항목은 nullptr 로 무효화됨)
	for (size_t i = 0; i < PendingDestroyComponents.size(); ++i)
	{
		delete PendingDestroyComponents[i];
	}
	PendingDestroyComponents.clear();

	//소멸 대기 Actor 도 아직 GameActorList 에 있으므로 아래에서 함께 삭제
	PendingDestroyActors.clear();

	//중복 해제를 방지하기 위해 목록을 비워서 가져옴
	std::vector<FPActor*> Actors;
	Actors.swap(GameActorList);
	++ActorListVersion;

	for (FPActor* actor : Actors)
	{
		delete(actor);
	}

	bUnloading = false;
}

void FPWorld::Finalize()
{
	UnLoadData();
}


//json Level Data를 읽어와 Actor List를 초기화
//GameMode를 생성
void FPWorld::OpenLevel(std::string LevelName)
{
	FPGameInstance* GameInstance = static_cast<FPGameInstance*>(GetOuter());

	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(GameInstance->GetAssetManager());

	FPGameProjectClassRegistry* ClassRegistry = static_cast<FPGameProjectClassRegistry*>(GameInstance->GetClassRegister());

	//GameMode 생성
	std::string GameModeName = AssetManager->GetGameModeData(LevelName);
	if (!ClassRegistry->HasFactory(GameModeName)) { std::cout << GameModeName << "의 Class가 존재하지 않음" << "\n"; return; }
	FPAGameMode* CreateGameMode = CreateClassInstnce<FPAGameMode>(GameModeName);
	CreateGameMode->SetOuter(this);
	GameMode.reset(CreateGameMode);

	//Level Data를 바탕으로 ActorList 초기화
	std::vector<FPActorData>& ActorData = AssetManager->GetLevelData(LevelName);

	for (FPActorData& Data : ActorData)
	{
		FPActor* SpawnActor = CreateClassInstnce<FPActor>(Data.ClassName);
		SpawnActor->SetOuter(this);
		SpawnActor->SetActorName(Data.ActorName.empty() ? GenerateUniqueActorName(Data.ClassName) : Data.ActorName);
		SpawnActor->SetActorLocation({ Data.Location_x,Data.Location_y, Data.Location_z });
		SpawnActor->SetActorRotation({ Data.Rotation_x, Data.Rotation_y, Data.Rotation_z });
		SpawnActor->SetActorScale3D({ Data.Scale_x, Data.Scale_y, Data.Scale_Z });
		RegisterActor(SpawnActor);
	}


}

FPGameTimer* FPWorld::GetGameTimer()
{
	FPGameInstance* GameInstance = static_cast<FPGameInstance*>(GetOuter());
	
	return static_cast<FPGameTimer*>(GameInstance->GetGameTimer());
}


FPActor* FPWorld::SpawnActor(std::string ActorClassName, std::string ActorName)
{
	FPActor* SpawnActor = CreateClassInstnce<FPActor>(ActorClassName);
	SpawnActor->SetOuter(this);
	SpawnActor->Initialize();
	SpawnActor->BeginPlay();
	SpawnActor->SetActorName(ActorName.empty() ? GenerateUniqueActorName(ActorClassName) : ActorName);

	RegisterActor(SpawnActor);

	return SpawnActor;
}

std::string FPWorld::GenerateUniqueActorName(const std::string& ClassName)
{
	int& Count = ActorNameCounterMap[ClassName];
	std::string GeneratedName = ClassName + "_" + std::to_string(Count);
	Count++;

	return GeneratedName;
}

FPAController* FPWorld::GetController(int index)
{
	return GameMode->GetController(index);
}

FPAGameMode* FPWorld::GetAuthGameMode()
{
	return GameMode.get();
}

std::vector<FPActor*>& FPWorld::GetGameActorList()
{
	return GameActorList;
}

void FPWorld::RegisterActor(FPActor* Actor)
{
	GameActorList.push_back(Actor);
	Actor->bRegisteredToWorld = true;
	++ActorListVersion;
}

void FPWorld::DestroyActor(FPActor* Actor)
{
	//UnLoadData 중에는 모든 Actor 가 삭제되므로 무시
	if (Actor == nullptr || bUnloading || Actor->IsPendingDestroy()) { return; }

	Actor->MarkPendingDestroy();

	if (ShouldDeferOperations())
	{
		PendingDestroyActors.push_back(Actor);
		return;
	}

	DestroyActorImmediate(Actor);
}

void FPWorld::DestroyActorImmediate(FPActor* Actor)
{
	auto it = std::find(GameActorList.begin(), GameActorList.end(), Actor);

	if (it != GameActorList.end())
	{
		GameActorList.erase(it);
		++ActorListVersion;
	}

	delete Actor;
}

void FPWorld::DestroyComponent(FPSceneComponent* Component)
{
	if (Component == nullptr || Component->IsPendingDestroy()) { return; }

	//하위 Component 까지 소멸 대기 상태로 만들되, 계층은 실제 소멸 때까지 그대로 둠
	Component->MarkPendingDestroy();

	if (ShouldDeferOperations())
	{
		PendingDestroyComponents.push_back(Component);
		return;
	}

	delete Component;
}

bool FPWorld::ShouldDeferAttachment(const FPSceneComponent* Component, const FPSceneComponent* Parent) const
{
	if (!IsTraversingHierarchy()) { return false; }

	//같은 Component 의 대기 작업이 있으면 요청 순서를 지키기 위해 뒤에 등록
	for (const FComponentAttachmentOperation& Operation : PendingAttachmentOperations)
	{
		if (Operation.Component == Component) { return true; }
	}

	//Tick 이 순회하는 계층을 바꾸는 경우에만 지연. 생성 중인 Actor 끼리의 초기 구성은 즉시 수행
	if (Component->ParentComponent != nullptr && Component->ParentComponent->IsInActiveTree()) { return true; }

	return Parent != nullptr && Parent->IsInActiveTree();
}

void FPWorld::RequestAttachComponent(FPSceneComponent* Component, FPSceneComponent* ParentComponent, const std::string& SocketName)
{
	if (Component == nullptr || ParentComponent == nullptr) { return; }

	PendingAttachmentOperations.push_back({ EComponentAttachmentOperation::Attach, Component, ParentComponent, SocketName });

	//아직 부모가 없는 Component 는 적용 전까지 Actor 가 소유 (요청이 폐기되어도 누수되지 않게)
	FPActor* Owner = Component->GetOwner();
	if (Component->ParentComponent == nullptr && Owner != nullptr && Owner->GetRootComponent() != Component)
	{
		Owner->AddDetachedComponent(Component);
	}
}

void FPWorld::RequestDetachComponent(FPSceneComponent* Component)
{
	if (Component == nullptr) { return; }

	PendingAttachmentOperations.push_back({ EComponentAttachmentOperation::Detach, Component, nullptr, "" });
}

void FPWorld::ProcessPendingOperations()
{
	if (PendingDestroyActors.empty() && PendingDestroyComponents.empty() && PendingAttachmentOperations.empty()) { return; }

	bProcessingPendingOperations = true;
	ProcessedOperationCount = 0;

	//처리 중에 생긴 요청까지 수행. Attach · Detach 보다 소멸 요청이 항상 먼저
	while ((!PendingDestroyActors.empty() || !PendingDestroyComponents.empty() || !PendingAttachmentOperations.empty())
		&& ProcessedOperationCount < MaxPendingOperationsPerProcess)
	{
		ProcessPendingDestroyActors();
		ProcessPendingDestroyComponents();
		ProcessPendingAttachmentOperations();
	}

	if (ProcessedOperationCount >= MaxPendingOperationsPerProcess)
	{
		std::cerr << "[FPWorld] 대기 작업이 " << MaxPendingOperationsPerProcess << " 개를 넘음 : 요청이 반복해서 생기는지 확인 필요" << std::endl;
	}

	bProcessingPendingOperations = false;
}

//아래 처리 함수들은 순회 중에 목록이 늘어날 수 있으므로 index 로 하나씩 꺼내고, 처리한 앞부분만 지움 (용량 유지)
void FPWorld::ProcessPendingDestroyActors()
{
	size_t Index = 0;

	for (; Index < PendingDestroyActors.size() && ProcessedOperationCount < MaxPendingOperationsPerProcess; ++Index)
	{
		FPActor* Actor = PendingDestroyActors[Index];
		if (Actor == nullptr) { continue; }

		PendingDestroyActors[Index] = nullptr;
		++ProcessedOperationCount;
		DestroyActorImmediate(Actor);
	}

	PendingDestroyActors.erase(PendingDestroyActors.begin(), PendingDestroyActors.begin() + Index);
}

void FPWorld::ProcessPendingDestroyComponents()
{
	size_t Index = 0;

	for (; Index < PendingDestroyComponents.size() && ProcessedOperationCount < MaxPendingOperationsPerProcess; ++Index)
	{
		//Actor 나 상위 Component 와 함께 이미 소멸했다면 nullptr
		FPSceneComponent* Component = PendingDestroyComponents[Index];
		if (Component == nullptr) { continue; }

		PendingDestroyComponents[Index] = nullptr;
		++ProcessedOperationCount;
		delete Component;
	}

	PendingDestroyComponents.erase(PendingDestroyComponents.begin(), PendingDestroyComponents.begin() + Index);
}

void FPWorld::ProcessPendingAttachmentOperations()
{
	size_t Index = 0;

	for (; Index < PendingAttachmentOperations.size() && ProcessedOperationCount < MaxPendingOperationsPerProcess; ++Index)
	{
		//새 소멸 요청이 생기면 먼저 처리하고 돌아옴
		if (!PendingDestroyActors.empty() || !PendingDestroyComponents.empty()) { break; }

		//처리 중 목록이 재할당될 수 있으므로 복사해서 사용
		const FComponentAttachmentOperation Operation = PendingAttachmentOperations[Index];
		PendingAttachmentOperations[Index].Component = nullptr;
		++ProcessedOperationCount;

		FPSceneComponent* Component = Operation.Component;
		if (Component == nullptr || Component->IsPendingDestroy()) { continue; }

		if (Operation.Operation == EComponentAttachmentOperation::Detach)
		{
			Component->DetachImmediate();
		}
		else if (!Component->AttachImmediate(Operation.ParentComponent, Operation.SocketName))
		{
			Component->OnAttachmentRejected();
			continue;
		}

		Component->UpdateTransformSubtree();
	}

	PendingAttachmentOperations.erase(PendingAttachmentOperations.begin(), PendingAttachmentOperations.begin() + Index);
}

void FPWorld::OnActorDestroyed(FPActor* Actor)
{
	std::replace(PendingDestroyActors.begin(), PendingDestroyActors.end(), Actor, static_cast<FPActor*>(nullptr));
}

void FPWorld::OnComponentDestroyed(FPSceneComponent* Component)
{
	std::replace(PendingDestroyComponents.begin(), PendingDestroyComponents.end(), Component, static_cast<FPSceneComponent*>(nullptr));

	for (FComponentAttachmentOperation& Operation : PendingAttachmentOperations)
	{
		if (Operation.Component == Component) { Operation.Component = nullptr; }
		if (Operation.ParentComponent == Component) { Operation.ParentComponent = nullptr; }
	}
}
