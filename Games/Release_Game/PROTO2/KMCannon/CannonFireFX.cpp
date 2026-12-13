#include "CannonFireFX.h"
#include "CannonFireEffectSystem.h"
#include "ForestPearlEngine/FPSceneComponent.h"
#include "ForestPearlEngine/FPPointLightComponent.h"
#include "ForestPearlEngine/FPGameInstance.h"
#include "ForestPearlEngine/FPEffectSystemManager.h"
#include "ForestPearlEngine/FPGameTimer.h"
#include "ForestPearlEngine/FPWorld.h"
#include <algorithm>

//보면서 조절할 값들 (Cena 값 그대로 시작)
namespace
{
	const float FLASH_TIME = 0.2f;		//섬광 빛 시간
	const float FLASH_POWER = 15.0f;		//1 넘게 = 순간 과다 노출
	const FPVector3 FLASH_COL(1.0f, 0.6f, 0.2f);

	const float LIGHT_FORWARD = 1.0f;		//빛 자리 : 총구에서 쏘는 방향으로 이만큼 앞 (선체 · 포신 안에 묻히지 않게)
}

void CannonFireFX::Initialize()
{
	Root = new FPSceneComponent(this);
	SetRootComponent(Root);

	//섬광 빛 : 평소 꺼짐 (횃불과 같은 감쇠 1 / (0.1d + 0.1d²))
	FPVector4 Attenuation = { 0.0f, 0.1f, 0.1f, 1.0f };
	for (Light& l : Lights)
	{
		l.Comp = new FPPointLightComponent(this);
		l.Comp->SetupAttachment(Root);
		l.Comp->SetAttenuation(Attenuation);
		l.Comp->SetRange(100.0f);
		l.Comp->SetActive(false);
	}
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

void CannonFireFX::Fire(const FPVector3& Pos, const FPVector3& Dir, bool bLight)
{
	CannonFireEffectSystem* FireEffect = GetEffect();
	if (FireEffect != nullptr) FireEffect->Fire(Pos, Dir);

	if (bLight) FlashLight(Pos + Dir * LIGHT_FORWARD);
}

void CannonFireFX::Charge(const FPVector3& Pos, float k)
{
	CannonFireEffectSystem* FireEffect = GetEffect();
	if (FireEffect != nullptr) FireEffect->Charge(Pos, k);
}

void CannonFireFX::Impact(AmmoType Ammo, SurfaceType Surface, const FPVector3& Pos)
{
	CannonFireEffectSystem* FireEffect = GetEffect();
	if (FireEffect != nullptr && FireEffect->Impact(Ammo, Surface, Pos))
		FlashLight(Pos + FPVector3(0.0f, 0.5f, 0.0f));	//땅에 묻히지 않게 조금 위
}

void CannonFireFX::Burn(const FPVector3& Pos, float DeltaTime, float k)
{
	CannonFireEffectSystem* FireEffect = GetEffect();
	if (FireEffect != nullptr) FireEffect->Burn(Pos, DeltaTime, k);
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

void CannonFireFX::FlashLight(const FPVector3& Pos)
{
	Light* l = &Lights[0];
	for (Light& c : Lights)
		if (c.T < l->T) l = &c;
	l->T = FLASH_TIME;
	l->Comp->SetRelativeLocation(Pos);
	l->Comp->SetActive(true);
}

void CannonFireFX::Tick()
{
	float dTime = GetWorld()->GetGameTimer()->DeltaTime();

	//빛 : 남은 시간 비율만큼 세기 (power → 0), 다 되면 끔
	//먼저 깎으면 한 프레임이 FLASH_TIME 보다 길 때 쏜 프레임에 바로 0 → 한 번도 안 보임 → 그린 뒤에 깎음
	for (Light& l : Lights)
	{
		if (l.T <= 0) { l.Comp->SetActive(false); continue; }		//지난 프레임에 다 됨 → 끔
		float k = l.T / FLASH_TIME * FLASH_POWER;
		FPVector4 LightColor = { FLASH_COL.x * k, FLASH_COL.y * k, FLASH_COL.z * k, 1.0f };
		l.Comp->SetLightColor(LightColor);
		l.T -= dTime;
	}

	__super::Tick();		//위치를 바꾼 뒤 : 루트 → 자식 행렬 계산
}
