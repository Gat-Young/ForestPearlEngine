#pragma once
#include "Define/FPMath.h"
#include "Renderers/FPRenderingCommon.h"

class FPOceanMaterial;

//CPU 수면 샘플링 : OceanWave.hlsli 의 SampleOceanNoise 중 Height 계산만 옮긴 것으로, 렌더링(DefaultOceanVertexShader)과 같은 수면 높이를 계산함
//OceanWave.hlsli 의 Noise 수식 · 상수를 바꾸면 이 함수도 함께 바꿔야 함
namespace FPOceanMath
{
	//Wave 하나의 높이 (수면 좌표계의 X, Z 와 Seconds 기준)
	float SampleOceanHeight(const WaveParameter& Wave, float X, float Z, float Seconds);

	//OceanMaterial 의 모든 Wave 높이의 합 (SurfaceLevel 은 더하지 않음)
	float SampleWaveHeight(const FPOceanMaterial& Material, float X, float Z, float Seconds);

	//월드 좌표 (X, Z) 아래 수면의 월드 Y : SurfaceLevel + Wave 높이 (WaveOrigin 을 뺀 좌표로 샘플링)
	float SampleSurfaceHeight(const FPOceanMaterial& Material, const FPVector3& World, float Seconds);
}
