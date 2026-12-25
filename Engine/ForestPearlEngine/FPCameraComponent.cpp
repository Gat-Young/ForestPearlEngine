#include "FPCameraComponent.h"
#include "FPGameInstance.h"
#include "FPGameProjectSetting.h"
#include "FPAssetManager.h"
#include "FPMaterialInterface.h"
#include <algorithm>
#include <cmath>
#include <iostream>


FPCameraComponent::FPCameraComponent(FPActor* Owner) : FPSceneComponent(Owner)
{
	FPGameProjectSetting* GameProjectSetting = static_cast<FPGameProjectSetting*>(FPGameInstance::Get().GetGameProjectSetting());
	this->Aspect = GameProjectSetting->GetDisplayAspect();
	RegistCamera();
}

FPCameraComponent::~FPCameraComponent()
{
	FPCameraRenderProxyList* CameraList = static_cast<FPCameraRenderProxyList*>(FPGameInstance::Get().GetCameraList());
	CameraList->UnregistRenderList(CamItem);

	//PostProcess Material 해제
	delete PostProcessMaterial;
	PostProcessMaterial = nullptr;

	//BloomComponent 해제 (BloomProxy 해제는 BloomComponent 소멸자에서 처리)
	delete BloomComponent;
	BloomComponent = nullptr;
}

void FPCameraComponent::RegistCamera()
{
	FPCameraRenderProxyList* CameraList = static_cast<FPCameraRenderProxyList*>(FPGameInstance::Get().GetCameraList());
	CamItem = CameraList->RegistRenderList();

	CamItem->Location = &(this->WorldTransform.LocationMatrix);
	CamItem->Rotation = &(this->WorldTransform.RotationMatrix);
	CamItem->Scale = &(this->WorldTransform.ScaleMatrix);

	CamItem->View = &(this->ViewMatrix);
	CamItem->Projection = &(this->ProjectionMatrix);

	CamItem->Active = &(this->Active);
	CamItem->PostProcessMaterial = &(this->PostProcessMaterial);

	CamItem->Fov = &(this->Fov);
	CamItem->Aspect = &(this->Aspect);
	CamItem->Zn = &(this->Zn);
	CamItem->Zf = &(this->Zf);
	CamItem->ProjectionMode = &(this->ProjectionMode);
	CamItem->OrthoWidth = &(this->OrthoWidth);

	CamItem->FrustumCullingSettings = &(this->FrustumCullingSettings);
}

void FPCameraComponent::Tick()
{
	//View 행렬이 이번 프레임의 Transform 을 쓰도록 먼저 갱신
	CalculateTransformBranch();

	//ViewMatrix = MatrixLookAtLH(WorldTransform.Location, LookAt, Up);

	ViewMatrix = MatrtixTranslation(-WorldTransform.Location) * Transpose(WorldTransform.RotationMatrix);
	RecalculateProjectionMatrix();

	__super::Tick();
}

void FPCameraComponent::BloomON()
{
	if (!BloomComponent)
	{
		//Camera의 Active 주소를 넘겨, Camera가 비활성인 동안에는 Bloom이 적용되지 않도록 함
		BloomComponent = new FPBloomComponent(Owner, &Active);
	}

	BloomComponent->SetEnabled(true);
}

void FPCameraComponent::BloomOFF()
{
	if (BloomComponent)
	{
		BloomComponent->SetEnabled(false);
	}
}

bool FPCameraComponent::IsBloomOn() const
{
	return BloomComponent && BloomComponent->IsEnabled();
}

void FPCameraComponent::SetPostProcessMaterial(std::string MaterialName)
{
	//기존 PostProcess Material 해제
	delete PostProcessMaterial;
	PostProcessMaterial = nullptr;

	if (MaterialName.empty()) return;

	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	//MakeMaterial은 없는 이름이면 DefaultMaterial로 대체하므로 이름을 먼저 확인
	if (!AssetManager->HasMaterialData(MaterialName))
	{
		std::cout << "PostProcess Material not loaded: " << MaterialName << "\n";
		return;
	}

	//Vertex Shader가 DefaultQuad2DVertexShader로 고정된 PostProcess용 Material 생성
	PostProcessMaterial = AssetManager->MakeMaterial(MaterialName, true);
}

FPMaterialInterface* FPCameraComponent::GetPostProcessMaterial() const
{
	return this->PostProcessMaterial;
}

void FPCameraComponent::RecalculateProjectionMatrix()
{
	if (ProjectionMode == Perspective)
	{
		ProjectionMatrix = MatrixPerspectiveFovLH(Fov, Aspect, Zn, Zf);
	}
	else
	{
		float HalfWidth = OrthoWidth * 0.5f;
		float HalfHeight = HalfWidth / Aspect;
		ProjectionMatrix = MatrixOrthographicOffCenterLH(-HalfWidth, HalfWidth, -HalfHeight, HalfHeight, Zn, Zf);
	}
}

void FPCameraComponent::SetFov(float FovDegree)
{
	this->Fov = DegToRad(FovDegree);
	RecalculateProjectionMatrix();
}

void FPCameraComponent::SetAspect(float InAspect)
{
	this->Aspect = InAspect;
	RecalculateProjectionMatrix();
}

void FPCameraComponent::SetZn(float InZn)
{
	this->Zn = InZn;
	RecalculateProjectionMatrix();
}

void FPCameraComponent::SetZf(float InZf)
{
	this->Zf = InZf;
	RecalculateProjectionMatrix();
}

void FPCameraComponent::SetOrthoWidth(float InOrthoWidth)
{
	this->OrthoWidth = InOrthoWidth;
	RecalculateProjectionMatrix();
}

void FPCameraComponent::SetProjectionMode(FPProjectionMode Mode)
{
	this->ProjectionMode = Mode;
	RecalculateProjectionMatrix();
}