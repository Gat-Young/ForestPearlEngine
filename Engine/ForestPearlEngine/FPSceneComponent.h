#pragma once
#include "FPActorComponent.h"
#include "FTransform.h"

////////////////////////////////////////////////////////
//지오메트리 표현이 필요하지 않은 위치 기반 동작을 지원
//스피링 암, 카메라, 물리적 힘, 컨스트레인트, 오디오 등 포함
class FPSceneComponent : public FPActorComponent
{
	protected:
		FTransform WorldTransform;
		FTransform RelativeTransform;

		//BoundSphereBounds (기본 크기: 반지름 1)
		FPBoxSphereBounds Bounds = { FPVector3(0.0f, 0.0f, 0.0f), FPVector3(1.0f, 1.0f, 1.0f), 1.0f };
		
		FPSceneComponent* ParentComponent = nullptr;
		std::vector<FPSceneComponent*> ChildComponent;

		//Parent Socket
		//비어 있다면 Socket을 사용하지 않는 것
		std::string ParentSocketName = "";

		//월드 트랜스폼 계산
		void CalculateWorldTransform();
		void CalculateWorldScale(const FTransform& ParentWorldTransform);
		void CalculateWorldRotation(const FTransform& ParentWorldTransform);
		void CalculateWorldLocation(const FTransform& ParentWorldTransform);

		//로컬 트랜스폼 계산
		void CalculateLocalTransform();

		//Transform 행렬(Location/Rotation/Scale Matrix) 계산
		void CalculateTransformMatrices();

		void AttachChildComponent(FPSceneComponent* Child);
		void DetachChildComponent(FPSceneComponent* Child);

		//Tick에서 트랜스폼 계산을 위한 분기용 함수 (필요에 따라 상속한 컴포넌트에서 분기를 구현)
		virtual void CalculateTransformBranch();

		//Bounds 계산(Local) / 갱신(World로 변환해 Bounds에 반영), GetBounds 호출 시에만 처리
		virtual FPBoxSphereBounds CalculateBounds();
		virtual void UpdateBounds();

	public:
		FPSceneComponent(FPActor* Owner);

		//ChildComponent에 남아있는 하위 Component를 재귀적으로 delete (소유권을 가짐)
		//부모가 살아 있는 채로 소멸하면 부모의 ChildComponent 에서 스스로 빠짐. 자식이 다른 Actor 의 RootComponent 였다면 그 Actor 의 RootComponent 참조도 비움
		virtual ~FPSceneComponent();

		void SetupAttachment(FPSceneComponent* Parent, std::string SocketName = "");
		void DetachFromComponent();

		//하위 Component 와 함께 즉시 delete. Root 였다면 Owner 의 RootComponent 도 비움
		//자신의 Tick 중에 호출했다면 이후 멤버에 접근하지 말고 __super::Tick() 없이 바로 return 해야 함
		void DestroyComponent();

		//이동 시키기
		void SetRelativeLocation(FPVector3 Location);
		void SetRelativeRotation(FPVector3 Rotation);
		void SetRelativeScale3D(FPVector3 Scale);

		void SetWorldLocation(FPVector3 Location);
		void SetWorldRotation(FPVector3 Rotation);
		void SetWorldScale3D(FPVector3 Scale);

		//부모 기준 변화량 추가
		void AddRelativeLocation(FPVector3 Offset);
		void AddRelativeRotation(FPVector3 Rotation);

		//자신 기준 변화량 추가
		void AddLocalOffset(FPVector3 Offset);
		void AddLocalRotation(FPVector3 Rotation);

		//월드 기준 변화량 추가
		void AddWorldOffset(FPVector3 Offset);
		void AddWorldRotation(FPVector3 Rotation);

		//Transform 가져오기
		FTransform GetComponentTransform();
		FTransform GetRelativeTransform();
		//Relative
		FPVector3 GetRelativeLocation();
		FPVector3 GetRelativeRotation();
		FPVector3 GetRelativeScale3D();

		//World
		FPVector3 GetComponentLocation();
		FPVector3 GetComponentRotation();
		FPQuaternion GetComponentQuat();
		FPVector3 GetComponentScale();

		//가장 최신의 BoundBox(BoxSphereBounds) 정보를 가져옴 (즉시 재계산)
		FPBoxSphereBounds GetBounds();

		//축 벡터 (DX 기준 : Right +X, Up +Y, Forward +Z)
		FPVector3 GetForwardVector();
		FPVector3 GetRightVector();
		FPVector3 GetUpVector();

		//Root Component 찾기
		FPSceneComponent* GetAttachmentRoot();

		//Child Component 목록 반환
		const std::vector<FPSceneComponent*>& GetChildComponents() const;

		//Socekt
		virtual FTransform GetSocketTransform(const std::string& SocketName) const;

		//임시로 사용
		virtual void Tick();
};