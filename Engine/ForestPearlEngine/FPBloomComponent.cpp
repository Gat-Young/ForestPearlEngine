#include "FPBloomComponent.h"
#include "FPGameInstance.h"
#include "FPBloomRenderProxyList.h"
#include <algorithm>
#include <cmath>

FPBloomComponent::FPBloomComponent(FPActor* Owner, const bool* InOwnerActiveFlag) : FPActorComponent(Owner)
{
	RegistBloom(InOwnerActiveFlag);
}

FPBloomComponent::~FPBloomComponent()
{
	UnregistBloom();
}

void FPBloomComponent::RegistBloom(const bool* InOwnerActiveFlag)
{
	FPBloomRenderProxyList* BloomList = static_cast<FPBloomRenderProxyList*>(FPGameInstance::Get().GetBloomRenderList());
	BloomItem = BloomList->RegistRenderList();

	BloomItem->Active = InOwnerActiveFlag;

	BloomItem->Enabled = &bEnabled;
	BloomItem->Threshold = &Threshold;
	BloomItem->Intensity = &Intensity;
	BloomItem->BlurScale = &BlurScale;
	BloomItem->BlurIterations = &BlurIterations;
	BloomItem->BlurWeights = BlurWeights.data();
	BloomItem->LumaCoefficients = LumaCoefficients.data();
	BloomItem->ExtractScale = &ExtractScale;
}

void FPBloomComponent::UnregistBloom()
{
	if (BloomItem == nullptr) return;

	FPBloomRenderProxyList* BloomList = static_cast<FPBloomRenderProxyList*>(FPGameInstance::Get().GetBloomRenderList());
	BloomList->UnregistRenderList(BloomItem);
	BloomItem = nullptr;
}

// 유한하지 않은 입력은 무시하고 마지막으로 설정된 값을 유지한다.
void FPBloomComponent::SetThreshold(float InThreshold)
{
	if (std::isfinite(InThreshold))
		Threshold = std::clamp(InThreshold, 0.0f, 1.0f);
}

void FPBloomComponent::SetIntensity(float InIntensity)
{
	if (std::isfinite(InIntensity))
		Intensity = (std::max)(InIntensity, 0.0f);
}

void FPBloomComponent::SetBlurScale(float InScale)
{
	if (std::isfinite(InScale))
		BlurScale = (std::max)(InScale, 0.0f);
}

void FPBloomComponent::SetBlurIterations(std::int64_t InIterations)
{
	BlurIterations = static_cast<unsigned int>(std::clamp<std::int64_t>(InIterations, 0, 32));
}

void FPBloomComponent::SetBlurWeight(size_t Index, float InWeight)
{
	if (Index < BlurWeightCount && std::isfinite(InWeight))
		BlurWeights[Index] = (std::max)(InWeight, 0.0f);
}

void FPBloomComponent::SetBlurWeights(const std::array<float, BlurWeightCount>& InWeights)
{
	for (size_t i = 0; i < BlurWeightCount; ++i)
		SetBlurWeight(i, InWeights[i]);
}

void FPBloomComponent::SetLumaCoefficients(float R, float G, float B)
{
	if (std::isfinite(R)) LumaCoefficients[0] = (std::max)(R, 0.0f);
	if (std::isfinite(G)) LumaCoefficients[1] = (std::max)(G, 0.0f);
	if (std::isfinite(B)) LumaCoefficients[2] = (std::max)(B, 0.0f);
}

void FPBloomComponent::SetExtractScale(float InScale)
{
	if (std::isfinite(InScale))
		ExtractScale = (std::max)(InScale, 0.0f);
}
