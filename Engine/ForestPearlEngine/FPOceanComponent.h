#pragma once
#include "FPPrimitiveComponent.h"
#include "Renderers/FPRenderingCommon.h"
#include <string>

class FPOceanMaterial;

//Ocean 의 Geometry(Grid Mesh) 와 Rendering 을 담당하는 Component
//Wave · WaterBump · Material 은 FPOceanMaterial 이 가지고 있고, 이 Component 가 그 런타임 Instance 를 소유하며 Tick 에서 갱신함
//부력 계산(FPBuoyancyComponent)은 GetOceanMaterial() 로 같은 Instance 를 받아 쓰므로 Wave 데이터가 한 곳에만 있음 (갱신 시점과 약간 어긋나도 괜찮음)
class FPOceanComponent : public FPPrimitiveComponent
{
	private:
		//Shader 상수 버퍼(b4) 에 전달할 값 : Wave / WaterBump 는 매 프레임 FPOceanMaterial 에서 복사하고, Cells / OceanPlaneSize 는 이 Component 가 가짐
		OceanConstructBuffer ConstructBuffer;

		//수면 Material 의 런타임 Instance (이 Component 가 소유). nullptr 이면 RenderItem 을 등록하지 않아 렌더링하지 않음
		FPOceanMaterial* OceanMaterial = nullptr;

		bool isActive = true;
		bool bCastShadow = true;

		//Ocean 이 Depth Test 를 통과한 Pixel 에 Stencil 로 기록할 Bit (0 이면 Stencil 을 기록하지 않음). Stencil Test 를 쓰는 Decal(FPDecalComponent::SetStencilMask)이 이 영역에만 투영됨
		uint8_t StencilMask = 0;

		// MakeOceanGrid로 생성된 Ocean Mesh가 AssetManager에 저장된 이름
		std::string OceanMeshName;

		//깊이 정렬에 쓰는 로컬 Bounds (RegistOceanRenderList에서 계산해 RenderItem에 연결)
		FPBoxSphereBounds LocalBounds;

		OceanRenderProxy* RenderItem = nullptr;

		//FPOceanRenderProxyList에 RenderItem을 등록/재등록하고 SetRenderItemData로 채움
		void RegistOceanRenderList();

		//RenderItem의 각 포인터 필드를 현재 멤버로 채움 (FPStaticMeshComponent::SetRenderItemData와 동일한 패턴)
		void SetRenderItemData();

	public:
		FPOceanComponent(FPActor* Owner);
		~FPOceanComponent();

		void Tick() override;

		// Ocean Grid
		uint32_t GetCells() const;
		void SetCells(uint32_t InCells);

		float GetOceanPlaneSize() const;
		void SetOceanPlaneSize(float InOceanPlaneSize);

		float GetDeltaTime() const;
		void SetDeltaTime(float InDeltaTime);

		const std::string& GetOceanMeshName() const;

		// FPGizmoComponent::MakeVertexBuffer와 동일한 패턴: Grid Mesh를 만들어 AssetManager에 등록
		void MakeOceanGrid();

		// 수면 Material : 소유권을 넘겨받음 (이전 Material 은 해제되므로, 부력 등에서 받아 둔 포인터는 매번 GetOceanMaterial 로 다시 받을 것). 바꿔도 Ocean Mesh 는 다시 만들지 않음
		FPOceanMaterial* GetOceanMaterial() const;
		void SetOceanMaterial(FPOceanMaterial* InOceanMaterial);

		// Active / Shadow
		bool GetIsActive() const;
		void SetIsActive(bool bInActive);

		bool GetCastShadow() const;
		void SetCastShadow(bool bInCastShadow);

		// Stencil 기록 Bit (0 이면 기록하지 않음)
		uint8_t GetStencilMask() const;
		void SetStencilMask(uint8_t InStencilMask);
};
