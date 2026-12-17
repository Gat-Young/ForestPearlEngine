#pragma once
#include "FPPrimitiveComponent.h"
#include "Renderers/FPRenderingCommon.h"
#include <array>
#include <string>

class FPMaterialInterface;

class FPOceanComponent : public FPPrimitiveComponent
{
	private:
		OceanConstructBuffer ConstructBuffer;

		FPMaterialInterface* Material = nullptr;

		bool isActive = true;
		bool bCastShadow = true;

		//Ocean 이 Depth Test 를 통과한 Pixel 에 Stencil 로 기록할 Bit (0 이면 Stencil 을 기록하지 않음). Stencil Test 를 쓰는 Decal(FPDecalComponent::SetStencilMask)이 이 영역에만 투영됨
		uint8_t StencilMask = 0;

		std::array<std::string, MaxBumpTexSize> WaterBumpTex{};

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

		// Wave
		const WaveParameter& GetWave(uint32_t Index) const;
		void SetWave(uint32_t Index, const WaveParameter& InWave);

		uint32_t GetWaveCount() const;
		void SetWaveCount(uint32_t InWaveCount);

		// Water Bump Parameter
		const WaterBumpParameter& GetWaterBumpParam(uint32_t Index) const;
		void SetWaterBumpParam(uint32_t Index, const WaterBumpParameter& InWaterBumpParam);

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

		// Material
		FPMaterialInterface* GetMaterial() const;
		void SetMaterial(FPMaterialInterface* InMaterial);

		// Active / Shadow
		bool GetIsActive() const;
		void SetIsActive(bool bInActive);

		bool GetCastShadow() const;
		void SetCastShadow(bool bInCastShadow);

		// Stencil 기록 Bit (0 이면 기록하지 않음)
		uint8_t GetStencilMask() const;
		void SetStencilMask(uint8_t InStencilMask);

		// Water Bump Texture
		const std::string& GetWaterBumpTex(uint32_t Index) const;
		void SetWaterBumpTex(uint32_t Index, const std::string& InTexturePath);
};
