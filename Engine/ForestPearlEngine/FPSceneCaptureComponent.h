#pragma once
#include "FPSceneComponent.h"
#include "Renderers/FPRenderingCommon.h"
#include <vector>

class FPActor;

class FPSceneCaptureComponent : public FPSceneComponent
{
	protected:

		std::string RenderTarget = "BackbufferRenderTarget";								//사용하는 RenderTarget 이름
		std::string DepthStencil = "BackBufferDepthStencil";								//사용하는 DepthStencil 이름

		//SceneCapture 속성
		bool CaptureEveryFrame = true;
		//Capture Scene 용 체크
		bool CaptureThisFrame = true;							//RenderList 생성시 확인후 False로 변경 해 줄 것

		//해당 Actor들은 RenderTarget 캡처시 제외 함
		std::vector<std::string> HiddenActors;					//은닉 Actor의 목록

		//Frustum Culling 설정 (Proxy 가 참조, Renderer 가 프레임마다 Item 으로 복사). FPSceneCaptureComponent2D · FPPlanarReflectionComponent 가 상속해서 씀
		FPFrustumCullingSettings FrustumCullingSettings;

	public:
		FPSceneCaptureComponent(FPActor* Owner);
		~FPSceneCaptureComponent();
		virtual void RegistSceneCaptureComponent() = 0;
		virtual void SetActive(bool Active) = 0;
		virtual void SetRenderTarget(std::string& RenderTarget) = 0;
		virtual void SetDepthStencil(std::string& DepthStencil) = 0;
		virtual void SetCaptureEveryFrame(bool Active) = 0;
		virtual void CaptureScene() = 0;

		//HiddenActors 운용 함수
		virtual void AddHiddenActor(FPActor* Acotr) = 0;
		virtual void RemoveHiddenAcotr(FPActor* Actor) = 0;
		virtual void EmptyHiddenActor() = 0;

		//Frustum Culling : 이 View 에서 화면 밖 Mesh 를 GPU Instancing Batching 이전에 제외할지, 얼마나 여유를 둘지 (렌더링 FOV · Projection 은 바뀌지 않음)
		void SetFrustumCulling(bool bEnabled) { FrustumCullingSettings.bEnabled = bEnabled; }
		bool GetFrustumCulling() const { return FrustumCullingSettings.bEnabled; }

		//좌우 · 상하 여유 비율 (0.1 = 10%, 0 이상)
		void SetFrustumPaddingRatio(float Ratio) { FrustumCullingSettings.PaddingRatio = (Ratio > 0.0f) ? Ratio : 0.0f; }
		float GetFrustumPaddingRatio() const { return FrustumCullingSettings.PaddingRatio; }

		//Near · Far 방향 여유 거리 (월드 단위, 0 이상)
		void SetFrustumDepthPadding(float Padding) { FrustumCullingSettings.DepthPadding = (Padding > 0.0f) ? Padding : 0.0f; }
		float GetFrustumDepthPadding() const { return FrustumCullingSettings.DepthPadding; }

		std::string GetRenderTarget() { return RenderTarget; };
		std::string GetDepthStencil() { return DepthStencil; };
};