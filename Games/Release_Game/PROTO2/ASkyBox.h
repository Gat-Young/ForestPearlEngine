#pragma once
#include "ForestPearlEngine/Object/Actor.h"

class FPStaticMeshComponent;
class FPMaterialInterface;

class ASkyBox : public FPActor
{
private:
	FPStaticMeshComponent* SkyBoxMesh;

	// F12 : 하늘 텍스처 기본 ↔ Trapdoor (스카이박스 + 스카이라이트 같이)
	FPMaterialInterface* SkyMaterials[2] = { nullptr, nullptr };

public:
	ASkyBox() = default;
	virtual void Initialize() override;
	virtual void BeginPlay() override;
	virtual void Tick() override;
};
