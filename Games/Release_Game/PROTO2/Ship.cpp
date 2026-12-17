#include "Ship.h"
#include "KMCannon/EnemyShip.h"
#include "AOcean.h"
#include "ForestPearlEngine/FPOceanMaterial.h"
#include "ForestPearlEngine/FPOceanMath.h"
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
#if defined(_DEBUG)
#include "KMCannon/ShipWakeFX.h"
#endif
#include <iostream>
#include <algorithm>

void Ship::ResetShake()
{
	Shake = {};
	Shake.Init(PlayerCamera);
	PlayerCamera->SetRelativeLocation({ 0, 0, 0 });
	PlayerCamera->SetRelativeRotation({ 0, 0, 0 });
}

#if defined(_DEBUG)
void Ship::DebugTeleportTo(const FPVector2& PositionXZ)
{
	const FPVector3 Previous = GetActorLocation();
	FPVector3 Destination = { PositionXZ.x, Previous.y, PositionXZ.y };
	if (const auto* Ocean = AOcean::FindOceanMaterial(GetWorld()))
	{
		//현재 흘수를 유지하며 새 위치의 수면 높이 차이를 반영
		const float Time = GetWorld()->GetGameTimer()->TotalTime();
		Destination.y += FPOceanMath::SampleSurfaceHeight(*Ocean, Destination, Time)
			- FPOceanMath::SampleSurfaceHeight(*Ocean, Previous, Time);
	}
	SetActorLocation(Destination);
	Buoyancy.ResetMotion();
	Contacts.clear();
	bDebugTeleported = true;

	if (auto* Wake = static_cast<ShipWakeFX*>(FPGameplayStatics::GetActorOfClass(GetWorld(), "ShipWakeFX")))
		Wake->ResetShipTravel(GetModel());
}
#endif

void Ship::ResetShipToStart()
{
#if defined(_DEBUG)
	bDebugTeleported = false;
#endif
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
	SetSailSpeedLevel(2);
	CurrentSailSpeed = TargetSailSpeed;
	DebugSpeedScale = 1.0f;
	RamRatio = 1;
	RegenWait = 0;
	Contacts.clear();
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

	float PitchTarget = bRamming ? ShipPitchMax : 0.0f;	// W : 앞머리 들림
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
	SailSpeed = Model->GetType().SailSpeed;
	SetSailSpeedLevel(SailSpeedLevel);
	CurrentSailSpeed = TargetSailSpeed;
	SetCameraPresets(Model->GetCamera());
	Model->SetDepthOffset(0.0f);
	auto* Mode = dynamic_cast<KMGameMode*>(GetWorld()->GetAuthGameMode());
	if (Mode && Mode->IsSinkingDefeat())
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
	StopRam();
	RestoreRamCamera();
	FireRequest = EFireRequest::None;
	Aim.SetAiming(false);
	ResetAimCamera();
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

bool Ship::CanRam() const
{
	auto* M = GetModel();
	if (!M || bRamming || Health.IsDead()) return false;
	const auto& C = M->GetType().RamConfig;
	return C.MaxGauge > 0 && RamRatio > 0 && RamRatio * C.MaxGauge >= C.MinStartGauge;
}

void Ship::StartRam()
{
	if (!CanRam()) return;
	bRamming = true;
	BeginRamView();
	if (auto* Sound = static_cast<KMSound*>(FPGameplayStatics::GetActorOfClass(GetWorld(), "KMSound")))
		Sound->PlaySplash(GetActorLocation());
}

void Ship::BeginRamView()
{
	if (bRamView) return;
	ResetAimCamera();	// 조준으로 가까워진 카메라 거리가 원래 시점으로 저장되지 않게
	SavedView = GetCamera();
	SavedYaw = remainderf(CameraYawOffset, 360.0f);
	SavedPitch = CameraPitchOffset;
	SavedFov = PlayerCamera->GetFov();
	AimBowPitchExtra = 0.0f;
	bRamView = true;
}

void Ship::StopRam()
{
	if (!bRamming) return;
	bRamming = false;
	CurrentSailSpeed = TargetSailSpeed;
	RegenWait = GetModel()->GetType().RamConfig.RegenDelay;
}

void Ship::RestoreRamCamera()
{
	if (!bRamView) return;
	ApplyCamera(SavedView);
	SetCameraTurn(SavedYaw, SavedPitch);
	PlayerCamera->SetFov(SavedFov);
	RamBlend = 0;
	bRamView = false;
}

void Ship::UpdateRamCamera(float Dt)
{
	auto* M = GetModel();
	const auto& C = M->GetType().RamCameraConfig;
	const bool bWant = bRamming || bAimBow;		// 충돌 중이거나 앞쪽 면을 조준 중이면 뱃머리 시점
	float Duration = bWant ? C.BlendIn : C.BlendOut;
	RamBlend = std::clamp(RamBlend + (bWant ? Dt : -Dt) / (std::max)(0.001f, Duration), 0.0f, 1.0f);
	if (!bWant && RamBlend <= 0) { RestoreRamCamera(); return; }

	// 앞쪽 조준 중엔 R-Stick 위아래(목표 거리 = 발사 각도)에 따라 뱃머리 카메라가 더 내려다봄 : 가까울수록 아래, 멀수록 기본 각도
	constexpr float BowPitchRange = 15.0f;
	const float ExtraTarget = bAimBow ? (1.0f - Aim.GetDistanceRatio()) * BowPitchRange : 0.0f;
	AimBowPitchExtra += (ExtraTarget - AimBowPitchExtra) * (1.0f - expf(-8.0f * Dt));
	float K = RamBlend * RamBlend * (3 - 2 * RamBlend);
	auto T = GetActorTransform();
	FTransform Bow;
	if (!M->GetBowWaveSocket(Bow))
	{
		const auto& B = M->GetHitBox();
		auto Hull = M->GetActorTransform();
		auto Front = B.Origin - FPVector3(0, 0, B.BoxExtent.z);
		Bow.Location = Hull.Location + Rotate(Hull.QuaternionRotation, Front * Hull.Scale);
	}
	auto Local = Rotate(Conjugate(T.QuaternionRotation), Bow.Location - T.Location);
	FPVector3 Pivot = FPVector3(Local.x / T.Scale.x, Local.y / T.Scale.y, Local.z / T.Scale.z) + C.Offset;
	// 구면 보간 시 같은 회전을 나타내는 두 부호 중 가까운 쪽을 선택한다.
	auto A = FromEuler(SavedView.Rotation), B = FromEuler(FPVector3(C.Pitch + AimBowPitchExtra, 0, 0));
	float D = A.x * B.x + A.y * B.y + A.z * B.z + A.w * B.w;
	float Angle = acosf((std::min)(1.0f, fabsf(D)));
	float U = 1 - K, V = K;
	if (Angle > 0.001f) { U = sinf(U * Angle) / sinf(Angle); V = sinf(V * Angle) / sinf(Angle); }
	if (D < 0) V = -V;
	FPQuaternion Q{ A.x * U + B.x * V, A.y * U + B.y * V, A.z * U + B.z * V, A.w * U + B.w * V };
	auto P = SavedView.Pivot + (Pivot - SavedView.Pivot) * K;
	P.y += 8 * K * (1 - K);
	ApplyCamera({ SavedView.ArmLength + (ArmLengthMin - SavedView.ArmLength) * K, P, Q.Normalize().ToEuler() });
	float Align = remainderf(T.Rotation.y - CameraFollowYaw, 360.0f);
	SetCameraTurn(SavedYaw * (1 - K) + Align * K, SavedPitch * (1 - K));
	PlayerCamera->SetFov(SavedFov + C.FovBonus * K);
}

void Ship::UpdateMovement(float DeltaTime)
{
	if (!GetModel() || Health.IsDead()) return;
	const auto& C = GetModel()->GetType().RamConfig;
	if (bRamming)
	{
		float Available = RamRatio * C.MaxGauge / (std::max)(0.001f, C.ConsumePerSecond);
		float Dt = (std::min)(DeltaTime, Available);
		Sail(Dt);
		RamRatio = (std::max)(0.0f, RamRatio - Dt * C.ConsumePerSecond / C.MaxGauge);
		DeltaTime -= Dt;
		if (Dt >= Available) { RamRatio = 0; StopRam(); }
	}
	if (DeltaTime <= 0 || Health.IsDead()) return;
	Sail(DeltaTime);
	float Recover = (std::max)(0.0f, DeltaTime - RegenWait);
	RegenWait = (std::max)(0.0f, RegenWait - DeltaTime);
	RamRatio = std::clamp(RamRatio + Recover * C.RegenPerSecond / (std::max)(0.001f, C.MaxGauge), 0.0f, 1.0f);
}

void Ship::SetSailSpeedLevel(int Level)
{
	SailSpeedLevel = std::clamp(Level, 1, 3);
	TargetSailSpeed = SailSpeed * GetSailSpeedMultiplier();
}

float Ship::GetSailSpeedMultiplier() const
{
	const auto* Model = GetModel();
	return Model ? Model->GetType().SailSpeedMultipliers[SailSpeedLevel - 1] : 1.0f;
}

float Ship::GetCurrentSailSpeed() const
{
	const auto* Model = GetModel();
	if (bRamming && Model) return SailSpeed * Model->GetType().RamConfig.SpeedMultiplier * DebugSpeedScale;
	return CurrentSailSpeed * DebugSpeedScale;
}

void Ship::Sail(float Dt)
{
	auto* M = GetModel();
	const auto& C = M->GetType().RamConfig;
	FPVector3 Rotation = GetActorRotation();
	Rotation.y += TurnInput * ShipTurnSpeed * Dt * (bRamming ? C.TurnMultiplier : 1);
	SetActorRotation(Rotation);
	float Yaw = DegToRad(Rotation.y);
	FPVector3 Forward(sinf(Yaw), 0, cosf(Yaw));
	// 돌진 중에도 복귀할 항해 속도만 보간하고 이동과 충돌에는 같은 속도를 사용
	const float Step = SailSpeed * Dt;
	CurrentSailSpeed += std::clamp(TargetSailSpeed - CurrentSailSpeed, -Step, Step);
	const float Speed = GetCurrentSailSpeed();
	FPVector3 Delta = Forward * (Speed * Dt);
	std::vector<EnemyShip*> Enemies;
	EnemyShip::GetAll(GetWorld(), Enemies);
	std::vector<ShipModel*> Touching;
	ShipModel::Contact Best;
	ShipModel* Hit = nullptr;
	for (auto* Enemy : Enemies)
	{
		auto* Other = Enemy->GetModel();
		if (!Other || !Other->IsCombatTarget() || Enemy->GetHealth().IsDead()) continue;
		ShipModel::Contact H;
		if (std::find(Contacts.begin(), Contacts.end(), Other) != Contacts.end()
			&& M->SweepHull(*Other, {}, H, 0.08f)) Touching.push_back(Other);
		if (!M->SweepHull(*Other, Delta, H) || H.Time > Best.Time || Dot(Delta, H.Normal) <= 0) continue;
		Best = H;
		Hit = Other;
	}
	bool Repeated = Hit && std::find(Contacts.begin(), Contacts.end(), Hit) != Contacts.end();
	Contacts.swap(Touching);
	if (!Hit) { RootComponent->AddWorldOffset(Delta); return; }
	RootComponent->AddWorldOffset(Delta * (std::max)(0.0f, Best.Time - 0.01f / (std::max)(0.01f, Delta.Length())));
	if (!Repeated && !Best.Overlap)
		ResolveRamContact(Hit, Best.Own, Best.Other, Best.Normal, Hit->GetVelocity());
}

void Ship::ResolveRamContact(ShipModel* Hit, EShipHitFace OwnFace, EShipHitFace OtherFace,
	const FPVector3& Normal, const FPVector3& OtherVelocity)
{
	if (std::find(Contacts.begin(), Contacts.end(), Hit) != Contacts.end()) return;
	Contacts.push_back(Hit);
	if (!bRamming || Health.IsDead() || OwnFace != EShipHitFace::Front || !Hit->IsCombatTarget()) return;
	auto* M = GetModel();
	const auto& C = M->GetType().RamConfig;
	float Yaw = DegToRad(GetActorRotation().y);
	FPVector3 Velocity = FPVector3(sinf(Yaw), 0, cosf(Yaw)) * GetCurrentSailSpeed();
	if (Dot(Velocity - OtherVelocity, Normal) < C.MinImpactSpeed) return;
	auto* Mode = static_cast<KMGameMode*>(GetWorld()->GetAuthGameMode());
	Mode->ApplyHitDamage(Hit, C.EnemyDamage * Hit->GetDamageMultiplier(OtherFace));
	Mode->ApplyHitDamage(M, C.SelfDamage * M->GetDamageMultiplier(OwnFace));
	FPVector3 Point = M->HullPoint(Hit->GetActorLocation());
	Hit->OnHit(Point);
	OnHitBy(Normal);
	if (auto* Sound = static_cast<KMSound*>(FPGameplayStatics::GetActorOfClass(GetWorld(), "KMSound")))
		Sound->PlaySplash(Point);
	StopRam();
}

// 디버그 : 한 단계마다 25% 씩 곱하거나 나눔 (0.1배 ~ 10배로 제한)
void Ship::AdjustDebugSpeed(int Direction)
{
	constexpr float Step = 1.25f;
	DebugSpeedScale = (Direction > 0) ? DebugSpeedScale * Step : DebugSpeedScale / Step;
	DebugSpeedScale = (std::min)((std::max)(DebugSpeedScale, 0.1f), 10.0f);

	std::cout << "[Debug] 이동속도 배율 x" << DebugSpeedScale << " (현재 속도 " << GetCurrentSailSpeed() << ")\n";
}

void Ship::Tick()
{
	auto* Mode = dynamic_cast<KMGameMode*>(GetWorld()->GetAuthGameMode());
	if (!Mode || Mode->IsPaused()) return;
	const float Dt = GetWorld()->GetGameTimer()->DeltaTime();
	bool bCanMove = Mode->CanMove();
#if defined(_DEBUG)
	//이동한 프레임은 목적지 좌표에 고정하고 아래의 부력과 카메라 갱신을 수행
	if (bDebugTeleported) bCanMove = false;
	bDebugTeleported = false;
#endif
	if (bCanMove) UpdateMovement(Dt);
	if (!IsResultSequence()) FollowShipYaw(Dt, bRamming && RamBlend >= 1);
	// 앞쪽 면을 조준하면 충돌 카메라와 같은 뱃머리 시점으로 감 (다른 면은 UpdateAimCamera 가 그 면 쪽으로 돌림)
	bAimBow = false;
	if (Aim.IsAiming() && GetModel() != nullptr && !Health.IsDead() && !IsResultSequence() && PlayerCamera != nullptr && CameraPivot != nullptr)
	{
		Aim.PickFace(CameraPivot->GetComponentLocation() - GetCameraLocation());	// 카메라를 옮기기 전에 지금 시선에 가장 가까운 면을 고름
		bAimBow = Aim.IsFrontFace();
	}
	if (bAimBow) BeginRamView();
	if (bRamView) UpdateRamCamera(Dt);
	UpdateAimCamera(Dt);
	UpdateRoll(Dt);
	UpdateBuoyancy();
	KeepCameraAboveWater();
	ShipModel* Model = GetModel();
	if (Model && !IsResultSequence()) Model->ApplyHitRock();

	if (Model && Mode->CanFire() && !Health.IsDead())
	{
		Aim.Update(Dt);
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

// 조준 카메라 : 조준한 면 쪽으로 시선을 돌리고 가까이 다가가며, 상하 시선은 목표 거리(발사 각도)에 따라 움직임
//   목표 거리가 멀수록 수평에 가깝게 · 가까울수록 아래로 내려다봄. 조준을 끝내면 조준 전 시점으로 돌아감
//   카메라 팔 길이는 곱셈으로만 바꿈 (마우스 휠 · 다른 변경과 겹쳐도 되돌릴 때 어긋나지 않게)
void Ship::UpdateAimCamera(float DeltaTime)
{
	constexpr float AimCameraRate = 8.0f;			// 조준 시점으로 · 원래 시점으로 움직이는 빠르기 (1/초)
	constexpr float AimArmScale = 0.55f;			// 조준 중 카메라 거리 (원래의 55%)
	constexpr float AimDownNear = 30.0f;			// 목표가 가장 가까울 때 내려다보는 각도 (도)
	constexpr float AimDownFar = 8.0f;				// 목표가 가장 멀 때 내려다보는 각도 (도)

	// 충돌 카메라와 결과 연출 카메라는 정해진 연출이므로 건드리지 않음
	if (bRamView || IsResultSequence() || GetController() == nullptr || SpringArm == nullptr || PlayerCamera == nullptr) return;

	const bool bAiming = Aim.IsAiming();
	if (!bAiming && !bAimCamera) return;

	const float Down = SpringArm->GetRelativeTransform().Rotation.x + CameraPitchOffset;
	if (bAiming && !bAimCamera)
	{
		bAimCamera = true;
		AimSavedYaw = remainderf(CameraYawOffset, 360.0f);
		AimSavedDown = Down;
	}

	float TargetYaw = AimSavedYaw, TargetDown = AimSavedDown, TargetBlend = 0.0f;
	if (bAiming)
	{
		// 컨트롤러 요 = CameraFollowYaw + CameraYawOffset : 카메라가 아직 못 따라온 배 요만큼 더해야 시선이 배 기준 그 면에 정확히 맞음
		TargetYaw = Aim.GetFaceYaw() + remainderf(GetActorRotation().y - CameraFollowYaw, 360.0f);
		TargetDown = AimDownNear + (AimDownFar - AimDownNear) * Aim.GetDistanceRatio();
		TargetBlend = 1.0f;
	}
	TargetDown = std::clamp(TargetDown, 0.0f, 89.0f);

	const float K = 1.0f - expf(-AimCameraRate * DeltaTime);
	const float YawDiff = remainderf(TargetYaw - CameraYawOffset, 360.0f);
	const float PitchDiff = TargetDown - Down;
	AddControllerYawInput(YawDiff * K);
	AddControllerPitchInput(PitchDiff * K);
	CameraYawOffset += YawDiff * K;
	CameraPitchOffset += PitchDiff * K;

	AimArmBlend += (TargetBlend - AimArmBlend) * K;
	const float Scale = 1.0f - (1.0f - AimArmScale) * AimArmBlend;
	SpringArm->TargetArmLength *= Scale / AimArmApplied;
	AimArmApplied = Scale;

	// 조준이 끝났고 원래 시점에 거의 돌아왔으면 마무리 (남은 거리 배율은 바로 되돌림)
	if (!bAiming && AimArmBlend < 0.002f && fabsf(YawDiff) < 0.1f && fabsf(PitchDiff) < 0.1f) ResetAimCamera();
}

void Ship::ResetAimCamera()
{
	if (SpringArm != nullptr && AimArmApplied > 0.0001f) SpringArm->TargetArmLength /= AimArmApplied;
	AimArmApplied = 1.0f;
	AimArmBlend = 0.0f;
	bAimCamera = false;
}

// 카메라 = 회전 중심(CameraPivot) - 시선 방향 x 팔 길이 이므로 카메라 높이 = 중심 높이 + 팔 길이 x sin(내려다보는 각도)
// 카메라 위치의 수면 높이(파도 포함) + 여유보다 낮아지면, 부족한 만큼만 내려다보는 각도를 줄여(시선을 위로 들어) 수면 위로 올림
// 입력으로 만든 상하 회전량(CameraPitchOffset)에 더하므로 TurnCamera 의 누적값 계산과 그대로 이어짐
void Ship::KeepCameraAboveWater()
{
	// 충돌(램) 카메라와 결과 연출 카메라는 정해진 연출이므로 건드리지 않음
	if (bRamView || IsResultSequence() || GetController() == nullptr || SpringArm == nullptr || PlayerCamera == nullptr) return;

	FPOceanMaterial* Ocean = AOcean::FindOceanMaterial(GetWorld());
	if (Ocean == nullptr) return;

	constexpr float WaterMargin = 0.5f;			// 수면에서 최소로 띄울 높이 (m)
	constexpr float MaxDownDegrees = 89.0f;		// TurnCamera 의 아래 방향 한계 (90 도에서는 오일러 각이 뒤집힘)

	const float Arm = SpringArm->TargetArmLength;
	if (Arm <= 0.001f) return;

	const FPVector3 Cam = GetCameraLocation();
	const FPVector3 Pivot = CameraPivot->GetComponentLocation();
	const float Seconds = GetWorld()->GetGameTimer()->TotalTime();
	const float MinY = FPOceanMath::SampleSurfaceHeight(*Ocean, Cam, Seconds) + WaterMargin;
	if (Cam.y >= MinY) return;

	// 지금 카메라와 필요한 카메라의 (중심 기준) 각도 차이 : 둘 다 asin((카메라 높이 - 중심 높이) / 팔 길이)
	const float CurrentDown = RadToDeg(asinf(std::clamp((Cam.y - Pivot.y) / Arm, -1.0f, 1.0f)));
	const float RequiredDown = RadToDeg(asinf(std::clamp((MinY - Pivot.y) / Arm, -1.0f, 1.0f)));

	// 누적 상하 회전이 한계(89 도)를 넘지 않게 함
	const float Down = SpringArm->GetRelativeTransform().Rotation.x + CameraPitchOffset;
	const float Delta = std::clamp(RequiredDown - CurrentDown, 0.0f, (std::max)(0.0f, MaxDownDegrees - Down));
	if (Delta <= 0.0f) return;

	AddControllerPitchInput(Delta);
	CameraPitchOffset += Delta;
}

void Ship::TurnCamera(float move_x, float move_y)
{
	// 1인칭은 "고개 돌리기" 라서 3인칭(궤도)과 방향이 반대

	if (bRamView || Aim.IsAiming() || bAimCamera || IsResultSequence())
	{
		return;
	}

	float TurnSign = CameraTurnSign[static_cast<int>(CameraMode)];
	float YawDelta = -move_x * TurnSign;
	float PitchDelta = -move_y * TurnSign;		// 상하 반전 : 스틱을 위로 밀면 카메라가 내려가(시선이 위로 향해) 보임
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
	if (Aim.IsAiming()) return Model->GetAttackDirection(Aim.GetTarget() - Model->GetActorLocation());
	return Model->GetAttackDirection(GetLookTarget() - GetCameraLocation());
}

bool Ship::UsesAttackWheel() const
{
	return GetModel() != nullptr;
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
	//모든 선박 · 모든 방향이 순차 발사 (순서는 무작위)
	if (ShipModel* Model = GetModel(); Model && !Volley.IsFiring())
		FinishFire(Volley.StartTargeted(*Model, Aim.GetTarget()), true);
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
	Shake.OnHit();
	if (KMSound* Sound = static_cast<KMSound*>(FPGameplayStatics::GetActorOfClass(GetWorld(), "KMSound"))) Sound->PlayPlayerHit();
}
