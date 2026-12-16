#pragma once
#include "FPGameInstance.h"
#include "FPGameProjectClassRegistry.h"
#include "FPAssetLoader.h"
#include "Utility/FPPathManager.h"
#include "FPGameProjectSetting.h"


//Asset Root 를 정하는 Project 이름만 코드에 하드코딩하고 (FPPathManager::Initialize),
//ProjectName · StartLevel · GameSetting · Levels 는 Assets/GameProject.json 하나로 읽음 (FPAssetLoader::LoadGameProject)
void RegistProjectName();

void LoadClassRegist();

void LoadAssets();