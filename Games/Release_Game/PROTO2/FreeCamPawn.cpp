#include "FreeCamPawn.h"
#include "ForestPearlEngine/FPCameraComponent.h"
#include <algorithm>
#include <cmath>

void FreeCamPawn::Initialize()
{
	Camera = new FPCameraComponent(this);
	Camera->SetupAttachment(RootComponent);
	Camera->SetActive(false);
}

void FreeCamPawn::ActivateFrom(FPCameraComponent* Source)
{
	SetActorLocation(Source->GetComponentLocation());
	SetActorRotation(Source->GetComponentRotation());
	Camera->SetFov(Source->GetFov());
	Camera->SetAspect(Source->GetAspect());
	Camera->SetZn(Source->GetZn());
	Camera->SetZf(Source->GetZf());
	Camera->SetProjectionMode(Source->GetProjectionMode());
	Camera->SetOrthoWidth(Source->GetOrthoWidth());
	Source->SetActive(false);
	if (Source->IsBloomOn()) Camera->BloomON();
	else Camera->BloomOFF();
	Camera->SetActive(true);
}

void FreeCamPawn::Deactivate()
{
	Camera->SetActive(false);
}

void FreeCamPawn::MoveCamera(const FPVector2& Left, const FPVector2& Right, float RealDelta)
{
	FPVector3 Rotation = GetActorRotation();
	Rotation.y += Right.x * 90.0f * RealDelta;
	Rotation.x = std::clamp(Rotation.x - Right.y * 90.0f * RealDelta, -89.0f, 89.0f);
	SetActorRotation(Rotation);

	const float Yaw = DegToRad(Rotation.y);
	const float Pitch = DegToRad(Rotation.x);
	const FPVector3 Forward(sinf(Yaw) * cosf(Pitch), -sinf(Pitch), cosf(Yaw) * cosf(Pitch));
	const FPVector3 Side(cosf(Yaw), 0.0f, -sinf(Yaw));
	RootComponent->AddWorldOffset((Forward * Left.y + Side * Left.x) * (30.0f * RealDelta));
}
