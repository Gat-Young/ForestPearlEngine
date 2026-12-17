#pragma once
#include <array>
#include <cstdint>
#include "FPActorComponent.h"
#include "../ForestPearlEngine/Renderers/FPRenderingCommon.h"

////////////////////////////////////////////////////////
//블룸 설정을 가지는 컴포넌트 (트랜스폼이 필요 없어 FPActorComponent를 상속)
//FPCameraComponent가 소유하며, 생성 시 BloomRenderProxyList에 BloomProxy를 등록하고 소멸 시 해제한다
//Renderer는 BloomRenderProxyList를 통해 이 값을 읽는다
class FPBloomComponent : public FPActorComponent
{
	public:
		//GaussianBlurPixelShader가 사용하는 가중치 개수 (중심 1개 + 한쪽 방향 4개)
		static constexpr size_t BlurWeightCount = 5;

		//InOwnerActiveFlag : 소유 Camera의 Active 주소. false일 때는 블룸을 적용하지 않음 (nullptr이면 항상 활성)
		FPBloomComponent(FPActor* Owner, const bool* InOwnerActiveFlag = nullptr);
		~FPBloomComponent();

		//등록된 Proxy 주소를 가지므로 복사 금지
		FPBloomComponent(const FPBloomComponent&) = delete;
		FPBloomComponent& operator=(const FPBloomComponent&) = delete;

		void SetEnabled(bool bInEnabled) { bEnabled = bInEnabled; }
		void SetThreshold(float InThreshold);
		void SetIntensity(float InIntensity);
		void SetBlurScale(float InScale);
		void SetBlurIterations(std::int64_t InIterations);

		//Gaussian Blur 가중치 (Index 0 = 중심, 1~4 = 중심에서 멀어지는 샘플). 0 이상의 유한한 값만 반영
		void SetBlurWeight(size_t Index, float InWeight);
		void SetBlurWeights(const std::array<float, BlurWeightCount>& InWeights);

		//밝기(Luma) 계산 계수 (R, G, B). 0 이상의 유한한 값만 반영
		void SetLumaCoefficients(float R, float G, float B);

		//Extract 단계에서 4개 샘플 합에 곱하는 값 (0.25 = 평균)
		void SetExtractScale(float InScale);

		bool IsEnabled() const { return bEnabled; }
		float GetThreshold() const { return Threshold; }
		float GetIntensity() const { return Intensity; }
		float GetBlurScale() const { return BlurScale; }
		unsigned int GetBlurIterations() const { return BlurIterations; }
		const std::array<float, BlurWeightCount>& GetBlurWeights() const { return BlurWeights; }
		const std::array<float, 3>& GetLumaCoefficients() const { return LumaCoefficients; }
		float GetExtractScale() const { return ExtractScale; }

	private:
		void RegistBloom(const bool* InOwnerActiveFlag);	//BloomRenderProxyList에 Proxy 등록 후 각 값의 주소를 연결
		void UnregistBloom();								//BloomRenderProxyList에서 Proxy 해제

		BloomProxy* BloomItem = nullptr;

		bool bEnabled = false;
		float Threshold = 0.9f;				//밝기 추출 기준 (0~1)
		float Intensity = 0.8f;				//블룸 결과를 씬에 합성할 때의 배수 (0 이상)
		float BlurScale = 1.0f;				//블러 샘플 간격 배율 (0 이상)
		unsigned int BlurIterations = 2;	//블러 반복 횟수 (0~32)

		std::array<float, BlurWeightCount> BlurWeights = { 0.227027f, 0.1945946f, 0.1216216f, 0.054054f, 0.016216f };
		std::array<float, 3> LumaCoefficients = { 0.2126f, 0.7152f, 0.0722f };	//Rec.709 휘도 계수
		float ExtractScale = 0.25f;			//Extract 4개 샘플 합에 곱하는 값
};
