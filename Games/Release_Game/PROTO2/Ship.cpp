#include "Ship.h"
#include "AOcean.h"
#include "KMCannon/ShipModel.h"
#include "KMCannon/TargetFire.h"
#include "KMCannon/ScreenFire.h"
#include "ForestPearlEngine/Utility/FPGameplayStatics.h"
#include "ForestPearlEngine/FPStaticMeshComponent.h"
#include "ForestPearlEngine/FPAController.h"
#include "ForestPearlEngine/FPWorld.h"
#include "ForestPearlEngine/Object/Components/InputComponent.h"
#include "ForestPearlEngine/InputValue.h"
#include "ForestPearlEngine/FPGameTimer.h"
#include "ForestPearlEngine/FPCameraComponent.h"
#include "ForestPearlEngine/FPSpringArmComponent.h"
#include "ForestPearlEngine/FPMaterialInterface.h"
#include "KMCannon/Input_Camera.h"
#include "KMCannon/Input_KMCannon.h"
#include "KMCannon/KMGameMode.h"
#include "KMCannon/KMSound.h"
#include <iostream>
#include <algorithm>

namespace
{
	// 키가 지금 눌려 있는지 (Windows 기본 함수, 좌우 Shift 구분 가능)
	bool IsKeyHeld(int VKey)
	{
		return (GetAsyncKeyState(VKey) & 0x8000) != 0;
	}

	// 왼쪽 Shift 만 확인 : 엔진 입력은 좌우 Shift 를 VK_SHIFT 하나로 저장해서 구분이 안 됨
	bool IsLShiftDown()
	{
		return IsKeyHeld(VK_LSHIFT);
	}
}

void Ship::ResetView(FInputValue Value)
{
	if (IsResultSequence()) return;
	ResetToStart();
}

void Ship::ResetShipToStart()
{
	// 배의 처음 위치·회전·크기 복원 (카메라 배치는 그대로)
	SetActorLocation(InitialShipTransform.Location);
	SetActorRotation(InitialShipTransform.Rotation);
	SetActorScale3D(InitialShipTransform.Scale);
	FollowShipYaw(0.0f, true);	// 배 방향이 처음으로 돌아갔으니 카메라도 바로
	ShipRoll = 0.0f;
	ShipPitch = 0.0f;
	bSailStopped = false;
	Volley.Cancel();
	if (ShipModel* Model = GetModel()) Model->SetDepthOffset(0.0f);
	Buoyancy.ResetMotion();
	Health.Reset();
}

void Ship::ResetToStart()
{
	ResetShipToStart();

	// 카메라의 처음 상대 배치와 거리 복원
	CameraPivot->SetRelativeLocation(InitialPivotLocation);
	SpringArm->SetRelativeLocation(InitialArmTransform.Location);
	SpringArm->SetRelativeRotation(InitialArmTransform.Rotation);
	SpringArm->SetRelativeScale3D(InitialArmTransform.Scale);
	SpringArm->TargetArmLength = InitialArmLength;
	CameraMode = ECameraMode::FirstPerson;	// 처음 배치 = 3인칭

	ClearCameraTurn();
	FollowShipYaw(0.0f, true);	// 카메라 회전을 지웠으니 다시 배 방향으로
}

// 카메라 요를 배 요 쪽으로 늦게 따라가게 (화살표 회전량 CameraYawOffset 은 그대로 위에 얹힘)
void Ship::FollowShipYaw(float DeltaTime, bool bSnap)
{
	if (GetController() == nullptr)
	{
		return;
	}
	float Diff = remainderf(GetActorRotation().y - CameraFollowYaw, 360.0f);	// 가까운 쪽 (-180 ~ 180)
	float Step = bSnap ? Diff : Diff * (1.0f - expf(-CameraFollowRate * DeltaTime));
	CameraFollowYaw += Step;
	AddControllerYawInput(Step);
}

void Ship::StopFollowShipYaw()
{
	float Yaw = GetActorRotation().y;
	CameraYawOffset += remainderf(CameraFollowYaw - Yaw, 360.0f);	// 컨트롤러 요는 그대로 → 화면 안 튐
	CameraFollowYaw = Yaw;
}

// S : 카메라 요(따라가기 + 화살표 회전량) 를 빠르게 배 정면으로. 다 오면 멈춤
void Ship::RecenterCamera(float DeltaTime)
{
	if (!bRecentering || GetController() == nullptr)
	{
		return;
	}
	StopFollowShipYaw();	// 남은 따라가기를 CameraYawOffset 하나로 모음 → 이것만 0 으로 줄이면 됨
	float Remain = remainderf(CameraYawOffset, 360.0f);
	float Step = (fabsf(Remain) < 0.1f) ? -Remain : -Remain * (1.0f - expf(-CameraRecenterRate * DeltaTime));
	AddControllerYawInput(Step);
	CameraYawOffset = Remain + Step;
	if (fabsf(CameraYawOffset) < 0.001f)
	{
		CameraYawOffset = 0.0f;
		bRecentering = false;
	}
}

// ← → 누르는 동안 목표 롤 쪽으로, W 누르는 동안 목표 피치 쪽으로, 놓으면 0 쪽으로 서서히. 모델만 기울어 카메라는 수평 유지
void Ship::UpdateRoll(float DeltaTime)
{
	float Target = -TurnInput * ShipRollMax;	// 도는 쪽 바깥으로 기욺
	TurnInput = 0.0f;							// 키를 놓으면 Move 가 안 불림 → 다음 프레임 목표 0
	ShipRoll += (Target - ShipRoll) * (1.0f - expf(-ShipRollRate * DeltaTime));

	float PitchTarget = bForwardInput ? ShipPitchMax : 0.0f;	// W : 앞머리 들림
	bForwardInput = false;
	ShipPitch += (PitchTarget - ShipPitch) * (1.0f - expf(-ShipPitchRate * DeltaTime));
}

// CameraMove에서 변경했던 컨트롤러 회전을 취소
void Ship::ClearCameraTurn()
{
	if (GetController() == nullptr)
	{
		return;
	}
	AddControllerYawInput(-CameraYawOffset);
	AddControllerPitchInput(-CameraPitchOffset);

	CameraYawOffset = 0.0f;
	CameraPitchOffset = 0.0f;
}

void Ship::SetCameraTurn(float Yaw, float Pitch)
{
	if (GetController() == nullptr)
	{
		return;
	}
	AddControllerYawInput(Yaw - CameraYawOffset);
	AddControllerPitchInput(Pitch - CameraPitchOffset);
	CameraYawOffset = Yaw;
	CameraPitchOffset = Pitch;
}

void Ship::AddCameraTurn(float YawDelta)
{
	if (GetController() == nullptr)
	{
		return;
	}
	AddControllerYawInput(YawDelta);
	CameraYawOffset += YawDelta;
}

void Ship::Initialize()
{
	//카메라 설정
	// 회전 중심 = CameraPivot 위치. SpringArm 은 그 자식으로 상대 위치 0 에 둠
	//   엔진 SpringArm 은 자기 상대 위치를 두 번 더함 (한 번은 카메라 회전을 따라 기울어짐) → 0 이면 영향 없음
	//   카메라 = CameraPivot − 카메라 앞방향 × TargetArmLength
	CameraPivot = new FPSceneComponent(this);
	CameraPivot->SetupAttachment(RootComponent);
	CameraPivot->SetRelativeLocation({ 0.0f, 8.0f, 0.0f });

	SpringArm = new FPSpringArmComponent(this);
	SpringArm->SetupAttachment(CameraPivot);
	SpringArm->SetRelativeLocation({ 0.0f, 0.0f, 0.0f });	// 꼭 0 (위 설명)
	SpringArm->SetRelativeRotation({ 12.0f, 0.f, 0.0f });
	SpringArm->TargetArmLength = 42.0f;
	ArmLengthMax = SpringArm->TargetArmLength + 100.f;	// 길어지는 한계 = 지금 길이
	//SpringArm->AddRelativeRotation({ 0.0f, -19.0f, 0.0f });

	// 시작 위치 = V+1 값 (V+1 ~ V+3 은 Ship.h CameraPresets / 배 종류 데이터 Camera)
	{ // V+2
		CameraPivot->SetRelativeLocation({ 0.0f, 12.0f, -19.0f });
		SpringArm->TargetArmLength = 14.0f;
		SpringArm->SetRelativeRotation({ 5.0f, 0.0f, 0.0f });
	}
	{ //V+1
		CameraPivot->SetRelativeLocation({ 0.0f, 9.0f, -19.0f });
		SpringArm->TargetArmLength = 3.0f;
		SpringArm->SetRelativeRotation({ -5.0f, 0.0f, 0.0f });
	}
	{ // V+3
		CameraPivot->SetRelativeLocation({ 0.0f, 8.0f, 0.0f });
		SpringArm->TargetArmLength = 42.0f;
		SpringArm->SetRelativeRotation({ 12.0f, 0.0f, 0.0f });
	}

	SpringArm->bUsePawnControlRotation = true;	// ★ 컨트롤러 회전(화살표 → CameraMove) 을 따라 돎. 없으면 회전 키가 안 먹음

	PlayerCamera = new FPCameraComponent(this);
	PlayerCamera->SetupAttachment(SpringArm);
	PlayerCamera->BloomON();	//메인 카메라 Bloom 활성화 (BloomComponent 생성)
	PlayerCamera->SetPostProcessMaterial("Cinema_Letterbox_Material");	//영화 같은 위 · 아래 검정 Letterbox (Margin 은 SetLetterboxMargin 으로 조절)

	Aim.Init(this, RootComponent);	//타겟 구슬 4개 (배 자식, 회전은 안 따라감)
	Shake.Init(PlayerCamera);	//카메라 흔들림 (쏠 때 · 맞을 때)

	FPAController* Controller = GetWorld()->GetController(0);

	if (Controller == nullptr)
		return;

	Controller->GetInputComponent().BindMethod("IA_SetMoveTriangel", this, EKeyState::Pressed, &Ship::Move);

	Input_Camera::Setup(Controller->GetInputComponent(), this);	//카메라 키 등록 + 연결 (화살표 · 휠 · 오른Shift + T · F9)
	Input_KMCannon::Setup(Controller->GetInputComponent(), this, &Ship::CannonInput);	//대포 키 등록 + 연결 (Enter + 1 ~ 6)
	Weapons.Init(GetWorld());
	Controller->Possess(this);
}

void Ship::SetLetterboxMargin(float Margin)
{
	if (PlayerCamera == nullptr) return;

	FPMaterialInterface* PostProcess = PlayerCamera->GetPostProcessMaterial();
	if (PostProcess == nullptr) return;

	//셰이더에서도 saturate 하지만 값 자체를 0 ~ 1 로 유지
	PostProcess->SetParameter(FPShaderType::PS, "LetterboxConstBuffer", "Margin", std::clamp(Margin, 0.0f, 1.0f));
}

void Ship::BeginPlay()
{
	InitialShipTransform = GetActorTransform();
	InitialPivotLocation = CameraPivot->GetRelativeLocation();
	InitialArmTransform = SpringArm->GetRelativeTransform();
	InitialArmLength = SpringArm->TargetArmLength;

	CameraYawOffset = 0.0f;
	CameraPitchOffset = 0.0f;
	CameraFollowYaw = GetActorRotation().y;

	//부력 : 수면은 AOcean 의 Material 을 받음 (부력 설정은 아래 모델 선택 때 OnShipModelChanged 가 넘김)
	Buoyancy.SetOceanMaterial(AOcean::FindOceanMaterial(GetWorld()));

	//배 모델 : 모든 종류를 만들어 RootComponent 에 붙이고 첫 종류를 고름
	InitializeShipModels();
}

void Ship::InitializeShipModels()
{
	if (!Models.empty()) return;

	CurrentModelIndex = -1;

	//등록한 모든 종류를 미리 만들어 붙임 (이름 "<주인>_<Id>"). 앞 방향 = 배 기준 180°
	for (const FShipType* Type : ShipModel::GetShipTypes())
	{
		ShipModel* NewModel = static_cast<ShipModel*>(GetWorld()->SpawnActor(Type->ClassName, GetName() + "_" + Type->Id));
		if (NewModel == nullptr)
		{
			std::cout << "[Ship] spawn failed : " << Type->ClassName << std::endl;
			continue;
		}
		NewModel->Setup(this, this, { 0.0f, 0.0f, 0.0f }, 180.0f);
		Models.push_back(NewModel);
	}
	if (Models.empty())
	{
		std::cout << "[Ship] no ship types registered" << std::endl;
		return;
	}

	CurrentModelIndex = 0;
	ApplyShipModelVisibility();
	OnShipModelChanged();
}

void Ship::ApplyShipModelVisibility()
{
	for (int i = 0; i < static_cast<int>(Models.size()); ++i)
	{
		const bool bShown = (i == CurrentModelIndex);
		if (Models[i]->IsShown() != bShown)
			Models[i]->SetShown(bShown);
	}
}

void Ship::OnShipModelChanged()
{
	ShipModel* Model = GetModel();
	if (Model == nullptr)
	{
		Buoyancy.ClearBuoyancyPoints();
		return;
	}

	SetCameraPresets(Model->GetCamera());	//V+숫자 위치표 (비면 Ship 기본값 그대로)

	//현재 모델의 부력 설정을 넘기고 물리 상태를 초기화 (숨은 모델은 설정을 덮어쓰지 않음)
	Model->SetupBuoyancy(Buoyancy);
}

bool Ship::SetShipType(const std::string& Id)
{
	for (int i = 0; i < static_cast<int>(Models.size()); ++i)
	{
		if (Models[i]->GetShipType() != Id) continue;

		if (CurrentModelIndex != i)
		{
			CurrentModelIndex = i;
			ApplyShipModelVisibility();
			OnShipModelChanged();
		}
		return true;
	}
	std::cout << "[Ship] unknown ship type : " << Id << std::endl;
	return false;
}

void Ship::NextShipType(int Direction)
{
	const int Count = static_cast<int>(Models.size());
	if (Count == 0) return;

	const int NextIndex = ((CurrentModelIndex + Direction) % Count + Count) % Count;
	if (NextIndex == CurrentModelIndex) return;

	CurrentModelIndex = NextIndex;
	ApplyShipModelVisibility();
	OnShipModelChanged();
}

void Ship::UpdateBuoyancy()
{
	ShipModel* Model = GetModel();
	if (Model == nullptr) return;

	const auto* Timer = GetWorld()->GetGameTimer();
	float HeightChange = 0.0f;
	FPVector3 BuoyancyRotation{ 0.0f, 0.0f, 0.0f };
	if (Buoyancy.CalculateBuoyancy(Timer->TotalTime(), Timer->DeltaTime(), BuoyancyRotation, HeightChange))
		RootComponent->AddWorldOffset({ 0.0f, HeightChange, 0.0f });

	//계산이 실패해도 (수면 없음) 조향 기울기는 적용함
	Model->ApplyBuoyancyTilt(ShipRoll, ShipPitch, BuoyancyRotation);
}

bool Ship::IsResultSequence()
{
	const auto* Mode = dynamic_cast<KMGameMode*>(GetWorld()->GetAuthGameMode());
	return Mode != nullptr && Mode->GetState().Phase == EPhase::Result;
}

void Ship::Tick()
{
	//설정창 (일시정지) : 키 확인 (X · V · 화살표 · 조준 등) 과 움직임 모두 건너뜀
	if (KMGameMode* GM = dynamic_cast<KMGameMode*>(GetWorld()->GetAuthGameMode()); GM != nullptr && GM->IsPaused())
	{
		__super::Tick();
		return;
	}

	float mov = 180.0f * GetWorld()->GetGameTimer()->DeltaTime();
	//RootComponent->AddLocalRotation(FPVector3{ 0.0f, -mov, 0.0f });

	if (IsResultSequence())
	{
		Volley.Cancel();
		if (bVolleySound)
		{
			if (auto* Sound = static_cast<KMSound*>(FPGameplayStatics::GetActorOfClass(GetWorld(), "KMSound")))
				Sound->StopPlayerFireRand();
			bVolleySound = false;
		}
		const float DeltaTime = GetWorld()->GetGameTimer()->DeltaTime();
		UpdateRoll(DeltaTime);
		Shake.Update(DeltaTime);
		UpdateBuoyancy();
		__super::Tick();
		return;
	}

	AdjustPivot(GetWorld()->GetGameTimer()->DeltaTime());
	FollowShipYaw(GetWorld()->GetGameTimer()->DeltaTime());
	RecenterCamera(GetWorld()->GetGameTimer()->DeltaTime());
	UpdateRoll(GetWorld()->GetGameTimer()->DeltaTime());
	UpdateShipSwitch();
	UpdateCameraSave();
	{
		FPVector3 Cam = PlayerCamera->GetComponentLocation();
		Aim.Update(GetWorld()->GetGameTimer()->DeltaTime(), Cam, CameraPivot->GetComponentLocation() - Cam);
	}
	if (ShipModel* Model = GetModel())	//순차 발사 : 남은 포를 간격마다
	{
		int Shot = Volley.Update(*Model, GetWorld()->GetGameTimer()->DeltaTime());
		if (Shot > 0)
		{
			Shake.OnFire();
			if (KMGameMode* GM = dynamic_cast<KMGameMode*>(GetWorld()->GetAuthGameMode())) GM->OnShot(Shot);
		}
		if (bVolleySound && !Volley.IsFiring())	//다 쏨 → 소리 줄여서 끔
		{
			if (KMSound* Sound = static_cast<KMSound*>(FPGameplayStatics::GetActorOfClass(GetWorld(), "KMSound"))) Sound->StopPlayerFireRand();
			bVolleySound = false;
		}
	}
	Shake.Update(GetWorld()->GetGameTimer()->DeltaTime());

	// 항해 : 배 앞방향으로 (모델 앞 = +Z 기준. 뒤로 가면 부호 바꾸기)
	//  X : 정지 상태 (W 누르면 Move 에서 풀림)
	if (IsKeyHeld('X'))
	{
		bSailStopped = true;
	}
	if (SailSpeed > 0.0f && !bSailStopped)
	{
		float Yaw = GetActorRotation().y * 3.14159265f / 180.0f;
		FPVector3 Forward(sinf(Yaw), 0.0f, cosf(Yaw));
		RootComponent->AddWorldOffset(Forward * (SailSpeed * GetWorld()->GetGameTimer()->DeltaTime()));
	}

	UpdateBuoyancy();
	if (ShipModel* Model = GetModel()) Model->ApplyHitRock();	//근처 착수 파도 흔들림 (부력 뒤에 모양으로만)

	__super::Tick();
}

void Ship::UpdateShipSwitch()
{
	// ← → 는 카메라 입력(Pressed)이라 매 프레임 들어옴 → 여기서 "막 눌린 순간" 만 잡음
	int Dir = 0;
	if (IsLShiftDown())
	{
		if (IsKeyHeld(VK_RIGHT)) Dir = +1;
		else if (IsKeyHeld(VK_LEFT)) Dir = -1;
	}
	bool bPrev = bShipSwitchHeld;
	bShipSwitchHeld = (Dir != 0);
	if (Dir == 0 || bPrev || GetModel() == nullptr)
		return;

	// 타이틀(로비)에서만 (GameMode 없는 레벨은 항상 허용)
	KMGameMode* Mode = dynamic_cast<KMGameMode*>(GetWorld()->GetAuthGameMode());
	EPhase Phase = Mode != nullptr ? Mode->GetState().Phase : EPhase::Lobby;
	if (Phase != EPhase::Lobby)
		return;

	NextShipType(Dir);	// 메쉬 · 포구 · 카메라 값 함께 바뀜 (배 종류마다 ShipModel 자식 Actor 가 따로 있어 보이는 것을 바꿈)
	std::cout << "[Ship] ship type : " << GetModel()->GetShipType() << std::endl;
}

void Ship::UpdateCameraSave()
{
	bool bPrev = bCameraSaveHeld;
	bCameraSaveHeld = IsKeyHeld(VK_RSHIFT) && IsKeyHeld('V');
	ShipModel* Model = GetModel();
	if (!bCameraSaveHeld || bPrev || Model == nullptr)
		return;
	if (CurrentPreset < 0 || CurrentPreset >= static_cast<int>(CameraPresets.size()))
		return;

	// 길이 · 회전 중심 · 위아래 기울기(x) 만 지금 값으로. 좌우(y) · 롤(z) 은 화살표로 잠깐 돌린 값이 섞이므로 원래 값 유지
	FCameraPreset Now = GetCamera();
	FCameraPreset& Slot = CameraPresets[CurrentPreset];
	Slot.ArmLength = Now.ArmLength;
	Slot.Pivot = Now.Pivot;
	Slot.Rotation.x = Now.Rotation.x;

	Model->SaveCameraPresets(CameraPresets);
	std::cout << "[Ship] camera saved : " << Model->GetShipType() << " V+" << (CurrentPreset + 1) << std::endl;
}

void Ship::Move(FInputValue Value)
{
	// 왼Ctrl 누르는 동안엔 W A S D 가 회전 중심 조정용 (Ship::AdjustPivot) → 배 안 움직임
	if (IsKeyHeld(VK_LCONTROL))
	{
		return;
	}
	// 조준 중(타겟 · 혼합 모드 + 왼Shift)엔 W A S D 가 타겟 이동 (PlayerAim) → 배 안 움직임
	if (Aim.IsAiming() || IsResultSequence())
	{
		return;
	}
	// 상태 표에서 이동 막은 상태 (결과 · 귀환)
	KMGameMode* Mode = dynamic_cast<KMGameMode*>(GetWorld()->GetAuthGameMode());
	if (Mode != nullptr && !Mode->CanMove())
	{
		TurnInput = 0.0f;
		return;
	}

	//std::cout << "Actor Move [ " << GetActorLocation().x << " : " << GetActorLocation().y << " : " << GetActorLocation().z << " ]\n";
	float DeltaTime = GetWorld()->GetGameTimer()->DeltaTime();

	// A D : 배 요 회전 (D = 오른쪽으로). 카메라는 Tick 의 FollowShipYaw 가 늦게 따라감
	FPVector3 Rot = GetActorRotation();
	Rot.y += Value.X * ShipTurnSpeed * DeltaTime;
	SetActorRotation(Rot);
	TurnInput = Value.X;	// 롤 : Tick 의 UpdateRoll

	// Z : 카메라를 빠르게 배 정면으로 (Tick 의 RecenterCamera). 배는 뒤로 안 감
	if (Value.Y < 0.0f)
	{
		bRecentering = true;
		return;
	}

	// W : 배 앞방향으로 앞 (항해와 같은 앞 = +Z 기준). 정지 상태면 다시 자동 항해
	if (Value.Y > 0.0f)
	{
		bSailStopped = false;
		bForwardInput = true;	// 피치 : Tick 의 UpdateRoll
	}
	float Yaw = Rot.y * 3.14159265f / 180.0f;
	FPVector3 Forward(sinf(Yaw), 0.0f, cosf(Yaw));
	float mov = 10.0f;
	RootComponent->AddWorldOffset(Forward * (Value.Y * mov * DeltaTime));
}

void Ship::CameraMove(FInputValue value)
{
	// 왼Shift 누른 채 ↑↓ : 카메라를 돌리지 않고 스프링암 길이만 조절 (← → 는 배 바꾸기 = UpdateShipSwitch, 여기선 무시)
	if (IsLShiftDown())
	{
		// ↑ = Value.Y +1 → 짧아짐 / ↓ = -1 → 길어짐
		AddArmLength(-value.Y * ArmZoomSpeed * GetWorld()->GetGameTimer()->DeltaTime());
		return;
	}

	FPAController* Controller = GetController();

	std::cout << "PlayerController Rotation [ " << Controller->GetActorRotation().x << " : " << Controller->GetActorRotation().y << " : " << Controller->GetActorRotation().z << " ]\n";
	std::cout << "SprtingArm Rotation [ " << SpringArm->GetComponentRotation().x << " : " << SpringArm->GetComponentRotation().y << " : " << SpringArm->GetComponentRotation().z << " ]\n";
	std::cout << "Actor Rotation [ " << GetActorRotation().x << " : " << GetActorRotation().y << " : " << GetActorRotation().z << " ]\n";
	std::cout << "SpringArm Length [ " << SpringArm->TargetArmLength << " ]" << "\n";
	std::cout << "SpringArm Location [ " << SpringArm->GetComponentLocation().x << " : " << SpringArm->GetComponentLocation().y << " : " << SpringArm->GetComponentLocation().z << " ]" << "\n";
	std::cout << "Input [ " << value.X << " : " << value.Y << " ]\n";

	float mov = 50.0f;
	float DeltaTime = GetWorld()->GetGameTimer()->DeltaTime();
	TurnCamera(value.X * mov * DeltaTime, value.Y * mov * DeltaTime);
}

void Ship::CameraMouseLook(FInputValue Value)
{
	// ; 로 고름 : 기본 = 그냥 움직여도 회전 / 켜면 오른쪽 버튼 누른 동안만
	if (bMouseLookNeedsRButton && !IsKeyHeld(VK_RBUTTON))
	{
		return;
	}

	// Value = 이번 이벤트 픽셀 이동 (오른쪽 +, 아래 +). 마우스 위로 = ↑ 와 같은 쪽
	TurnCamera(Value.X * MouseLookSpeed, -Value.Y * MouseLookSpeed);
}

void Ship::ToggleMouseLookButton(FInputValue Value)
{
	bMouseLookNeedsRButton = !bMouseLookNeedsRButton;
	std::cout << "MouseLook : " << (bMouseLookNeedsRButton ? "오른쪽 버튼 누른 채" : "항상") << "\n";
}

void Ship::TurnCamera(float move_x, float move_y)
{
	// 1인칭은 "고개 돌리기" 라서 3인칭(궤도)과 방향이 반대
	// 조준 중엔 카메라 고정 (화살표 · 마우스 모두 여기로 옴)
	if (Aim.IsAiming() || IsResultSequence())
	{
		return;
	}

	float TurnSign = CameraTurnSign[static_cast<int>(CameraMode)];
	float YawDelta = -move_x * TurnSign;
	float PitchDelta = move_y * TurnSign;
	//위아래 제한 : 0 = 수평 (물밑으로 안 내려감) ~ 89 = 거의 바로 위에서 내려다봄 (90 은 오일러 각이 뒤집혀서 1 뺌)
	float Down = SpringArm->GetRelativeTransform().Rotation.x + CameraPitchOffset;	//누적값으로 계산 (월드 오일러 각은 90 도 근처에서 뒤집혀서 못 씀)
	PitchDelta = std::clamp(Down + PitchDelta, (std::min)(0.0f, Down), (std::max)(89.0f, Down)) - Down;	//이미 밖이면 더 나가는 것만 막음 (튀지 않게)

	// ← → · 마우스 좌우 : 사용자 회전이 우선 → 배 정면으로 따라가던 것 멈춤
	if (move_x != 0.0f)
	{
		StopFollowShipYaw();
		bRecentering = false;	// Z 로 돌아오던 것도 멈춤
	}

	AddControllerYawInput(YawDelta);
	AddControllerPitchInput(PitchDelta);

	CameraYawOffset += YawDelta;
	CameraPitchOffset += PitchDelta;
}

void Ship::CameraZoom(FInputValue Value)
{
	std::cout << "CameraZoom : " << Value.X << " : " << Value.Y << "\n";
	float mov = 30.0f;
	float mov_size = Value.Y * mov * (GetWorld()->GetGameTimer()->DeltaTime());
	AddArmLength(mov_size);
}

float Ship::GetArmLength() const
{
	return SpringArm->TargetArmLength;
}

FPVector3 Ship::GetPivotLocation() const
{
	return CameraPivot->GetRelativeLocation();
}

void Ship::AddArmLength(float Delta)
{
	if (IsResultSequence()) return;
	SpringArm->TargetArmLength = std::clamp(SpringArm->TargetArmLength + Delta, ArmLengthMin, ArmLengthMax);
}

void Ship::AdjustPivot(float DeltaTime)
{
	if (IsKeyHeld(VK_LCONTROL) == false)
	{
		return;
	}

	// 키 한 쌍 → -1 / 0 / +1
	auto Axis = [](int PlusKey, int MinusKey)
		{
			return (IsKeyHeld(PlusKey) ? 1.0f : 0.0f) - (IsKeyHeld(MinusKey) ? 1.0f : 0.0f);
		};

	float Step = PivotMoveSpeed * DeltaTime;
	FPVector3 Pivot = CameraPivot->GetRelativeLocation();
	Pivot.x += Axis('D', 'A') * Step;	// 증가 / 감소 (좌우)  //Pivot.x += Axis('Q', 'A') * Step;	// Q 증가 / A 감소 (좌우)
	Pivot.y += Axis('W', 'S') * Step;	// 올림 / 내림 (높이)
	Pivot.z += Axis('E', 'Q') * Step;	// 증가 / 감소 (앞뒤)  //Pivot.z += Axis('E', 'D') * Step;	// E 증가 / D 감소 (앞뒤)

	CameraPivot->SetRelativeLocation(Pivot);
}
void Ship::ToggleCameraMode(FInputValue Value)
{
	if (IsResultSequence()) return;
	// 오른Shift + T 일 때만 (T 만 누르면 무시)
	if (!IsKeyHeld(VK_RSHIFT))
	{
		return;
	}
	// 모드만 바꿈 (화살표 회전 방향 · V + 숫자 위치 표가 바뀜). 카메라 위치는 V + 숫자 로
	CameraMode = (CameraMode == ECameraMode::ThirdPerson) ? ECameraMode::FirstPerson : ECameraMode::ThirdPerson;
}

bool Ship::SelectCameraPreset()
{
	if (IsKeyHeld('V') == false)
	{
		return false;
	}

	const int Count = static_cast<int>(CameraPresets.size());
	for (int i = 0; i < Count; ++i)
	{
		if (IsKeyHeld('1' + i))
		{
			ApplyCameraPreset(i);
			break;
		}
	}
	return true;	// V 누른 채 숫자 = 카메라 키 (표에 없는 숫자여도 대포는 안 쏨)
}

void Ship::ApplyCameraPreset(int Index)
{
	if (Index < 0 || Index >= static_cast<int>(CameraPresets.size()))
	{
		return;
	}

	CurrentPreset = Index;
	ApplyCamera(CameraPresets[Index]);
}

void Ship::ApplyCamera(const FCameraPreset& Preset)
{
	SpringArm->TargetArmLength = std::clamp(Preset.ArmLength, ArmLengthMin, ArmLengthMax);
	CameraPivot->SetRelativeLocation(Preset.Pivot);
	SpringArm->SetRelativeRotation(Preset.Rotation);
}

FPVector3 Ship::GetLookTarget() const
{
	// 카메라 = CameraPivot − 앞방향 × 길이 → 앞방향 = 피벗 − 카메라
	FPVector3 Cam = PlayerCamera->GetComponentLocation();
	FPVector3 Forward = CameraPivot->GetComponentLocation() - Cam;
	if (Forward.Length() < 0.001f)
	{
		return Cam;		// 길이 0 : 방향 모름 → FireAt 이 아무 포도 안 쏨
	}
	return Cam + Forward.Normalize() * 1000.0f;
}

FPVector3 Ship::GetCameraLocation() const
{
	return PlayerCamera->GetComponentLocation();
}

EPlayerAttackDirection Ship::GetAttackDirection() const
{
	ShipModel* Model = GetModel();
	if (Model == nullptr) return EPlayerAttackDirection::None;
	return Model->GetAttackDirection(GetLookTarget() - GetCameraLocation());
}

bool Ship::UsesAttackWheel() const
{
	const EFireMode Mode = Aim.GetMode();
	return Mode == EFireMode::Look || (Mode == EFireMode::Mixed && !Aim.FiresAtTarget());
}

FCameraPreset Ship::GetCamera() const
{
	return { SpringArm->TargetArmLength, CameraPivot->GetRelativeLocation(), SpringArm->GetRelativeTransform().Rotation };
}

FPVector3 Ship::GetArmWorldRotation() const
{
	return SpringArm->GetComponentRotation();
}

void Ship::BlendCamera(const FCameraPreset& A, int To, float t)
{
	if (To < 0 || To >= static_cast<int>(CameraPresets.size()))
	{
		return;
	}
	const FCameraPreset& B = CameraPresets[To];
	ApplyCamera({ A.ArmLength + (B.ArmLength - A.ArmLength) * t,
				  A.Pivot + (B.Pivot - A.Pivot) * t,
				  A.Rotation + (B.Rotation - A.Rotation) * t });
}

void Ship::SetCameraPresets(const std::vector<FCameraPreset>& Presets)
{
	if (!Presets.empty()) CameraPresets = Presets;
}

void Ship::CannonInput(FInputValue Value)
{
	// 숫자 키는 엔진에서 대포 액션 하나에만 묶임 (키 하나에 액션 하나) → P · V 조합도 여기서 나눔
	KMGameMode* Mode = dynamic_cast<KMGameMode*>(GetWorld()->GetAuthGameMode());	// 다른 GameMode 레벨 = nullptr → 예전처럼 항상 쏨
	if (Mode != nullptr && Mode->OnKey())		// P+숫자 · 로비/결과 Enter
	{
		return;
	}
	if (SelectCameraPreset())					// V+숫자
	{
		return;
	}
	if (Mode != nullptr && !Mode->CanFire())	// 로비 · 컷씬 · 결과 = 안 쏨
	{
		return;
	}

	// 키 조합 해석은 Input_KMCannon, 무엇을 쏠지는 Weapons
	ShipModel* Model = GetModel();
	if (Model == nullptr) return;
	int Count = 0;
	bool bScreen = false;	//화면 중심으로 쐈나 (소리가 다름)
	if (Aim.FiresAtTarget() && IsKeyHeld(VK_SPACE))	//타겟 모드, 또는 혼합 모드 + 왼Shift
	{
		Count = (std::max)(0, TargetFire::Fire(*Model, Aim.GetTarget()));
	}
	else if (Aim.GetMode() == EFireMode::Mixed && IsKeyHeld(VK_SPACE))	//혼합 : 보는 쪽 포를 순차로. 첫 발만 여기서, 나머지는 Tick
	{
		Count = Volley.Start(*Model, GetAttackDirection());
		if (Count > 0)
		{
			Shake.OnFire();
			if (Mode != nullptr) Mode->OnShot(Count);
			if (KMSound* Sound = static_cast<KMSound*>(FPGameplayStatics::GetActorOfClass(GetWorld(), "KMSound")))
			{
				Sound->PlayPlayerFireRand();	//순차 동안 계속
				Sound->PlayPlayerFire();		//시작할 때 한 번만 쾅 (발마다 X)
			}
			bVolleySound = true;
		}
		return;
	}
	else if (Aim.GetMode() == EFireMode::Screen && IsKeyHeld(VK_SPACE))	//화면 중심 : 직선탄 (사거리 밖 = 포트리스 방식) 1 문
	{
		bScreen = true;
		FPVector3 Cam = GetCameraLocation();
		Count = ScreenFire::Fire(*Model, Cam, (GetLookTarget() - Cam).Normalize());
	}
	else if (Aim.GetMode() == EFireMode::Look && IsKeyHeld(VK_SPACE))
	{
		Count = Model->FireAttackDirection(GetAttackDirection());
	}
	else
	{
		Count = Input_KMCannon::OnKeyDown(Weapons, GetLookTarget());
	}
	if (Mode != nullptr)
	{
		Mode->OnShot(Count);
	}
	if (Count > 0)
	{
		Shake.OnFire();	// 쏜 반동 : 카메라가 암 방향으로 뒤로 밀렸다 돌아옴
		if (KMSound* Sound = static_cast<KMSound*>(FPGameplayStatics::GetActorOfClass(GetWorld(), "KMSound")))
		{
			if (bScreen) Sound->PlayPlayerFireOne();	//Tab + Space : 한 발 소리
			else Sound->PlayPlayerFire();
		}
	}
}

void Ship::OnHitBy(const FPVector3& FromDir)
{
	Shake.OnHit();	// 방향 호는 적이 쏠 때 뜸 (ShipModel::Shoot)
	if (KMSound* Sound = static_cast<KMSound*>(FPGameplayStatics::GetActorOfClass(GetWorld(), "KMSound"))) Sound->PlayPlayerHit();
}
