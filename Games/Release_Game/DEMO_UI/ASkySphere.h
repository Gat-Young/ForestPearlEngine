#pragma once
#include "ForestPearlEngine/Object/Actor.h"

class FPStaticMeshComponent;

// 배경(Sky) 역할의 Quad : 없으면 3D Scene의 빈 영역이 MeshRenderPass의 Clear Color(마젠타, "아무것도 그려지지 않음" 디버그 표시)로 보인다
class ASkySphere : public FPActor
{
	private:
		FPStaticMeshComponent* SkyMesh;

	public:
		ASkySphere() = default;
		virtual void Initialize() override;
		virtual void BeginPlay() override;
		virtual void Tick() override;
};
