#pragma once
#include "FPActorComponent.h"
#include "FTransform.h"

////////////////////////////////////////////////////////
//지오메트리 표현이 필요하지 않은 위치 기반 동작을 지원
//스피링 암, 카메라, 물리적 힘, 컨스트레인트, 오디오 등 포함
class FPSceneComponent : public FPActorComponent
{
	friend class FPWorld;
	friend class FPActor;

	private:
		bool bTraversingChildren = false;	//Tick 에서 ChildComponent 를 순회하는 중 (이때의 계층 변경은 오류)

		class FPWorld* GetOwnerWorld() const;

		//Tick 이 순회하는 계층 (World 에 등록된 Actor 의 RootComponent 아래) 에 속하는지
		bool IsInActiveTree() const;

		//Parent 아래에 붙일 수 있는지 (순환 참조는 IsAncestorOf 로 따로 검사)
		bool CanAttachTo(FPSceneComponent* Parent) const;
		bool IsAncestorOf(const FPSceneComponent* Component) const;

		//실제 계층 변경 (외부에서는 SetupAttachment · DetachFromComponent 를 사용)
		bool AttachImmediate(FPSceneComponent* Parent, const std::string& SocketName);
		void DetachImmediate();

		//자신과 하위 Component 의 Transform 갱신 (Tick 은 실행하지 않음)
		void UpdateTransformSubtree();

		//자신과 하위 Component 를 소멸 대기 상태로 만듦
		void MarkPendingDestroy();

		void ValidateHierarchyChange() const;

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

		//지연된 Attach 요청이 폐기되었을 때 호출 (부모가 먼저 소멸했거나 순환 참조 등)
		virtual void OnAttachmentRejected() {}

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

		//World Tick 중 Tick 순회 대상 계층을 바꾸는 요청은 Tick 이 끝난 뒤에 반영됨
		void SetupAttachment(FPSceneComponent* Parent, std::string SocketName = "");
		void DetachFromComponent();

		//현재 부모 (지연된 요청은 반영 전까지 기존 부모)
		FPSceneComponent* GetParentComponent() const { return ParentComponent; }

		//소멸 요청. Tick 중이면 Tick 이 끝난 뒤에 delete 됨. 호출 이후에는 이 Component 에 접근하지 않아야 함
		virtual void DestroyComponent() override;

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