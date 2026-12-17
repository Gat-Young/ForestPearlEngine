#pragma once
#include <cstdint>
#include "FPSceneComponent.h"
#include "FPBloomComponent.h"
#include "../ForestPearlEngine/Define/FPMath.h"
#include "FPCameraRenderProxyList.h"

class FPMaterialInterface;

class FPCameraComponent : public FPSceneComponent
{
	public:
		FPCameraComponent(FPActor* Owner);
		~FPCameraComponent();
		void Tick() override;

		//카메라 방향 속성
		void SetLookAt(const FPVector3& InLookAt) { LookAt = InLookAt; }
		const FPVector3& GetLookAt() const { return LookAt; }
		void SetUp(const FPVector3& InUp) { Up = InUp; }
		const FPVector3& GetUp() const { return Up; }

		//투영 변환 속성 (값을 바꾸면 Projection Matrix를 즉시 다시 계산)
		//시야각은 Degree 단위로 설정 (SceneCaptureComponent2D::SetFov와 동일)
		void SetFov(float FovDegree);
		float GetFov() const { return RadToDeg(Fov); }		//Degree
		float GetFovRadian() const { return Fov; }
		void SetAspect(float InAspect);
		float GetAspect() const { return Aspect; }
		void SetZn(float InZn);
		float GetZn() const { return Zn; }
		void SetZf(float InZf);
		float GetZf() const { return Zf; }
		void SetOrthoWidth(float InOrthoWidth);
		float GetOrthoWidth() const { return OrthoWidth; }

		//Set projection mode and immediately recalculate the Projection matrix
		void SetProjectionMode(FPProjectionMode Mode);
		FPProjectionMode GetProjectionMode() const { return ProjectionMode; }

		//Tick에서 계산된 행렬 (읽기 전용)
		const FPMatrix& GetViewMatrix() const { return ViewMatrix; }
		const FPMatrix& GetProjectionMatrix() const { return ProjectionMatrix; }

		//카메라 사용 여부. false이면 렌더링/Bloom/오디오 Listener 대상에서 제외됨
		void SetActive(bool bInActive) { Active = bInActive; }
		bool IsActive() const { return Active; }

		//Renderer가 읽는 CameraProxy (GameInstance의 CameraList에 등록된 항목)
		const CameraProxy* GetCameraProxy() const { return CamItem; }

		//Frustum Culling : 이 View 에서 화면 밖 Mesh 를 GPU Instancing Batching 이전에 제외할지, 얼마나 여유를 둘지 (렌더링 FOV · Projection 은 바뀌지 않음)
		void SetFrustumCulling(bool bEnabled) { FrustumCullingSettings.bEnabled = bEnabled; }
		bool GetFrustumCulling() const { return FrustumCullingSettings.bEnabled; }

		//좌우 · 상하 여유 비율 (0.1 = 10%, 0 이상)
		void SetFrustumPaddingRatio(float Ratio) { FrustumCullingSettings.PaddingRatio = (Ratio > 0.0f) ? Ratio : 0.0f; }
		float GetFrustumPaddingRatio() const { return FrustumCullingSettings.PaddingRatio; }

		//Near · Far 방향 여유 거리 (월드 단위, 0 이상)
		void SetFrustumDepthPadding(float Padding) { FrustumCullingSettings.DepthPadding = (Padding > 0.0f) ? Padding : 0.0f; }
		float GetFrustumDepthPadding() const { return FrustumCullingSettings.DepthPadding; }

		//Bloom ON : BloomComponent가 없으면 생성하고, 이미 있으면 활성화
		void BloomON();

		//Bloom OFF : Bloom 활성화를 끔 (BloomComponent와 설정값은 유지)
		void BloomOFF();

		//Bloom이 켜져 있는지 여부 (Camera가 비활성 상태여도 BloomON/OFF로 설정한 상태를 반환)
		bool IsBloomOn() const;

		//Bloom 설정 컴포넌트 (Camera가 소유, 가중치 등의 값은 이 컴포넌트에서 조정). BloomON을 한 번도 호출하지 않았다면 nullptr
		//Camera가 비활성 상태이면 Bloom은 자동으로 적용되지 않으며, 다시 활성화하면 BloomON/OFF 상태 그대로 적용됨
		FPBloomComponent* GetBloomComponent() const { return BloomComponent; }

		//PostProcess (MeshRenderPass 이후 호출되는 PostProcessRenderPass가 이 Material을 사용)
		//Material 이름으로 PostProcess Material을 생성해 설정 (기존 Material은 해제, 빈 문자열이나 없는 이름이면 해제만 함)
		void SetPostProcessMaterial(std::string MaterialName);

		//PostProcess Material (런타임에 SetParameter 등으로 값 변경 가능, 없으면 nullptr)
		FPMaterialInterface* GetPostProcessMaterial() const;

	private:
		//카메라 속성
		FPVector3 LookAt = {0.0f, 0.0f, 1.0f};		//바라보는 곳. 위치
		FPVector3 Up = {0.0f, 1.0f, 0.0f};			//카메라 상방 벡터

		//투영 변환 용
		float Fov = DegToRad(45.0f);				//시야각 (Radian)
		float Aspect = 960.0f / 600.0f;				//가로:세로 비율
		float Zn = 1.0f;							//근평면 거리
		float Zf = 1000.0f;							//원평면 거리

		FPProjectionMode ProjectionMode = Perspective;
		float OrthoWidth = 100.0f;

		FPMatrix ViewMatrix;
		FPMatrix ProjectionMatrix;

		bool Active = true;			//카메라 사용 여부

		//Frustum Culling 설정 (CameraProxy 가 참조, Renderer 가 프레임마다 CameraItem 으로 복사)
		FPFrustumCullingSettings FrustumCullingSettings;

		//PostProcess Material. nullptr이면 PostProcess를 사용하지 않음 (Camera가 소유)
		FPMaterialInterface* PostProcessMaterial = nullptr;

		CameraProxy* CamItem = nullptr;

		//Camera가 소유 (BloomON 호출 시 생성). 생성/삭제 시 BloomProxy 등록/해제는 BloomComponent가 관리
		FPBloomComponent* BloomComponent = nullptr;

		void RegistCamera();
		void RecalculateProjectionMatrix();
};
