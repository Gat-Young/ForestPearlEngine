#pragma once
#include "FPMeshComponent.h"

class FPRibbonMeshComponent : public FPMeshComponent
{
	FPMaterialInterface* OwnedMaterial = nullptr;
	int StencilRefValue = 0;
	bool bCustomDepthStencil = false;
	void SetRenderItemData() override;
public:
	FPRibbonMeshComponent(FPActor* Owner, const std::string& MaterialName);
	~FPRibbonMeshComponent() override;
	void SetActive(bool Active) override { isActive = Active && Material; }
	// 양쪽 경계는 월드 좌표를 받는다.
	struct Edge
	{
		FPVector3 Start, InitialVelocity;
		float Duration = 0;
	};
	void SetEdges(const Edge& Left, const Edge& Right);
	void SetGravity(const FPVector3& Value);
	void SetColor(const FPVector4& Value);
};
