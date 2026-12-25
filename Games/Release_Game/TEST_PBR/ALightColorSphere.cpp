#include "ALightColorSphere.h"
#include "ADirectionalLight.h"
#include "ForestPearlEngine/FPStaticMeshComponent.h"
#include "ForestPearlEngine/FPAssetManager.h"
#include "ForestPearlEngine/FPGameInstance.h"
#include "ForestPearlEngine/FPDirectionalLightComponent.h"
#include "ForestPearlEngine/Utility/FPGameplayStatics.h"
#include "ForestPearlEngine/Renderers/FPRenderingCommon.h"
#include "ForestPearlEngine/FPMaterialInterface.h"

void ALightColorSphere::Initialize()
{
	SphereMesh = new FPStaticMeshComponent(this, "Sphere_StaticMesh");
	SphereMesh->SetupAttachment(RootComponent);

	// 색은 매 Tick마다 빛의 LightColor로 덮어쓰므로, 여기서는 기본 PBRTestMaterial만 적용
	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
	SphereMesh->SetMaterial(AssetManager->MakeMaterial("PBRTestMaterial"));
}

void ALightColorSphere::BeginPlay()
{
	TargetLight = static_cast<ADirectionalLight*>(FPGameplayStatics::GetActorOfClass(GetWorld(), "ADirectionalLight"));
	SyncWithLight();
}

void ALightColorSphere::Tick()
{
	SyncWithLight();

	__super::Tick();
}

void ALightColorSphere::SyncWithLight()
{
	if (TargetLight == nullptr) return;

	FPDirectionalLightComponent* LightComponent = TargetLight->GetLightComponent();
	if (LightComponent == nullptr) return;

	// 빛 방향(단위벡터)의 반대쪽으로 DistanceMultiplier배 떨어진 위치로 이동
	FPVector3 Direction = LightComponent->GetDirection();
	FPVector3 MarkerLocation = TargetLight->GetActorLocation() + (Direction * -DistanceMultiplier);
	SetActorLocation(MarkerLocation);

	// 빛의 현재 색을 Sphere Material의 BaseColor에 그대로 반영
	FPVector4 LightColor = LightComponent->GetLightColor();
	SphereMesh->GetMaterial().SetParameter(FPShaderType::PS, "MaterialConstBuffer", "Material.BaseColor", LightColor);
}
