#pragma once
#include "FPGameInstance.h"
#include "FPAssetLoader.h"

//Engine 공용 Asset 은 코드에 하나씩 적지 않고 Assets/EngineAssets.json (Manifest) 에 적음
//  - Asset 추가 · 삭제 = EngineAssets.json 수정 (이 함수는 그대로)
//  - Manifest 는 Asset JSON 의 상대 경로 목록 : 읽어서 FPAssetLoader 의 Load 함수들로 설명 데이터만 등록하고,
//    GPU Resource 는 이후 FPAssetManager::AllAssetDataCreate() 가 한꺼번에 만듦
void LoadEngineAssets()
{
	FPAssetLoader* AssetLoader = static_cast<FPAssetLoader*>(FPGameInstance::Get().GetAssetLoader());

	AssetLoader->LoadAssetManifest("EngineAssets.json", AssetOwner::Engine);
}
