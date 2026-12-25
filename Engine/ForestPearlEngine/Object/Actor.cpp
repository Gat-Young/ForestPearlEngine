#include "Actor.h"
#include "../FPSceneComponent.h"
#include "../Systems/InputSystem.h"
#include <typeinfo>

FPActor::FPActor()
{
    RootComponent = new FPSceneComponent(this);
}

//RootComponent는 Actor가 소유하므로 Actor 소멸 시 함께 제거함
//RootComponent의 하위 Component(ChildComponent)는 FPSceneComponent 소멸자에서 재귀적으로 정리됨
FPActor::~FPActor()
{
    //이 Actor 에 걸린 입력 바인딩을 모든 InputComponent 에서 해제 (소멸된 Actor 의 함수가 나중에 실행되지 않게 함)
    if (FPInputSystem* InputSystem = FPInputSystem::TryGet())
    {
        InputSystem->UnbindObject(this);
    }

    delete RootComponent;
}

//임시로 컴포넌트 Tick 수행
void FPActor::Tick()
{
    if (RootComponent != nullptr) RootComponent->Tick();
}

void FPActor::UpdateBounds()
{
    if (RootComponent == nullptr) { return; }

    Bounds = RootComponent->GetBounds();

    CombineChildBounds(RootComponent);
}

void FPActor::CombineChildBounds(FPSceneComponent* Component)
{
    for (FPSceneComponent* Child : Component->GetChildComponents())
    {
        Bounds = CombineBounds(Bounds, Child->GetBounds());
        CombineChildBounds(Child);
    }
}

FPBoxSphereBounds FPActor::GetBounds()
{
    UpdateBounds();
    return Bounds;
}

bool FPActor::AttachToComponent(FPSceneComponent* Parent, std::string SocketName)
{
    if (RootComponent == nullptr) return false;
    RootComponent->SetupAttachment(Parent, SocketName);
    return true;
}

bool FPActor::AttachToActor(FPActor* Parent, std::string SocketName)
{
    if (RootComponent == nullptr) return false;
    RootComponent->SetupAttachment(Parent->RootComponent, SocketName);
    return true;
}

bool FPActor::DetachFromActor()
{
    RootComponent->DetachFromComponent();
    return true;
}

void FPActor::ClearRootComponent(FPSceneComponent* Component)
{
    if (RootComponent == Component)
    {
        RootComponent = nullptr;
    }
}

bool FPActor::SetRootComponent(FPSceneComponent* Component)
{
    //Default SceneComponent 지우고 설정, 아니라면 교체
    if (RootComponent != nullptr && RootComponent != Component)
    {
        Component->SetWorldLocation(RootComponent->GetComponentLocation());
        Component->SetWorldRotation(RootComponent->GetComponentRotation());
        Component->SetWorldScale3D(RootComponent->GetComponentScale());

        if (typeid(*RootComponent) == typeid(FPSceneComponent))
        {
            //새 Root 가 기존 Root 의 하위라면 함께 지워지지 않게 먼저 분리
            if (Component->GetAttachmentRoot() == RootComponent) { Component->DetachFromComponent(); }
            delete(RootComponent);
        }
        else
        {
            Component->DetachFromComponent();
            RootComponent->SetupAttachment(Component);
        }
    }
    RootComponent = Component;
    return true;
}

void FPActor::SetActorLocation(FPVector3 Location)
{
    RootComponent->SetWorldLocation(Location);
}

void FPActor::SetActorRotation(FPVector3 Rotation)
{
    RootComponent->SetWorldRotation(Rotation);
}

void FPActor::SetActorScale3D(FPVector3 Scale)
{
    RootComponent->SetWorldScale3D(Scale);
}

FTransform FPActor::GetActorTransform()
{
    return RootComponent->GetComponentTransform();
}

FPVector3 FPActor::GetActorLocation()
{
    return RootComponent->GetComponentLocation();
}

FPVector3 FPActor::GetActorRotation()
{
    return RootComponent->GetComponentRotation();
}

FPVector3 FPActor::GetActorScale3D()
{
    return RootComponent->GetComponentScale();
}

FPVector3 FPActor::GetActorForwardVector()
{
    return RootComponent->GetForwardVector();
}

FPVector3 FPActor::GetActorRightVector()
{
    return RootComponent->GetRightVector();
}

FPVector3 FPActor::GetActorUpVector()
{
    return RootComponent->GetUpVector();
}
