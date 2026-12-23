#pragma once
#include "Object.h"
#include "../Define/FPMath.h"
#include <string>
#include <vector>

class FPSceneComponent;

class FPActor : public FPObject
{
	friend class FPWorld;
	friend class FPSceneComponent;

	private:
		bool bRegisteredToWorld = false;	//World 의 GameActorList 에 등록됨 (Tick 순회 대상)

		//부모에서 Detach 되었지만 RootComponent 가 아닌 Component : 이 Actor 가 계속 소유하고 소멸시 함께 정리함
		std::vector<FPSceneComponent*> DetachedComponents;

		void AddDetachedComponent(FPSceneComponent* Component);
		void RemoveDetachedComponent(FPSceneComponent* Component);

		//자신과 소속 Component 를 소멸 대기 상태로 만듦
		void MarkPendingDestroy();

	protected:
		bool bPendingDestroy = false;

		std::string ActorName = "";
		FPSceneComponent* RootComponent = nullptr;

		//Actor Bounds (RootComponent + 하위 모든 SceneComponent Bound를 합침)
		FPBoxSphereBounds Bounds{};

		void UpdateBounds();
		void CombineChildBounds(FPSceneComponent* Component);

	public :
		FPActor();
		virtual void Initialize() = 0;
		virtual void BeginPlay() = 0;

		//임시로 Component Tick 수행 반드시 __super로 실행 시킬 것
		virtual void Tick();

		virtual ~FPActor();

		virtual FPWorld* GetWorld() override final{ return Outer != nullptr ? Outer->GetWorld() : nullptr; }

		bool IsPendingDestroy() const { return bPendingDestroy; }

		bool AttachToComponent(FPSceneComponent* Parent, std::string SocketName = "");
		bool AttachToActor(FPActor* Parent, std::string SocketName = "");
		bool DetachFromActor();
		bool SetRootComponent(FPSceneComponent* Component);

		//현재 RootComponent 반환 (제거된 경우 nullptr일 수 있음)
		FPSceneComponent* GetRootComponent() const { return RootComponent; }

		//RootComponent가 스스로 소멸(self-delete)하는 경우, Actor가 들고 있는 dangling 참조를 정리하기 위해 호출
		//Component가 현재 RootComponent와 일치할 때만 nullptr로 비움 (삭제는 호출자의 책임)
		void ClearRootComponent(FPSceneComponent* Component);

		//이동 World
		void SetActorLocation(struct FPVector3 Location);
		void SetActorRotation(struct FPVector3 Rotation);
		void SetActorScale3D(struct FPVector3 Scale);

		//Transform 가져오기 World
		struct FTransform GetActorTransform();
		struct FPVector3 GetActorLocation();
		struct FPVector3 GetActorRotation();
		struct FPVector3 GetActorScale3D();

		//축 벡터 (RootComponent 기준, DX 기준 : Right +X, Up +Y, Forward +Z)
		struct FPVector3 GetActorForwardVector();
		struct FPVector3 GetActorRightVector();
		struct FPVector3 GetActorUpVector();

		//가장 최신의 Bounds 정보를 가져옴 (즉시 재계산)
		FPBoxSphereBounds GetBounds();

		//생성된 FPActor의 이름을 설정
		void SetActorName(std::string Name) { ActorName = Name; }
		//이름 가져오기
		std::string GetName() { return ActorName; }
};