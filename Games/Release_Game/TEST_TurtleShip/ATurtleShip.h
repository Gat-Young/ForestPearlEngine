#pragma once
#include "ForestPearlEngine/Object/Actor.h"
#include <vector>

class FPSceneComponent;
class FPStaticMeshComponent;

// 터틀선(거북선) 모델 Actor (TurtleShip.fbx)
// : 노드(=StaticMesh) 165개를 하드코딩된 이름 목록으로 생성해서 붙인다
//   (각 StaticMesh json이 자기 Material을 직접 들고 있어 SetMaterial을 따로 호출할 필요 없음)
//
// TEST_TextureCompression과 달리 압축 포맷은 DXT5 1개만 사용하므로 접미사(_dxt1 등) 없이
// StaticMesh/Material/Texture json 이름을 그대로 사용한다
class ATurtleShip : public FPActor
{
private:
	FPSceneComponent* Root = nullptr;
	std::vector<FPStaticMeshComponent*> Meshes;

public:
	ATurtleShip() = default;
	virtual void Initialize() override;
	virtual void BeginPlay() override;
	virtual void Tick() override;
};
