#include "FPSceneCaptureComponent2D.h"
#include "FPGameInstance.h"
#include <algorithm>

//Owner 생성 시점에 등록(기반 클래스 생성자에서 순수가상함수를 호출할 수 없어 파생 생성자에서 직접 호출)
FPSceneCaptureComponent2D::FPSceneCaptureComponent2D(FPActor* Owner) : FPSceneCaptureComponent(Owner)
{
	RegistSceneCaptureComponent();
}

FPSceneCaptureComponent2D::~FPSceneCaptureComponent2D()
{
	FPSceneCaptureRenderProxyList* SceneCaptureList = static_cast<FPSceneCaptureRenderProxyList*>(FPGameInstance::Get().GetSceneCaptureList());
	SceneCaptureList->UnregistRenderList(SceneCaptureItem);
}

//SceneCaptureComponent를 등록
void FPSceneCaptureComponent2D::RegistSceneCaptureComponent()
{
	FPSceneCaptureRenderProxyList* SceneCaptureList = static_cast<FPSceneCaptureRenderProxyList*>(FPGameInstance::Get().GetSceneCaptureList());
	SceneCaptureItem = SceneCaptureList->RegistRenderList();

	SceneCaptureItem->Location = &(this->WorldTransform.LocationMatrix);
	SceneCaptureItem->Rotation = &(this->WorldTransform.RotationMatrix);
	SceneCaptureItem->Scale = &(this->WorldTransform.ScaleMatrix);

	SceneCaptureItem->View = &(this->ViewMatrix);
	SceneCaptureItem->Projection = &(this->ProjectionMatrix);

	SceneCaptureItem->Active = &(this->Active);
	SceneCaptureItem->RenderTarget = &(this->RenderTarget);
	SceneCaptureItem->DepthStencil = &(this->DepthStencil);
	SceneCaptureItem->CaptureEveryFrame = &(this->CaptureEveryFrame);
	SceneCaptureItem->CaptureThisFrame = &(this->CaptureThisFrame);
	SceneCaptureItem->HiddenActors = &(this->HiddenActors);

	SceneCaptureItem->Fov = &(this->Fov);
	SceneCaptureItem->Aspect = &(this->Aspect);
	SceneCaptureItem->Zn = &(this->Zn);
	SceneCaptureItem->Zf = &(this->Zf);
	SceneCaptureItem->ProjectionMode = &(this->ProjectionMode);
	SceneCaptureItem->OrthoWidth = &(this->OrthoWidth);

	SceneCaptureItem->FrustumCullingSettings = &(this->FrustumCullingSettings);
}

void FPSceneCaptureComponent2D::SetActive(bool Active)
{
	this->Active = Active;
}

void FPSceneCaptureComponent2D::SetRenderTarget(std::string& RenderTarget)
{
	this->RenderTarget = RenderTarget;
}

void FPSceneCaptureComponent2D::SetDepthStencil(std::string& DepthStencil)
{
	this->DepthStencil = DepthStencil;
}

void FPSceneCaptureComponent2D::SetCaptureEveryFrame(bool Active)
{
	this->CaptureEveryFrame = Active;
	this->CaptureThisFrame = this->CaptureEveryFrame;
}

void FPSceneCaptureComponent2D::SetFov(float Fov)
{
	this->Fov = DegToRad(Fov);
}

void FPSceneCaptureComponent2D::SetAspect(float Aspect)
{
	this->Aspect = Aspect;
}

void FPSceneCaptureComponent2D::SetZn(float Zn)
{
	this->Zn = Zn;
}

void FPSceneCaptureComponent2D::SetZf(float Zf)
{
	this->Zf = Zf;
}

void FPSceneCaptureComponent2D::SetProjectionMode(FPProjectionMode Mode)
{
	this->ProjectionMode = Mode;
	RecalculateProjectionMatrix();
}

void FPSceneCaptureComponent2D::SetOrthoWidth(float OrthoWidth)
{
	this->OrthoWidth = OrthoWidth;
	RecalculateProjectionMatrix();
}

//호출 시 현재 프레임을 캡처
void FPSceneCaptureComponent2D::CaptureScene()
{
	this->CaptureThisFrame = true;
}

void FPSceneCaptureComponent2D::Tick()
{
	//View 행렬이 이번 프레임의 Transform 을 쓰도록 먼저 갱신
	CalculateTransformBranch();

	ViewMatrix = MatrtixTranslation(-WorldTransform.Location) * Transpose(WorldTransform.RotationMatrix);
	RecalculateProjectionMatrix();

	__super::Tick();
}

//HiddenActors 운용 함수
void FPSceneCaptureComponent2D::AddHiddenActor(FPActor* Acotr)
{
	HiddenActors.push_back(Acotr->GetName());
}

void FPSceneCaptureComponent2D::RemoveHiddenAcotr(FPActor* Actor)
{
	auto RawIt = std::find(HiddenActors.begin(), HiddenActors.end(), Actor->GetName());

	if (RawIt != HiddenActors.end())
	{
		HiddenActors.erase(RawIt);
	}
}

void FPSceneCaptureComponent2D::EmptyHiddenActor()
{
	HiddenActors.clear();
}

void FPSceneCaptureComponent2D::RecalculateProjectionMatrix()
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