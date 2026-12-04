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
	const float FLASH_TIME = 0.3f;		//섬광 빛 시간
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

void CannonFireFX::Fire(const FPVector3& Pos, const FPVector3& Dir, bool bLight)
{
	//연기 + 섬광 Billboard는 CannonFireEffectSystem에 위임 (Component/Material 생성 없음)
	CannonFireEffectSystem* FireEffect =
		static_cast<FPEffectSystemManager*>(FPGameInstance::Get().GetEffectSystemManager())->GetOrCreate<CannonFireEffectSystem>();

	if (FireEffect != nullptr) FireEffect->Fire(Pos, Dir);

	if (bLight) FlashLight(Pos + Dir * LIGHT_FORWARD);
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
	for (Light& l : Lights)
	{
		if (l.T <= 0) continue;
		l.T -= dTime;
		float k = (std::max)(l.T, 0.0f) / FLASH_TIME * FLASH_POWER;
		FPVector4 LightColor = { FLASH_COL.x * k, FLASH_COL.y * k, FLASH_COL.z * k, 1.0f };
		l.Comp->SetLightColor(LightColor);
		if (l.T <= 0) l.Comp->SetActive(false);
	}

	__super::Tick();		//위치를 바꾼 뒤 : 루트 → 자식 행렬 계산
}
