#include "FPDecalComponent.h"
#include "FPGameInstance.h"
#include "FPGameTimer.h"
#include "FPDecalRenderProxyList.h"
#include "Object/Actor.h"
#include "Renderers/FPRenderingCommon.h"

FPDecalComponent::FPDecalComponent(FPActor* Owner) : FPSceneComponent(Owner)
{
	//초기화가 완료되기 전까지 Active를 false로 유지 (bIsActive 기본값 false)
	RegistDecalRenderList();
}

FPDecalComponent::~FPDecalComponent()
{
	FPDecalRenderProxyList* DecalRenderList = static_cast<FPDecalRenderProxyList*>(FPGameInstance::Get().GetDecalRenderList());
	DecalRenderList->UnregistRenderList(RenderItem);
}

void FPDecalComponent::RegistDecalRenderList()
{
	FPDecalRenderProxyList* DecalRenderList = static_cast<FPDecalRenderProxyList*>(FPGameInstance::Get().GetDecalRenderList());

	//이미 등록된 RenderItem이 있다면 중복 등록을 막기 위해 먼저 해제
	if (RenderItem != nullptr)
	{
		DecalRenderList->UnregistRenderList(RenderItem);
	}

	RenderItem = DecalRenderList->RegistRenderList();

	SetRenderItemData();
}

void FPDecalComponent::SetRenderItemData()
{
	if (RenderItem == nullptr) { return; }

	RenderItem->OwnActor = this->GetOwner();
	RenderItem->Active = &(this->bIsActive);

	RenderItem->Location = &(this->WorldTransform.LocationMatrix);
	RenderItem->Rotation = &(this->WorldTransform.RotationMatrix);
	RenderItem->Scale = &(this->WorldTransform.ScaleMatrix);

	RenderItem->DecalSize = &(this->DecalSize);
	RenderItem->DecalColor = &(this->DecalColor);

	//Fade/LifeTime이 반영된 FinalOpacity를 참조
	RenderItem->Opacity = &(this->FinalOpacity);

	RenderItem->MinFacing = &(this->MinFacing);
	RenderItem->MaxFacing = &(this->MaxFacing);

	//Stencil Test 조건 (RenderState)
	RenderItem->bStencilTest = &(this->bStencilTest);
	RenderItem->StencilReadMask = &(this->StencilReadMask);
	RenderItem->StencilRef = &(this->StencilRef);

	//Component가 다른 Material로 변경하더라도 최신 값을 참조할 수 있도록 이중 포인터로 연결
	RenderItem->Material = &(this->Material);
}

void FPDecalComponent::Tick()
{
	__super::Tick();

	//이미 제거가 요청된 경우 더 이상 LifeTime을 갱신하지 않음
	if (bPendingDestroy) { return; }

	//비활성 Decal(Pool 에 반환된 Component 등)은 LifeTime · Opacity 계산이 필요 없음
	if (!bIsActive) { return; }

	FPGameTimer* GameTimer = static_cast<FPGameTimer*>(FPGameInstance::Get().GetGameTimer());

	ElapsedTime += GameTimer->DeltaTime();

	FinalOpacity = CalculateOpacity();

	if (LifeTime >= 0.0f && ElapsedTime >= LifeTime)
	{
		//RequestDestroy 호출 이후에는 이 Component가 delete되었을 수 있으므로 더 이상 멤버에 접근하지 않음
		RequestDestroy();
	}
}

void FPDecalComponent::SetMaterial(FPMaterialInterface* InMaterial)
{
	Material = InMaterial;
}

void FPDecalComponent::SetDecalSize(const FPVector3& InSize)
{
	DecalSize = InSize;
}

void FPDecalComponent::SetDecalColor(const FPVector4& InColor)
{
	DecalColor = InColor;
}

void FPDecalComponent::SetLifeTime(float InLifeTime)
{
	LifeTime = InLifeTime;
}

void FPDecalComponent::SetFadeInDuration(float InDuration)
{
	FadeInDuration = InDuration;
}

void FPDecalComponent::SetFadeOutDuration(float InDuration)
{
	FadeOutDuration = InDuration;
}

void FPDecalComponent::SetOpacity(float InOpacity)
{
	Opacity = InOpacity;
	FinalOpacity = CalculateOpacity();
}

void FPDecalComponent::SetProjectionAngleFade(float InMinFacing, float InMaxFacing)
{
	MinFacing = InMinFacing;
	MaxFacing = InMaxFacing;
}

void FPDecalComponent::SetStencilTest(bool bEnable)
{
	bStencilTest = bEnable;
}

void FPDecalComponent::SetStencilReadMask(uint8_t Mask)
{
	//ReadMask 가 0 이면 어떤 Stencil 값이든 통과하므로 의도하지 않은 사용으로 보고 무시함
	if (Mask == 0) { return; }
	StencilReadMask = Mask;
}

void FPDecalComponent::SetStencilRef(uint8_t Ref)
{
	StencilRef = Ref;
}

void FPDecalComponent::SetStencilMask(uint8_t Mask)
{
	if (Mask == 0) { return; }

	bStencilTest = true;
	StencilReadMask = Mask;
	StencilRef = Mask;
}

void FPDecalComponent::SetActive(bool bActive)
{
	bIsActive = bActive;
}

void FPDecalComponent::RequestDestroy()
{
	//중복 요청 방지
	if (bPendingDestroy) { return; }

	bPendingDestroy = true;
	SetActive(false);

	//RenderList에서 즉시 해제 (소멸자에서도 해제되지만, delete 이전에 명시적으로 먼저 해제함)
	FPDecalRenderProxyList* DecalRenderList = static_cast<FPDecalRenderProxyList*>(FPGameInstance::Get().GetDecalRenderList());
	DecalRenderList->UnregistRenderList(RenderItem);
	RenderItem = nullptr;

	FPActor* Owner = GetOwner();

	//Parent에 Attach되어 있었다면 Detach (SpawnDecalAtLocation으로 생성되어 Root로 쓰인 경우는 ParentComponent가 없어 영향 없음)
	DetachFromComponent();

	//이 Decal이 Owner Actor의 RootComponent였다면, Actor가 들고 있는 참조를 정리해 dangling을 방지
	//(Owner가 FPADecalActor라면 자신의 Tick에서 Root가 비었음을 감지해 스스로 World에서 제거를 요청함)
	if (Owner != nullptr)
	{
		Owner->ClearRootComponent(this);
	}

	delete this;
}

float FPDecalComponent::CalculateOpacity() const
{
	float FadeInFactor = (FadeInDuration > 0.0f) ? Clamp(ElapsedTime / FadeInDuration, 0.0f, 1.0f) : 1.0f;

	float FadeOutFactor = 1.0f;
	if (LifeTime >= 0.0f && FadeOutDuration > 0.0f)
	{
		FadeOutFactor = Clamp((LifeTime - ElapsedTime) / FadeOutDuration, 0.0f, 1.0f);
	}

	float FadeFactor = (FadeInFactor < FadeOutFactor) ? FadeInFactor : FadeOutFactor;

	return Opacity * FadeFactor;
}
