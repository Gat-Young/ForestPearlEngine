#include "CannonFireFX.h"
#include "CannonFireEffectSystem.h"
#include "ForestPearlEngine/FPSceneComponent.h"
#include "ForestPearlEngine/FPGameInstance.h"
#include "ForestPearlEngine/FPEffectSystemManager.h"

void CannonFireFX::Initialize()
{
	Root = new FPSceneComponent(this);
	SetRootComponent(Root);
}

void CannonFireFX::BeginPlay()
{
	//레벨 JSON의 위치와 상관없이 월드 원점에 둠 → 자식 상대 위치 = 월드 위치
	SetActorLocation({ 0.0f, 0.0f, 0.0f });
	SetActorRotation({ 0.0f, 0.0f, 0.0f });
	SetActorScale3D({ 1.0f, 1.0f, 1.0f });
}

//연기 + 섬광 Billboard 담당 EffectSystem (Component/Material 생성 없음)
static CannonFireEffectSystem* GetEffect()
{
	return static_cast<FPEffectSystemManager*>(FPGameInstance::Get().GetEffectSystemManager())->GetOrCreate<CannonFireEffectSystem>();
}

void CannonFireFX::Fire(const FPVector3& Pos, const FPVector3& Dir)
{
	CannonFireEffectSystem* FireEffect = GetEffect();
	if (FireEffect != nullptr) FireEffect->Fire(Pos, Dir);
}

void CannonFireFX::Charge(const FPVector3& Pos, float k)
{
	CannonFireEffectSystem* FireEffect = GetEffect();
	if (FireEffect != nullptr) FireEffect->Charge(Pos, k);
}

void CannonFireFX::Impact(AmmoType Ammo, SurfaceType Surface, const FPVector3& Pos)
{
	CannonFireEffectSystem* FireEffect = GetEffect();
	if (FireEffect != nullptr) FireEffect->Impact(Ammo, Surface, Pos);
}

void CannonFireFX::Burn(const FPVector3& Pos, float DeltaTime, float k)
{
	CannonFireEffectSystem* FireEffect = GetEffect();
	if (FireEffect != nullptr) FireEffect->Burn(Pos, DeltaTime, k);
}

void CannonFireFX::SinkSmoke(const FPVector3& Pos, float DeltaTime, float k)
{
	CannonFireEffectSystem* FireEffect = GetEffect();
	if (FireEffect != nullptr) FireEffect->SinkSmoke(Pos, DeltaTime, k);
}

void CannonFireFX::Trail(AmmoType Ammo, const FPVector3& Pos)
{
	CannonFireEffectSystem* FireEffect = GetEffect();
	if (FireEffect != nullptr) FireEffect->Trail(Ammo, Pos);
}

void CannonFireFX::SetWind(const FPVector3& W)
{
	CannonFireEffectSystem* FireEffect = GetEffect();
	if (FireEffect != nullptr) FireEffect->SetWind(W);
}
