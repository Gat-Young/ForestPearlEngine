#include "ADecal.h"
#include "ForestPearlEngine/FPDecalComponent.h"
#include "ForestPearlEngine/FPGameInstance.h"
#include "ForestPearlEngine/FPAssetManager.h"
#include "ForestPearlEngine/FPWorld.h"
#include "ForestPearlEngine/FPGameTimer.h"
#include "ForestPearlEngine/InputValue.h"
#include "DecalBoxGizmoComponent.h"

void ADecal::Initialize()
{
	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
	FPMaterialInterface* DecalMaterial = AssetManager->MakeMaterial("TestDecalMaterial");

	DecalComponent = new FPDecalComponent(this);
	DecalComponent->SetupAttachment(RootComponent);

	DecalComponent->SetMaterial(DecalMaterial);

	// Local X : Width(World X), Local Y : Height(World Z), Local Z : Depth(World -Y, 투영 방향)
	// RootComponent의 Rotation(Pitch 90도)이 Local Z를 바닥을 향하도록(World -Y) 돌려줌
	FPVector3 DecalSize = { 60.0f, 60.0f, 80.0f };
	DecalComponent->SetDecalSize(DecalSize);
	DecalComponent->SetOpacity(1.0f);

	// Decal 투영 방향과 거의 평행한(Grazing) 면 - 예: Cube 옆면 - 은 Texture가 심하게 늘어나 보이므로
	// Facing 0.5~0.9 구간에서 Fade 아웃시켜 바닥처럼 투영 방향과 마주보는 면에만 선명하게 나타나게 함
	DecalComponent->SetProjectionAngleFade(0.5f, 0.9f);
	DecalComponent->SetActive(true);

	// [임시 디버그] Decal의 실제 투영 Box 범위를 노란 라인으로 표시
	DebugBoxGizmo = new DecalBoxGizmoComponent(this, "DecalDebugBox_Mesh", DecalSize);
	DebugBoxGizmo->SetupAttachment(DecalComponent);
}

void ADecal::BeginPlay()
{
}

void ADecal::Tick()
{
	__super::Tick();
}

void ADecal::Move(FInputValue Value)
{
	float Speed = 40.0f;
	float DeltaTime = GetWorld()->GetGameTimer()->DeltaTime();

	FPVector3 CurrentLocation = RootComponent->GetComponentLocation();

	FPVector3 NewLocation = CurrentLocation;
	NewLocation.x = Clamp(CurrentLocation.x + Value.X * Speed * DeltaTime, -MoveLimit, MoveLimit);
	NewLocation.z = Clamp(CurrentLocation.z + Value.Y * Speed * DeltaTime, -MoveLimit, MoveLimit);

	RootComponent->SetWorldLocation(NewLocation);
}
