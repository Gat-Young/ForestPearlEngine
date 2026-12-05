#pragma once
#include "FPLightComponentBase.h"
#include "FPLightRenderProxyList.h"

class FPLightComponent : public FPLightComponentBase
{
	protected:
		bool isActive = true;

		struct alignas(16) FPLightConstantBuffer
		{
			FPVector3 Direction = { 0.0f, 1.0f, 0.0f };
			float Range = 1000.0f;
			float Strength = 1.0f;
			FPVector4 Diffuse = { 1.0f, 1.0f, 1.0f, 1.0f };
			FPVector4 Ambient = { 0.2f, 0.2f, 0.2f, 0.2f };
			FPVector4 Specular = { 1.0f, 1.0f, 1.0f, 1.0f };
			FPVector4 Attenuation = { 1.0f, 1.0f, 1.0f, 1.0f };
			FPVector4 LightColor = { 1.0f, 1.0f, 1.0f, 1.0f };
			unsigned int LightType = LightType_None;
		};

		FPLightConstantBuffer LightConstantBuffer;

		FPLightRenderProxy* RenderItem = nullptr;

		virtual void RegistLightRenderList();

	public:
		FPLightComponent(FPActor* Owner);
		~FPLightComponent();
		void SetActive(bool Active) { this->isActive = Active; }
		void SetDirection(FPVector3& Dir);
		void SetRange(float Ran);
		void SetStrength(float Strength);
		void SetDiffuse(FPVector4& Diffuse);
		void SetAmbient(FPVector4& Ambient);
		void SetLightColor(FPVector4& LightColor);
		void SetSpecular(FPVector4& Specular);
		void SetAttenuation(FPVector4& Attenuation);

		//외부에서 Direction/LightColor를 읽기 위한 Getter (마커 Actor가 매 Tick마다 추적할 때 사용)
		FPVector3 GetDirection() const;
		FPVector4 GetLightColor() const;
};
