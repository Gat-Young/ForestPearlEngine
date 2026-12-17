#include "Ship.h"
#include "AOcean.h"
#include "KMCannon/ShipModel.h"
#include "KMCannon/TargetFire.h"
#include "ForestPearlEngine/Utility/FPGameplayStatics.h"
#include "ForestPearlEngine/FPStaticMeshComponent.h"
#include "ForestPearlEngine/FPAController.h"
#include "ForestPearlEngine/FPWorld.h"
#include "ForestPearlEngine/FPGameTimer.h"
#include "ForestPearlEngine/FPCameraComponent.h"
#include "ForestPearlEngine/FPSpringArmComponent.h"
#include "ForestPearlEngine/FPMaterialInterface.h"
#include "KMCannon/KMGameMode.h"
#include "KMCannon/KMSound.h"
#include <iostream>
#include <algorithm>

void Ship::ResetShake()
{
	Shake = {};
	Shake.Init(PlayerCamera);
	PlayerCamera->SetRelativeLocation({ 0, 0, 0 });
	PlayerCamera->SetRelativeRotation({ 0, 0, 0 });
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
	ClearInput();
	Aim.Reset();
	ResetShake();
	for (ShipModel* Model : Models) Model->SetDepthOffset(0.0f);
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

void Ship::UpdateRoll(float DeltaTime)
{
	float Target = -TurnInput * ShipRollMax;	// 도는 쪽 바깥으로 기욺
	ShipRoll += (Target - ShipRoll) * (1.0f - expf(-ShipRollRate * DeltaTime));

	float PitchTarget = bBoostActive ? ShipPitchMax : 0.0f;	// W : 앞머리 들림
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

	{
		CameraPivot->SetRelativeLocation({ 0.0f, 12.0f, -19.0f });
		SpringArm->TargetArmLength = 14.0f;
		SpringArm->SetRelativeRotation({ 5.0f, 0.0f, 0.0f });
	}
	{
		CameraPivot->SetRelativeLocation({ 0.0f, 9.0f, -19.0f });
		SpringArm->TargetArmLength = 3.0f;
		SpringArm->SetRelativeRotation({ -5.0f, 0.0f, 0.0f });
	}
	{
		CameraPivot->SetRelativeLocation({ 0.0f, 8.0f, 0.0f });
		SpringArm->TargetArmLength = 42.0f;
		SpringArm->SetRelativeRotation({ 12.0f, 0.0f, 0.0f });
	}

	SpringArm->bUsePawnControlRotation = true;

	PlayerCamera = new FPCameraComponent(this);
	PlayerCamera->SetupAttachment(SpringArm);
	PlayerCamera->BloomON();	//메인 카메라 Bloom 활성화 (BloomComponent 생성)
	PlayerCamera->SetPostProcessMaterial("Cinema_Letterbox_Material");	//영화 같은 위 · 아래 검정 Letterbox (Margin 은 SetLetterboxMargin 으로 조절)

	Aim.Init(this, RootComponent);	//타겟 구슬 4개 (배 자식, 회전은 안 따라감)
	Shake.Init(PlayerCamera);	//카메라 흔들림 (쏠 때 · 맞을 때)

	FPAController* Controller = GetWorld()->GetController(0);

	if (Controller == nullptr)
		return;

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

	ClearInput();
	Aim.Reset();
	SetCameraPresets(Model->GetCamera());
	Model->SetDepthOffset(0.0f);
	auto* Mode = dynamic_cast<KMGameMode*>(GetWorld()->GetAuthGameMode());
	if (Mode && Mode->GetState().Phase == EPhase::Result && Mode->GetState().Result == EResult::Lose)
		Model->BeginSinking();
	ApplyCameraPreset(CurrentPreset);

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

void Ship::ClearInput()
{
	TurnInput = 0.0f;
	bBoostActive = false;
	FireRequest = EFireRequest::None;
	Aim.SetAiming(false);
	Volley.Cancel();
	if (bVolleySound)
	{
		if (auto* Sound = static_cast<KMSound*>(FPGameplayStatics::GetActorOfClass(GetWorld(), "KMSound")))
			Sound->StopPlayerFireRand();
		bVolleySound = false;
	}
}

void Ship::SetTurnInput(float Value)
{
	TurnInput = std::clamp(Value, -1.0f, 1.0f);
}

void Ship::UpdateMovement(float DeltaTime)
{
	FPVector3 Rotation = GetActorRotation();
	Rotation.y += TurnInput * ShipTurnSpeed * DeltaTime;
	SetActorRotation(Rotation);
	const float Yaw = DegToRad(Rotation.y);
	const FPVector3 Forward(sinf(Yaw), 0.0f, cosf(Yaw));
	const float Speed = SailSpeed * (bBoostActive ? BoostMultiplier : 1.0f);
	RootComponent->AddWorldOffset(Forward * (Speed * DeltaTime));
}

void Ship::Tick()
{
	auto* Mode = dynamic_cast<KMGameMode*>(GetWorld()->GetAuthGameMode());
	if (!Mode || Mode->IsPaused()) return;
	const float Dt = GetWorld()->GetGameTimer()->DeltaTime();
	if (Mode->CanMove()) UpdateMovement(Dt);
	if (!IsResultSequence()) FollowShipYaw(Dt);
	UpdateRoll(Dt);
	UpdateBuoyancy();
	ShipModel* Model = GetModel();
	if (Model && !IsResultSequence()) Model->ApplyHitRock();

	if (Model && Mode->CanFire())
	{
		const FPVector3 Cam = GetCameraLocation();
		Aim.Update(Dt, CameraPivot->GetComponentLocation() - Cam);
		if (FireRequest != EFireRequest::None)
		{
			if (FireRequest == EFireRequest::Target) FireAtTarget();
			else FireNormal();
		}
		else if (Volley.IsFiring())
		{
			const int Count = Volley.Update(*Model, Dt);
			if (Count > 0) { Shake.OnFire(); Mode->OnShot(Count); }
		}
		if (bVolleySound && !Volley.IsFiring())
		{
			if (auto* Sound = static_cast<KMSound*>(FPGameplayStatics::GetActorOfClass(GetWorld(), "KMSound")))
				Sound->StopPlayerFireRand();
			bVolleySound = false;
		}
	}
	FireRequest = EFireRequest::None;
	Shake.Update(Dt);
	__super::Tick();
}

void Ship::TurnCamera(float move_x, float move_y)
{
	// 1인칭은 "고개 돌리기" 라서 3인칭(궤도)과 방향이 반대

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

	if (move_x != 0.0f)
	{
		StopFollowShipYaw();
	}

	AddControllerYawInput(YawDelta);
	AddControllerPitchInput(PitchDelta);

	CameraYawOffset += YawDelta;
	CameraPitchOffset += PitchDelta;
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
	return !Aim.IsAiming();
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
	CurrentPreset = To;
	const FCameraPreset& B = CameraPresets[To];
	ApplyCamera({ A.ArmLength + (B.ArmLength - A.ArmLength) * t,
				  A.Pivot + (B.Pivot - A.Pivot) * t,
				  A.Rotation + (B.Rotation - A.Rotation) * t });
}

void Ship::SetCameraPresets(const std::vector<FCameraPreset>& Presets)
{
	if (!Presets.empty()) CameraPresets = Presets;
}

void Ship::FireAllCannons()
{
	if (ShipModel* Model = GetModel()) FinishFire(Model->Fire(API_KMCannon::ESide::All), false);
}

void Ship::FireNormal()
{
	if (ShipModel* Model = GetModel(); Model && !Volley.IsFiring())
		FinishFire(Volley.Start(*Model, GetAttackDirection()), true);
}

void Ship::FireAtTarget()
{
	if (ShipModel* Model = GetModel(); Model && !Volley.IsFiring())
		FinishFire(TargetFire::Fire(*Model, Aim.GetTarget()), false);
}

void Ship::FinishFire(int Count, bool bSequence)
{
	if (Count <= 0) return;
	if (auto* Mode = dynamic_cast<KMGameMode*>(GetWorld()->GetAuthGameMode())) Mode->OnShot(Count);
	Shake.OnFire();
	if (auto* Sound = static_cast<KMSound*>(FPGameplayStatics::GetActorOfClass(GetWorld(), "KMSound")))
	{
		if (bSequence) { Sound->PlayPlayerFireRand(); bVolleySound = true; }
		Sound->PlayPlayerFire();
	}
}

void Ship::OnHitBy(const FPVector3& FromDir)
{
	Shake.OnHit();	// 방향 호는 적이 쏠 때 뜸 (ShipModel::Shoot)
	if (KMSound* Sound = static_cast<KMSound*>(FPGameplayStatics::GetActorOfClass(GetWorld(), "KMSound"))) Sound->PlayPlayerHit();
}
