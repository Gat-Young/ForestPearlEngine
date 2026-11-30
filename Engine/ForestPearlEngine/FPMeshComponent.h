#pragma once
#include "FPMeshRenderProxyList.h"
#include "FPPrimitiveComponent.h"
#include <string>

class FPMaterialInterface;

class FPMeshComponent : public FPPrimitiveComponent
{
	protected:
		std::string MeshName;

		int Priority = 0;
		bool isActive = true;
		bool bCastShadow = true;
		FPMaterialInterface* Material = nullptr;

		RenderProxy* RenderItem = nullptr;

		void RegistMeshRenderList();
		virtual void SetRenderItemData() = 0;

	public:
		FPMeshComponent(FPActor* Owner, std::string MesName);

		~FPMeshComponent();

		virtual void SetActive(bool Active) { this->isActive = Active; }
		virtual void SetPriority(int Prio) { Priority = Prio; };
		void SetCastShadow(bool bInCastShadow) { this->bCastShadow = bInCastShadow; }
		void SetMaterial(FPMaterialInterface* Material);

		FPMaterialInterface& GetMaterial();
};