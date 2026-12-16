#include "ShipModelSlot.h"
#include "ShipModel.h"
#include "ForestPearlEngine/FPWorld.h"
#include <iostream>

void ShipModelSlot::Init(FPActor* Owner, Ship* InPlayer, const FPVector3& Location, float Yaw)
{
	Player = InPlayer;
	Models.clear();
	Current = -1;

	//등록한 모든 종류를 미리 만들어 붙임 (이름 "<주인>_<Id>")
	FPWorld* World = Owner->GetWorld();
	for (const FShipType* Type : ShipModel::GetShipTypes())
	{
		ShipModel* Model = static_cast<ShipModel*>(World->SpawnActor(Type->ClassName, Owner->GetName() + "_" + Type->Id));
		if (Model == nullptr)
		{
			std::cout << "[ShipModelSlot] spawn failed : " << Type->ClassName << std::endl;
			continue;
		}
		Model->Setup(Owner, Player, Location, Yaw);
		Models.push_back(Model);
	}
	if (Models.empty())
	{
		std::cout << "[ShipModelSlot] no ship types registered" << std::endl;
		return;
	}
	Current = 0;
	Apply();
}

void ShipModelSlot::Apply()
{
	for (int i = 0; i < (int)Models.size(); ++i)
		Models[i]->SetShown(bShown && i == Current);

	if (Player != nullptr && Get() != nullptr)
		Player->SetCameraPresets(Get()->GetCamera());	//V+숫자 위치표 (비면 Ship 기본값 그대로)
}

const std::string& ShipModelSlot::GetShipType() const
{
	static const std::string None;
	return Get() != nullptr ? Get()->GetShipType() : None;
}

bool ShipModelSlot::Select(const std::string& Id)
{
	for (int i = 0; i < (int)Models.size(); ++i)
	{
		if (Models[i]->GetShipType() != Id) continue;
		if (i != Current)
		{
			Current = i;
			Apply();
		}
		return true;
	}
	std::cout << "[ShipModelSlot] unknown ship type : " << Id << std::endl;
	return false;
}

void ShipModelSlot::Next(int Dir)
{
	int N = (int)Models.size();
	if (N == 0) return;
	Current = ((Current + Dir) % N + N) % N;
	Apply();
}

void ShipModelSlot::SetShown(bool bInShown)
{
	bShown = bInShown;
	Apply();
}
