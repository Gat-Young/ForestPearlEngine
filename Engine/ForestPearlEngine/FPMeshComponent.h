#pragma once
#include "FPMeshRenderProxyList.h"
#include "FPPrimitiveComponent.h"
#include <string>

class FPMaterialInterface;

class FPMeshComponent : public FPPrimitiveComponent
{
	protected:
		std::string MeshName;

		bool isActive = true;
		bool bCastShadow = true;
		FPMaterialInterface* Material = nullptr;

		//깊이 정렬에 쓰는 로컬 Bounds (RegistMeshRenderList에서 계산해 RenderItem에 연결)
		FPBoxSphereBounds LocalBounds;

		RenderProxy* RenderItem = nullptr;

		void RegistMeshRenderList();
		virtual void SetRenderItemData() = 0;

	public:
		FPMeshComponent(FPActor* Owner, std::string MesName);

		~FPMeshComponent();

		virtual void SetActive(bool Active) { this->isActive = Active; }
		void SetCastShadow(bool bInCastShadow) { this->bCastShadow = bInCastShadow; }
		void SetMaterial(FPMaterialInterface* Material);

		FPMaterialInterface& GetMaterial();
};