#pragma once

class FPSceneComponent;

//카메라 흔들림 · 반동 : 카메라 컴포넌트만 움직임 → 배 위치 · 스프링암 길이(TargetArmLength, V+숫자 저장값)는 그대로
//  쏨 = 반동 : 카메라가 암 방향으로 확 뒤로 밀렸다가 천천히 제자리 (스프링암이 늘었다 줄어드는 것처럼)
//  맞음 = 흔들림 : 카메라를 살짝 무작위로 돌림
//  둘 다 겹치면 더하지 않고 센 것 하나만 (일제 사격에 여러 발 맞아도 한 번 흔들린 것처럼)
class CameraShake
{
public:
	void Init(FPSceneComponent* InCamera) { Camera = InCamera; }
	void OnFire();					//쏜 반동 : 암 방향으로 뒤로 밀림
	void OnHit();					//맞음 : 돌려서 흔들림
	void Update(float DeltaTime);	//매 Tick

private:
	FPSceneComponent* Camera = nullptr;

	//흔들림 (맞음) : 세기 (°) · 남은 시간 · 처음 길이
	float Deg = 0, Time = 0, Duration = 0;

	//반동 (쏨) : 밀리는 거리 (m) · 지난 시간 · 길이. KickDuration = 0 → 반동 없음
	float Kick = 0, KickTime = 0, KickDuration = 0;
	float KickOffset() const;		//지금 밀린 거리 (m)
};
