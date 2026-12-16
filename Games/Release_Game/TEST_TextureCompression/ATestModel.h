#pragma once
#include "ForestPearlEngine/Object/Actor.h"
#include <vector>

class FPSceneComponent;
class FPStaticMeshComponent;

// 텍스처 압축 테스트용 모델 Actor (shipPinnacePBR.fbx)
// : 노드(=StaticMesh) 57개를 하드코딩된 이름 목록으로 생성해서 붙인다
//   (각 StaticMesh json이 자기 Material을 직접 들고 있어 SetMaterial을 따로 호출할 필요 없음)
//
// AssetSuffix : "png"/"dxt1"~"dxt5" 중 하나로 바꾸면, 같은 이름 뒤에 그 접미사가 붙은
//   StaticMesh/Material/Texture json 세트로 자동 교체되어 압축 포맷별 결과를 바로 비교할 수 있다
//   (Assets/GameAssets.json 에는 현재 AssetSuffix 와 같은 접미사 세트의 경로가 적혀 있으므로, 값을 바꾸면 GameAssets.json 도 함께 바꿔야 함)
class ATestModel : public FPActor
{
private:
	FPSceneComponent* Root = nullptr;
	std::vector<FPStaticMeshComponent*> Meshes;

public:
	static constexpr const char* AssetSuffix = "dxt5";

	ATestModel() = default;
	virtual void Initialize() override;
	virtual void BeginPlay() override;
	virtual void Tick() override;
};
