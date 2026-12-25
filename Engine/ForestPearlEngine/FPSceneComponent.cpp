#include "FPSceneComponent.h"
#include "Object/Actor.h"
#include <algorithm>
#include <iostream>

FPSceneComponent::FPSceneComponent(FPActor* Owner) : FPActorComponent(Owner)
{
}

FPSceneComponent::~FPSceneComponent()
{
	//부모가 계속 살아 있다면 부모의 ChildComponent 에서 자신을 뺌 (해제된 포인터가 남아 부모 소멸 때 다시 delete 되는 것을 막음)
	//  DetachFromComponent 와 달리 소멸 중에는 Transform 을 다시 계산하지 않음
	if (ParentComponent != nullptr)
	{
		auto& Siblings = ParentComponent->ChildComponent;
		Siblings.erase(std::remove(Siblings.begin(), Siblings.end(), this), Siblings.end());
		ParentComponent = nullptr;
	}

	//남아있는 하위 Component를 재귀적으로 정리
	//  자식 소멸자가 이 목록에서 스스로 빠지므로, 순회 중에 바뀌지 않게 목록을 먼저 비워서 가져옴
	std::vector<FPSceneComponent*> Children;
	Children.swap(ChildComponent);

	for (FPSceneComponent* Child : Children)
	{
		Child->ParentComponent = nullptr;

		//자식이 다른 Actor 의 RootComponent 라면 (예 : 배에 붙은 모델) 그 Actor 가 나중에 같은 Component 를 다시 delete 하지 않게 참조를 비움
		if (FPActor* ChildOwner = Child->GetOwner(); ChildOwner != nullptr)
		{
			ChildOwner->ClearRootComponent(Child);
		}

		delete Child;
	}
}

//Transform 직접 설정
void FPSceneComponent::SetRelativeLocation(FPVector3 Location)
{
	RelativeTransform.Location = Location;
	CalculateWorldTransform();
}

void FPSceneComponent::SetRelativeRotation(FPVector3 Rotation)
{
	RelativeTransform.Rotation = Rotation;
	RelativeTransform.QuaternionRotation = FromEuler(Rotate({ 0.0f, 0.0f, 0.0f, 1.0f }, Rotation));
	CalculateWorldTransform();
}

void FPSceneComponent::SetRelativeScale3D(FPVector3 Scale)
{
	RelativeTransform.Scale = Scale;
	CalculateWorldTransform();
}

void FPSceneComponent::SetWorldLocation(FPVector3 Location)
{
	WorldTransform.Location = Location;
	CalculateLocalTransform();
}

void FPSceneComponent::SetWorldRotation(FPVector3 Rotation)
{
	WorldTransform.Rotation = Rotation;
	WorldTransform.QuaternionRotation = FromEuler(Rotate({ 0.0f, 0.0f, 0.0f, 1.0f }, Rotation));
	CalculateLocalTransform();
}

void FPSceneComponent::SetWorldScale3D(FPVector3 Scale)
{
	WorldTransform.Scale = Scale;
	CalculateLocalTransform();
}

//Transform 변화 값 추가

void FPSceneComponent::AddRelativeLocation(FPVector3 Offset)
{
	FPVector3 RotatedOffset =
		Rotate(
			RelativeTransform.QuaternionRotation,
			Offset
		);

	RelativeTransform.Location = RelativeTransform.Location + RotatedOffset;

	//월드를 재계산
	CalculateWorldTransform();
}

void FPSceneComponent::AddRelativeRotation(FPVector3 Rotation)
{
	//부모 축 기준으로 Rotation 회전
	FPQuaternion DeltaQuat = FromEuler(Rotation);
	RelativeTransform.QuaternionRotation = (DeltaQuat * RelativeTransform.QuaternionRotation).Normalize();
	RelativeTransform.Rotation = RelativeTransform.QuaternionRotation.ToEuler();

	//월드를 재계산
	CalculateWorldTransform();
}

void FPSceneComponent::AddLocalOffset(FPVector3 Offset)
{

	RelativeTransform.Location = RelativeTransform.Location + Offset;
	//월드를 재계산
	CalculateWorldTransform();
}

void FPSceneComponent::AddLocalRotation(FPVector3 Rotation)
{
	FPQuaternion DeltaQuat = FromEuler(Rotation);
	FPQuaternion NewQuaternionRotation = RelativeTransform.QuaternionRotation * DeltaQuat;
	RelativeTransform.QuaternionRotation = NewQuaternionRotation.Normalize();
	RelativeTransform.Rotation = RelativeTransform.QuaternionRotation.ToEuler();

	//월드를 재계산
	CalculateWorldTransform();
}

//월드 기준 변화량 추가
void FPSceneComponent::AddWorldOffset(FPVector3 Offset)
{
	FPVector3 NewLocation = WorldTransform.Location + Offset;
	WorldTransform.Location = NewLocation;

	//부모 기준의 로컬 Location을 재계산
	CalculateLocalTransform();
}

void FPSceneComponent::AddWorldRotation(FPVector3 Rotation)
{
	FPQuaternion DeltaQuat = FromEuler(Rotation);
	FPQuaternion NewQuaternionRotation = DeltaQuat * WorldTransform.QuaternionRotation;
	WorldTransform.QuaternionRotation = NewQuaternionRotation.Normalize();
	WorldTransform.Rotation = WorldTransform.QuaternionRotation.ToEuler();

	//부모 기준의 로컬 Rotation을 재계산
	CalculateLocalTransform();
}

//Transform 정보 반환
FTransform FPSceneComponent::GetComponentTransform()
{
	return WorldTransform;
}

FPVector3 FPSceneComponent::GetComponentLocation()
{
	return WorldTransform.Location;
}

FPVector3 FPSceneComponent::GetComponentRotation()
{
	return WorldTransform.Rotation;
}

FPQuaternion FPSceneComponent::GetComponentQuat()
{
	return WorldTransform.QuaternionRotation;
}

FPVector3 FPSceneComponent::GetComponentScale()
{
	return WorldTransform.Scale;
}

//가장 최신의 BoundBox 정보를 가져옴 (즉시 재계산 후 반환)
FPBoxSphereBounds FPSceneComponent::GetBounds()
{
	UpdateBounds();

	return Bounds;
}

FPVector3 FPSceneComponent::GetForwardVector()
{
	return WorldTransform.Forward();
}

FPVector3 FPSceneComponent::GetRightVector()
{
	return WorldTransform.Right();
}

FPVector3 FPSceneComponent::GetUpVector()
{
	return WorldTransform.Up();
}

FPSceneComponent* FPSceneComponent::GetAttachmentRoot()
{
	if (this->ParentComponent == nullptr) return this;
	return this->ParentComponent->GetAttachmentRoot();
}

const std::vector<FPSceneComponent*>& FPSceneComponent::GetChildComponents() const
{
	return ChildComponent;
}

FTransform FPSceneComponent::GetSocketTransform(const std::string& SocketName) const
{
	//Socket을 사용하지 않거나 Socket이 없는 경우는 현재 컴포넌트의 Transform을 반환
	return WorldTransform;
}

FTransform FPSceneComponent::GetRelativeTransform()
{
	return RelativeTransform;
}

FPVector3 FPSceneComponent::GetRelativeLocation()
{
	return RelativeTransform.Location;
}

FPVector3 FPSceneComponent::GetRelativeRotation()
{
	return RelativeTransform.Rotation;
}

FPVector3 FPSceneComponent::GetRelativeScale3D()
{
	return RelativeTransform.Scale;
}

///////////////////////////////////////////////////////////////////
//
//	Transform 계산 분기, virtual 함수 이므로 필요에 따라 상속으로 변경 가능
//
void FPSceneComponent::CalculateTransformBranch()
{
	if (ParentComponent == nullptr)
	{
		WorldTransform = RelativeTransform;
		CalculateTransformMatrices();
	}
	else
	{
		CalculateWorldTransform();
	}
}

//Transform 행렬(Location/Rotation/Scale Matrix) 계산
void FPSceneComponent::CalculateTransformMatrices()
{
	RelativeTransform.LocationMatrix = MatrtixTranslation(RelativeTransform.Location);
	RelativeTransform.RotationMatrix = MatrixRotationQuaternion(RelativeTransform.QuaternionRotation);
	RelativeTransform.ScaleMatrix = MatrixScaling(RelativeTransform.Scale);

	WorldTransform.LocationMatrix = MatrtixTranslation(WorldTransform.Location);
	WorldTransform.RotationMatrix = MatrixRotationQuaternion(WorldTransform.QuaternionRotation);
	WorldTransform.ScaleMatrix = MatrixScaling(WorldTransform.Scale);
}

//Local Bounds 계산 (기본: 반지름 1 Box/Sphere), 파생 클래스에서 재정의하여 사용
FPBoxSphereBounds FPSceneComponent::CalculateBounds()
{
	return { FPVector3(0.0f, 0.0f, 0.0f), FPVector3(1.0f, 1.0f, 1.0f), 1.0f };
}

//Local Bounds를 World Transform으로 변환해 Bounds에 반영
void FPSceneComponent::UpdateBounds()
{
	FPBoxSphereBounds LocalBounds = CalculateBounds();

	FPMatrix WorldMatrix = WorldTransform.ScaleMatrix * WorldTransform.RotationMatrix * WorldTransform.LocationMatrix;

	Bounds = TransformBounds(LocalBounds, WorldMatrix);
}


//임시로 사용
void FPSceneComponent::Tick()
{
	//Transform 계산 분기, virtual 함수 이므로 필요에 따라 상속으로 변경 가능
	CalculateTransformBranch();

	for (size_t i = 0; i < ChildComponent.size();)
	{
		FPSceneComponent* Child = ChildComponent[i];
		Child->Tick();

		//Child 가 Tick 중에 삭제되었으면 같은 자리에 다음 자식이 와 있으므로 넘어가지 않음 (삭제된 Child 는 주소만 비교)
		if (i < ChildComponent.size() && ChildComponent[i] == Child) { ++i; }
	}
}

void FPSceneComponent::DestroyComponent()
{
	if (FPActor* ComponentOwner = GetOwner(); ComponentOwner != nullptr)
	{
		ComponentOwner->ClearRootComponent(this);
	}

	//부모의 목록에서 빠지는 것과 하위 Component 정리는 소멸자가 함
	delete this;
}

//컴포넌트 등록 및 해제
void FPSceneComponent::SetupAttachment(FPSceneComponent* Parent, std::string SocketName)
{
	DetachFromComponent();
	ParentComponent = Parent;
	ParentSocketName = SocketName;
	ParentComponent->AttachChildComponent(this);
	CalculateWorldTransform();
}

void FPSceneComponent::DetachFromComponent()
{
	if (ParentComponent == nullptr) return;
	ParentComponent->DetachChildComponent(this);
	ParentComponent = nullptr;
	ParentSocketName = "";
	CalculateLocalTransform();
}

//부모의 월드와 나의 로컬을 바탕으로 월드를 계산
void FPSceneComponent::CalculateWorldTransform()
{
	//자신이 Root Component인 경우
	if (ParentComponent == nullptr) { WorldTransform = RelativeTransform; CalculateTransformMatrices(); return; };

	//Socket을 가지고 있다면 Socket 위치까지 고려한 부모의 월드를 사용
	FTransform ParentWorldTransform = ParentComponent->GetSocketTransform(ParentSocketName);


	//Scale 계산 (부모 월드 스케일 * 로컬 스케일)
	CalculateWorldScale(ParentWorldTransform);

	//Rotation 계산 (부모 사원수 회전 * 로컬 사원수 회전)
	CalculateWorldRotation(ParentWorldTransform);

	//Location 계산 (부모 위치 + Rotate(부모 회전 사원수, (자식 위치 * 부모 크기)) 
	CalculateWorldLocation(ParentWorldTransform);

	CalculateTransformMatrices();
}

void FPSceneComponent::CalculateWorldScale(const FTransform& ParentWorldTransform)
{
	//Scale 계산 (부모 월드 스케일 * 로컬 스케일)
	WorldTransform.Scale = ParentWorldTransform.Scale * RelativeTransform.Scale;
}

void FPSceneComponent::CalculateWorldRotation(const FTransform& ParentWorldTransform)
{
	//Rotation 계산 (부모 사원수 회전 * 로컬 사원수 회전)
	WorldTransform.QuaternionRotation = (ParentWorldTransform.QuaternionRotation * RelativeTransform.QuaternionRotation).Normalize();
	WorldTransform.Rotation = WorldTransform.QuaternionRotation.ToEuler();

}

void FPSceneComponent::CalculateWorldLocation(const FTransform& ParentWorldTransform)
{
	//Location 계산 (부모 위치 + Rotate(부모 회전 사원수, (자식 위치 * 부모 크기)) 
	WorldTransform.Location = ParentWorldTransform.Location +
		Rotate(ParentWorldTransform.QuaternionRotation, (RelativeTransform.Location * ParentWorldTransform.Scale));
}

//부모의 월드와 나의 월드로 나의 로컬을 계산
void FPSceneComponent::CalculateLocalTransform()
{
	//자신이 Root Component인 경우
	if (ParentComponent == nullptr) { RelativeTransform = WorldTransform; CalculateTransformMatrices(); return; };

	//Socket을 가지고 있다면 Socket 위치까지 고려한 부모의 월드를 사용
	FTransform ParentWorldTransform = ParentComponent->GetSocketTransform(ParentSocketName);

	//부모의 월드 스케일 역
	FPVector3 ParentInverseScale = { 1 / ParentWorldTransform.Scale.x, 1 / ParentWorldTransform.Scale.y, 1 / ParentWorldTransform.Scale.z };

	//부모의 월드 회전 켤례 사원수
	FPQuaternion ParentConjugateRotation = Inverse(ParentWorldTransform.QuaternionRotation);

	//부모의 월드 이동 역
	FPVector3 ParentInverseLocation = Rotate(ParentConjugateRotation, -ParentWorldTransform.Location) * ParentInverseScale;

	//재계산된 로컬

	//스케일
	RelativeTransform.Scale = WorldTransform.Scale * ParentInverseScale;

	//회전
	RelativeTransform.QuaternionRotation = (ParentConjugateRotation * WorldTransform.QuaternionRotation).Normalize();
	RelativeTransform.Rotation = RelativeTransform.QuaternionRotation.ToEuler();

	// 이동
	FPVector3 ParentToWorldLocation =
		WorldTransform.Location - ParentWorldTransform.Location;

	RelativeTransform.Location =
		Rotate(
			ParentConjugateRotation,
			ParentToWorldLocation
		) * ParentInverseScale;

	CalculateTransformMatrices();
}

void FPSceneComponent::AttachChildComponent(FPSceneComponent* Child)
{
	ChildComponent.push_back(Child);
}

void FPSceneComponent::DetachChildComponent(FPSceneComponent* Child)
{
	auto It = std::find(ChildComponent.begin(), ChildComponent.end(), Child);

	if (It != ChildComponent.end())
	{
		
		std::cout << "Component erase" << "\n";
		ChildComponent.erase(It);
	}
	else
	{
		return;
	}
}