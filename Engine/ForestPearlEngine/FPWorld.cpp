#include "FPWorld.h"
#include "FPAssetManager.h"
#include "FPAGameMode.h"
#include "Object/Actor.h"
#include "FPGameTimer.h"
#include <iostream>
#include <algorithm>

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
	GameMode->BeginPlay();

	//BeginPlay 안에서 SpawnActor 를 불러도(GameActorList 에 추가) 순회가 깨지지 않게 복사본을 사용
	std::vector<FPActor*> GameActorListSnapshot = GameActorList;

	for (FPActor* actor : GameActorListSnapshot)
	{
		actor->BeginPlay();
	}
}

void FPWorld::Tick()
{
	bTicking = true;

	GameMode->Tick();

	//Actor가 자신의 Tick 도중 스스로를 제거(DestroyActor)하는 경우에도 안전하게 순회하기 위해 복사본을 사용
	std::vector<FPActor*> GameActorListSnapshot = GameActorList;

	for (FPActor* actor : GameActorListSnapshot)
	{
		//이번 프레임에 다른 Actor 가 제거했다면 건너뜀
		if (!PendingDestroy.empty() && std::find(PendingDestroy.begin(), PendingDestroy.end(), actor) != PendingDestroy.end()) { continue; }
		actor->Tick();
	}
	bTicking = false;

	for (FPActor* actor : PendingDestroy)
	{
		delete actor;
	}
	PendingDestroy.clear();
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
	for (FPActor* actor : GameActorList)
	{
		delete(actor);
	}

	//중복 해제를 방지하기 위해 비워둠
	GameActorList.clear();
	++ActorListVersion;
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
		GameActorList.push_back(SpawnActor);
		++ActorListVersion;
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

	GameActorList.push_back(SpawnActor);
	++ActorListVersion;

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

void FPWorld::DestroyActor(FPActor* Actor)
{
	if (Actor == nullptr) { return; }

	auto it = std::find(GameActorList.begin(), GameActorList.end(), Actor);

	if (it != GameActorList.end())
	{
		GameActorList.erase(it);
		++ActorListVersion;
	}

	//Tick 순회 중에는 delete 를 순회가 끝난 뒤로 미룸 (자신 · 다른 Actor 를 제거해도 안전)
	if (bTicking)
	{
		if (std::find(PendingDestroy.begin(), PendingDestroy.end(), Actor) == PendingDestroy.end())
		{
			PendingDestroy.push_back(Actor);
		}
		return;
	}

	delete Actor;
}