#pragma once
#include "FPPrimitiveComponent.h"
#include "FPMaterial.h"


class FPGizmoNormalLineComponent: public FPPrimitiveComponent
{
	protected:
		std::string MeshPath;

		bool isActive = true;

		float NormalLength = 1.0f;
		FPMaterialInterface* Material = nullptr;

		NormalRenderProxy* RenderItem = nullptr;

		//OwnerTransform : 이 부품을 가진 Component 의 Transform (트리에 붙지 않으므로 직접 가리킴)
		void RegistNormalRenderList(FTransform& OwnerTransform);

	public:
		FPGizmoNormalLineComponent(FPActor* Owner, std::string& StaticMeshPath, FTransform& OwnerTransform);
		~FPGizmoNormalLineComponent();

		void SetMeshPath(const std::string& StaticMeshPath);

		void SetActive(bool Active) { this->isActive = Active; }
		void SetNormalLength(float Length) { NormalLength = Length; }
};