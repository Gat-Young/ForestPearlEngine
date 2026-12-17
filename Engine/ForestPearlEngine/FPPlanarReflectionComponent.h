#pragma once
#include "FPSceneCaptureComponent.h"
#include "FPPlanarReflectionRenderProxyList.h"

class FPPlanarReflectionComponent : public FPSceneCaptureComponent
{
	protected:
		FPVector4 Plane;
		FPMatrix ReflectionMatrix;

		PlanarReflectionProxy* PlanarReflectionItem = nullptr;

		bool Active = true;

		//Specular IBL과 Planar Reflection을 섞는 가중치 (PlanarReflection.hlsli, Pixel Shader b12로 전달됨). Material이 아니라 이 컴포넌트가 값을 공급한다
		float ReflectionWeight = 1.0f;

		//Planar Reflection Fresnel 보정값 (PlanarReflection.hlsli, Pixel Shader b12로 ReflectionWeight와 함께 전달됨)
		//CalculatePlanarReflectionColor의 pow(1-NdotV, 5) 항에 더해져서, 0보다 크면 정면에서도 반사가 더 강하게 보이도록 끌어올린다
		float FresnelBias = 0.0f;

		//Frustum Culling 설정 : false = 반사를 그리는 원본 View(Camera · SceneCapture)의 설정을 상속 / true = 이 Component 의 FrustumCullingSettings 를 씀
		bool bOverrideSourceCullingSettings = false;

		virtual void CalculateTransformBranch() override;

		//현재 위치 / Forward 방향을 기준으로 Plane, ReflectionMatrix 갱신
		void UpdatePlaneAndReflectionMatrix();

	public:
		FPPlanarReflectionComponent(FPActor* Owner);
		~FPPlanarReflectionComponent();

		void RegistSceneCaptureComponent() override;
		void SetActive(bool Active) override;
		void SetRenderTarget(std::string& RenderTarget) override;
		void SetDepthStencil(std::string& DepthStencil) override;
		void SetCaptureEveryFrame(bool Active) override;
		void CaptureScene() override;

		//HiddenActors 등록 함수
		void AddHiddenActor(FPActor* Acotr) override;
		void RemoveHiddenAcotr(FPActor* Actor) override;
		void EmptyHiddenActor() override;

		//Specular IBL과 Planar Reflection을 섞는 가중치 (0 = Specular IBL만 사용, 1 = Planar Reflection으로 완전히 대체)
		void SetReflectionWeight(float InReflectionWeight) { ReflectionWeight = InReflectionWeight; }
		float GetReflectionWeight() const { return ReflectionWeight; }

		//Planar Reflection Fresnel 보정값 (0 = 보정 없음)
		void SetFresnelBias(float InFresnelBias) { FresnelBias = InFresnelBias; }
		float GetFresnelBias() const { return FresnelBias; }

		//Frustum Culling 설정 상속 여부 (기본 false = 원본 View 의 설정 상속)
		void SetOverrideSourceCullingSettings(bool bOverride) { bOverrideSourceCullingSettings = bOverride; }
		bool GetOverrideSourceCullingSettings() const { return bOverrideSourceCullingSettings; }
};
