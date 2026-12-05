#include "ASphere.h"
#include "ForestPearlEngine/FPStaticMeshComponent.h"
#include "ForestPearlEngine/FPAssetManager.h"
#include "ForestPearlEngine/FPGameInstance.h"
#include "ForestPearlEngine/InputValue.h"
#include "ForestPearlEngine/FPWorld.h"
#include "ForestPearlEngine/FPGameTimer.h"

void ASphere::Initialize()
{
	// Substance Painter로 제작된 텍스처 기반 PBR Sphere 모델로 교체 (BaseColor/Metallic/Roughness/AO/Normal 텍스처 전부 사용)
	SphereMesh = new FPStaticMeshComponent(this, "SubstanceSphere_StaticMesh");
	SphereMesh->SetupAttachment(RootComponent);

	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
	SphereMesh->SetMaterial(AssetManager->MakeMaterial("SubstanceSphereMaterial"));
}

void ASphere::BeginPlay()
{
}

void ASphere::Tick()
{
	__super::Tick();
}

void ASphere::Rotate(FInputValue Value)
{
	// T/G : X축(피치) 회전, F/H : Y축(요) 회전 — 위치는 그대로 두고 제자리에서만 회전
	float RotateSpeed = 90.0f;
	float DeltaTime = GetWorld()->GetGameTimer()->DeltaTime();

	float Pitch = Value.Y * RotateSpeed * DeltaTime;
	float Yaw = Value.X * RotateSpeed * DeltaTime;

	RootComponent->AddLocalRotation(FPVector3{ Pitch, Yaw, 0.0f });
}

void ASphere::ToggleModel(FInputValue Value)
{
	bUsingSubstanceModel = !bUsingSubstanceModel;

	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	if (bUsingSubstanceModel)
	{
		// 현재 모델 : Substance Painter 텍스처 기반 PBR Sphere (원본 반지름 약 0.5)
		SphereMesh->SetStaticMesh("SubstanceSphere_StaticMesh");
		SphereMesh->SetMaterial(AssetManager->MakeMaterial("SubstanceSphereMaterial"));
		SphereMesh->SetRelativeScale3D(FPVector3{ 1.0f, 1.0f, 1.0f });
	}
	else
	{
		// 일반 구 : 엔진 기본 Primitive Sphere(FBX 노드에 100배가 구워져 있어 반지름 50) + 편집용 PBRTestMaterial
		// Actor Scale은 SubstanceSphere 기준으로 맞춰져 있으므로, 두 모델의 눈에 보이는 크기가 비슷하도록
		// 컴포넌트 Relative Scale로 100배 차이(0.5 vs 50)를 보정
		SphereMesh->SetStaticMesh("Sphere_StaticMesh");
		SphereMesh->SetMaterial(AssetManager->MakeMaterial("PBRTestMaterial"));
		SphereMesh->SetRelativeScale3D(FPVector3{ 0.01f, 0.01f, 0.01f });
	}
}
