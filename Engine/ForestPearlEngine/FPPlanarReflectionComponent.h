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

		void Tick() override;

		//HiddenActors 등록 함수
		void AddHiddenActor(FPActor* Acotr) override;
		void RemoveHiddenAcotr(FPActor* Actor) override;
		void EmptyHiddenActor() override;

		//Specular IBL과 Planar Reflection을 섞는 가중치 (0 = Specular IBL만 사용, 1 = Planar Reflection으로 완전히 대체)
		void SetReflectionWeight(float InReflectionWeight) { ReflectionWeight = InReflectionWeight; }
		float GetReflectionWeight() const { return ReflectionWeight; }
};
