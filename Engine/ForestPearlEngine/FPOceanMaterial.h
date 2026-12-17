#pragma once
#include "FPMaterial.h"
#include "Renderers/FPRenderingCommon.h"
#include <array>
#include <random>
#include <vector>

//Ocean 수면의 공통 좌표계 : FPOceanComponent(렌더링)와 FPBuoyancyComponent(부력)가 같은 수면을 보도록 하는 기준
//수면 위치 = (X, Z) 에서 WaveOrigin 을 뺀 좌표로 Wave 를 샘플링하고, 높이는 SurfaceLevel 에 더한다 (수평한 단일 해수면 기준)
struct FPOceanSurfaceReference
{
	float SurfaceLevel = 0.0f;
	float WaveOriginX = 0.0f;
	float WaveOriginZ = 0.0f;
};

//Ocean 수면 데이터의 단일 원천 (실행 중 Instance)
//FPOceanComponent 가 이 Instance 를 소유하고 Tick 에서 갱신하며, FPBuoyancyComponent 는 FPOceanComponent::GetOceanMaterial() 로 받은 같은 Instance 를 참조함 (FPOceanComponent 자체를 참조하지는 않음)
//OceanMaterial JSON 원본(FPOceanMaterialData)은 FPAssetManager 가 가지고 있고, 이 Class 는 그 값을 복사해 실행 중 값으로 사용함
class FPOceanMaterial : public FPMaterial
{
	private:
		struct AmplitudeTransition
		{
			uint32_t WaveIndex = 0;
			float Base = 0.0f;
			float Target = 0.0f;
			float SecondsUntilChange = 0.0f;
		};

		std::array<WaveParameter, MaxOceanWaves> Waves{};
		uint32_t WaveCount = 0;

		std::array<WaterBumpParameter, MaxBumpTexSize> WaterBumpParameters{};
		uint32_t WaterBumpCount = 0;

		FPOceanWaveVariationData WaveVariation;
		std::vector<AmplitudeTransition> Transitions;
		std::minstd_rand Random;

		FPOceanSurfaceReference SurfaceReference;

	public:
		//원본 Data 의 Wave / WaterBump / WaveVariation 을 실행 중 값으로 복사하고 변화 상태를 처음부터 다시 시작함
		//Shader / Texture 등 FPMaterial 쪽 값은 바꾸지 않으므로 Wave Mode 를 바꿔도 이 Instance 를 참조하는 곳의 포인터가 유지됨
		void ApplyOceanMaterialData(const FPOceanMaterialData& Data);

		const WaveParameter& GetWave(uint32_t Index) const { return Waves[Index]; }
		uint32_t GetWaveCount() const { return WaveCount; }
		const WaterBumpParameter& GetWaterBumpParam(uint32_t Index) const { return WaterBumpParameters[Index]; }
		uint32_t GetWaterBumpCount() const { return WaterBumpCount; }

		const FPOceanSurfaceReference& GetSurfaceReference() const { return SurfaceReference; }
		void SetSurfaceReference(const FPOceanSurfaceReference& InSurfaceReference) { SurfaceReference = InSurfaceReference; }

		//Ocean Shader 상수 버퍼의 Wave / WaterBump / SurfaceReference 영역을 현재 실행 중 값으로 채움 (Cells / PlaneSize / 시간은 건드리지 않음)
		void WriteConstructBuffer(OceanConstructBuffer& Out) const;

		//Wave 진폭의 동적 변화를 갱신함 : 소유한 FPOceanComponent 가 Tick 에서 프레임당 한 번 호출
		void UpdateMaterial(float DeltaTime) override;
};
