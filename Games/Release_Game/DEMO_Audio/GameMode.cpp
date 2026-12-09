#include "GameMode.h"
#include <cstdlib>
#include <ctime>

void GameMode::Initialize()
{
	ControllerList.push_back("GameController");
	__super::Initialize();
}

void GameMode::BeginPlay()
{
	//Cannon1 / Cannon2 랜덤 재생을 위한 난수 시드
	std::srand(static_cast<unsigned int>(std::time(nullptr)));

	__super::BeginPlay();
}

void GameMode::Tick()
{
	__super::Tick();
}
