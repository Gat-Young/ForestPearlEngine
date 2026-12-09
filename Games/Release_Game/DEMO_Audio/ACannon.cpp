#include "ACannon.h"
#include "ForestPearlEngine/FPStaticMeshComponent.h"
#include "ForestPearlEngine/FPAudioComponent.h"
#include "ForestPearlEngine/FPTextComponent.h"
#include "ForestPearlEngine/FPWorld.h"
#include "ForestPearlEngine/FPGameTimer.h"
#include <cstdlib>
#include <cmath>
#include <Windows.h>
#include <tchar.h>

void ACannon::Initialize()
{
	//시각적으로 확인할 수 있는 Cannon 몸체 (Root에 붙여서 좌우 이동을 그대로 따라감)
	CannonMesh = new FPStaticMeshComponent(this, "Cube_StaticMesh");
	CannonMesh->SetupAttachment(RootComponent);
	CannonMesh->SetRelativeScale3D(FPVector3{ 2.0f, 1.0f, 1.0f });

	//발사음(Cannon1/Cannon2) : Root에 붙이지 않고, Fire() 시점에 현재 위치로 직접 갱신
	FireAudio = new FPAudioComponent(this);
	FireAudio->SetSpatial(true);
	FireAudio->SetAudioRadius(10.0f);

	//Whoosh(발사체가 지나가는 소리) : Tick에서 매 프레임 위치를 직접 갱신
	WhooshAudio = new FPAudioComponent(this);
	WhooshAudio->SetSpatial(true);
	WhooshAudio->SetVolume(5.0f);

	//현재 Cannon 위치를 표시하는 TextComponent
	PositionText = new FPTextComponent();
	PositionText->SetTextData(&bAlwaysShowText, 10, 10, FPVector4{ 1.0f, 1.0f, 1.0f, 1.0f }, _T(""));
}

void ACannon::BeginPlay()
{
}

void ACannon::Tick()
{
	__super::Tick();

	float DeltaTime = GetWorld()->GetGameTimer()->DeltaTime();
	float CurrentX = GetActorLocation().x;

	//Whoosh 발사체 이동
	if (bWhooshActive)
	{
		WhooshX += WhooshDirection * WhooshSpeed * DeltaTime;

		FPVector3 WhooshLocation = GetActorLocation();
		WhooshLocation.x = WhooshX;
		WhooshAudio->SetWorldLocation(WhooshLocation);

		if (std::abs(WhooshX - WhooshStartX) >= WhooshMaxDistance)
		{
			WhooshAudio->Stop();
			bWhooshActive = false;
		}
	}

	//현재 위치 / 발사 방향 표시
	float FireDirection = CalculateFireDirection(CurrentX);
	TCHAR Text[128];
	_stprintf_s(
		Text,
		_T("Cannon X : %.2f   Fire Dir : %s%s"),
		CurrentX,
		(FireDirection > 0.0f) ? _T("->") : _T("<-"),
		bWhooshActive ? _T("   (Whoosh Flying)") : _T("")
	);
	PositionText->SetTextData(&bAlwaysShowText, 10, 10, FPVector4{ 1.0f, 1.0f, 1.0f, 1.0f }, Text);
}

void ACannon::Move(float Axis)
{
	float DeltaTime = GetWorld()->GetGameTimer()->DeltaTime();

	FPVector3 Location = GetActorLocation();
	Location.x += Axis * MoveSpeed * DeltaTime;

	if (Location.x < MoveRangeMin) Location.x = MoveRangeMin;
	if (Location.x > MoveRangeMax) Location.x = MoveRangeMax;

	SetActorLocation(Location);
}

void ACannon::Fire()
{
	FPVector3 CurrentLocation = GetActorLocation();

	//발사음(Cannon1 / Cannon2 중 랜덤) : 현재 Cannon 위치에서 재생
	FireAudio->SetWorldLocation(CurrentLocation);
	FireAudio->SetSound((std::rand() % 2 == 0) ? "Cannon1" : "Cannon2");
	FireAudio->Play();

	//발사 방향을 따라 날아가는 Whoosh 시작
	WhooshDirection = CalculateFireDirection(CurrentLocation.x);
	WhooshStartX = CurrentLocation.x;
	WhooshX = CurrentLocation.x;
	bWhooshActive = true;

	WhooshAudio->SetWorldLocation(CurrentLocation);
	WhooshAudio->SetSound("Cannon_Whoosh");
	WhooshAudio->Play();
}

float ACannon::CalculateFireDirection(float CurrentX) const
{
	//원점을 기준으로 반대편을 향해 발사 (x >= 0 이면 음의 방향, x < 0 이면 양의 방향)
	//=> 원점을 지나가는 순간(부호가 바뀌는 순간) 발사 방향도 자동으로 반대가 됨
	return (CurrentX >= 0.0f) ? -1.0f : 1.0f;
}
