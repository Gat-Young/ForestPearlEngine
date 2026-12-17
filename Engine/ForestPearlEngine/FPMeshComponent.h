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
		bool bFrustumCulling = true;		//false 면 Frustum Culling 에서 제외 (정점 변위 Mesh 처럼 Bounds 가 실제 Geometry 를 못 담는 경우)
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
		void SetFrustumCulling(bool bInFrustumCulling) { this->bFrustumCulling = bInFrustumCulling; }
		bool GetFrustumCulling() const { return bFrustumCulling; }
		void SetMaterial(FPMaterialInterface* Material);

		FPMaterialInterface& GetMaterial();
};