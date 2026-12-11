#include "CameraShake.h"
#include "ForestPearlEngine/FPSceneComponent.h"
#include <cstdlib>
#include <algorithm>

namespace
{
	//반동 (쏨) : 카메라가 스프링암 방향으로 뒤로 밀리는 거리 · 시간
	const float FIRE_KICK = .5f;			//최대 밀림 (m)
	const float FIRE_KICK_TIME = 0.3f;		//밀렸다 돌아오는 데 걸리는 시간 (초)
	const float FIRE_KICK_PEAK = 0.12f;		//이 비율 시간에 가장 멀리 (짧을수록 "탁" 튕김)

	//흔들림 (맞음) : 각도 (°), 시간 (초)
	const float HIT_DEG = .8f;
	const float HIT_TIME = 0.9f;
}

void CameraShake::OnFire()
{
	//이미 더 많이 밀려 있으면 무시 (일제 사격이 이어져도 한 번 튕긴 것처럼)
	if (FIRE_KICK < KickOffset()) return;
	Kick = FIRE_KICK;
	KickTime = 0;
	KickDuration = FIRE_KICK_TIME;
}

void CameraShake::OnHit()
{
	float Now = Duration > 0 ? Deg * Time / Duration : 0.0f;	//지금 남은 세기
	if (HIT_DEG < Now) return;
	Deg = HIT_DEG;
	Time = Duration = HIT_TIME;
}

//0 → PEAK : 빠르게 밀림 (끝에서 부드럽게 멈춤), PEAK → 1 : 천천히 돌아옴 (처음 · 끝 부드럽게)
float CameraShake::KickOffset() const
{
	if (KickDuration <= 0) return 0.0f;
	float u = (std::min)(KickTime / KickDuration, 1.0f);
	float a;
	if (u < FIRE_KICK_PEAK)
	{
		float s = u / FIRE_KICK_PEAK;
		a = 1.0f - (1.0f - s) * (1.0f - s);
	}
	else
	{
		float s = (u - FIRE_KICK_PEAK) / (1.0f - FIRE_KICK_PEAK);
		a = 1.0f - s * s * (3.0f - 2.0f * s);
	}
	return Kick * a;
}

void CameraShake::Update(float DeltaTime)
{
	if (Camera == nullptr) return;

	//반동 : 카메라 상대 위치 -z = 스프링암 끝에서 암 방향 뒤로 (엔진 스프링암 끝 회전 = 암 회전)
	if (KickDuration > 0)
	{
		KickTime += DeltaTime;
		if (KickTime >= KickDuration) KickDuration = 0;	//끝 → 아래에서 0 을 넣어 제자리
		Camera->SetRelativeLocation({ 0.0f, 0.0f, -KickOffset() });
	}

	//흔들림 : 남은 시간에 비례해 약해짐 (끝나면 0 → 제자리)
	if (Time > 0)
	{
		Time = (std::max)(Time - DeltaTime, 0.0f);
		float k = Deg * Time / Duration;
		auto Rand = [k]() { return (rand() / (float)RAND_MAX * 2.0f - 1.0f) * k; };
		Camera->SetRelativeRotation({ Rand(), Rand(), 0.0f });
	}
}