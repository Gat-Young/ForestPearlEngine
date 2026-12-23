#pragma once
#include "FPSceneComponent.h"
#include <cstdint>

class FPMaterialInterface;
struct FPDecalRenderProxy;

////////////////////////////////////////////////////////////////////
//Screen Space Decal을 표현하는 Component
//기존 Mesh의 Vertex/Index/UV를 수정하지 않고 표면에 Material을 투영하기 위한 용도
//FPPrimitiveComponent를 상속하지 않으며 별도의 Mesh Resource를 소유하지 않음(공용 Cube 사용)
class FPDecalComponent : public FPSceneComponent
{
	protected:

		FPMaterialInterface* Material = nullptr;

		FPDecalRenderProxy* RenderItem = nullptr;

		bool bIsActive = false;
		bool bDestroyIfAttachRejected = false;

		void OnAttachmentRejected() override;

		//Local X : Projection Width, Local Y : Projection Height, Local Z : Projection Depth
		FPVector3 DecalSize = { 1.0f, 1.0f, 1.0f };

		FPVector4 DecalColor = { 1.0f, 1.0f, 1.0f, 1.0f };

		//LifeTime < 0 : 영구 유지, = 0 : 즉시 만료, > 0 : 지정 시간(초) 이후 제거
		float LifeTime = -1.0f;
		float ElapsedTime = 0.0f;

		float FadeInDuration = 0.0f;
		float FadeOutDuration = 0.0f;

		float Opacity = 1.0f;
		float FinalOpacity = 1.0f;

		//Projection Angle Fade 범위 (기본값은 동일한 값으로 두어 비활성화 상태로 유지)
		float MinFacing = 0.0f;
		float MaxFacing = 0.0f;

		//Stencil Test (DecalRenderPass 가 Hardware Stencil Test 로 처리하는 RenderState : GPU InstanceData · Shader 에는 전달되지 않음)
		//통과 조건 : (SceneStencil & StencilReadMask) == (StencilRef & StencilReadMask). 기본값은 비활성화 (일반 Decal 은 변경 없음)
		bool bStencilTest = false;
		uint8_t StencilReadMask = 0xFF;
		uint8_t StencilRef = 0;

	public:

		FPDecalComponent(FPActor* Owner);
		virtual ~FPDecalComponent() override;

		void Tick() override;

		//FPDecalRenderProxyList에 RenderItem을 등록/재등록하고 SetRenderItemData로 채움
		void RegistDecalRenderList();

		//RenderItem의 각 포인터 필드를 현재 멤버로 채움
		void SetRenderItemData();

		void SetMaterial(FPMaterialInterface* InMaterial);

		void SetDecalSize(const FPVector3& InSize);
		void SetDecalColor(const FPVector4& InColor);

		void SetLifeTime(float InLifeTime);

		void SetFadeInDuration(float InDuration);
		void SetFadeOutDuration(float InDuration);

		void SetOpacity(float InOpacity);

		//Geometry Normal과 Decal 투영 방향 사이의 각도(Facing)에 따른 Opacity Fade 범위를 지정
		//MinFacing >= MaxFacing이면 Fade를 적용하지 않음 (기본값)
		void SetProjectionAngleFade(float InMinFacing, float InMaxFacing);

		//Stencil Test 사용 여부 (기본 false)
		void SetStencilTest(bool bEnable);
		//Scene Stencil 에서 검사할 Bit 범위. 0 이면 항상 통과하는 조건이 되므로 무시함
		void SetStencilReadMask(uint8_t Mask);
		void SetStencilRef(uint8_t Ref);
		//Stencil Test 활성화 + StencilReadMask = StencilRef = Mask : 해당 Bit 가 기록된 영역(예 : Ocean 이 기록하는 Bit)에만 투영. Mask 가 0 이면 무시함
		void SetStencilMask(uint8_t Mask);

		bool GetStencilTest() const { return bStencilTest; }
		uint8_t GetStencilReadMask() const { return StencilReadMask; }
		uint8_t GetStencilRef() const { return StencilRef; }

		void SetActive(bool bActive);

		//LifeTime 만료 또는 외부 요청으로 제거를 수행
		//비활성화한 뒤 DestroyComponent 로 소멸을 요청함. Detach · Owner 의 Root 참조 정리 · RenderList 해제는 실제 소멸 때 수행
		//호출 이후에는 이 Component의 어떤 멤버에도 접근하지 않아야 함 (Tick 밖에서는 즉시 delete 됨)
		void RequestDestroy();

		//부모에 Attach 하지 못하면 스스로 소멸할지 여부 (SpawnDecalAttached 용)
		void SetDestroyIfAttachRejected(bool bDestroy) { bDestroyIfAttachRejected = bDestroy; }

		float CalculateOpacity() const;

		bool GetIsActive() const { return bIsActive; }
};
