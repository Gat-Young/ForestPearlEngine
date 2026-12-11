#include "CameraShake.h"
#include "ForestPearlEngine/FPSceneComponent.h"
#include <cstdlib>
#include <algorithm>

namespace
{
	//각도 (°), 시간 (초) : 쏠 때 < 맞을 때
	const float FIRE_DEG = 0.3f;
	const float FIRE_TIME = 0.2f;
	const float HIT_DEG = 0.8f;
	const float HIT_TIME = 0.3f;
}

void CameraShake::OnFire() { Add(FIRE_DEG, FIRE_TIME); }
void CameraShake::OnHit() { Add(HIT_DEG, HIT_TIME); }

void CameraShake::Add(float InDeg, float InDuration)
{
	float Now = Duration > 0 ? Deg * Time / Duration : 0.0f;	//지금 남은 세기
	if (InDeg < Now) return;
	Deg = InDeg;
	Time = Duration = InDuration;
}

void CameraShake::Update(float DeltaTime)
{
	if (Time <= 0 || Camera == nullptr) return;
	Time = (std::max)(Time - DeltaTime, 0.0f);
	float k = Deg * Time / Duration;		//남은 시간에 비례해 약해짐 (끝나면 0 → 제자리)
	auto Rand = [k]() { return (rand() / (float)RAND_MAX * 2.0f - 1.0f) * k; };
	Camera->SetRelativeRotation({ Rand(), Rand(), 0.0f });
}