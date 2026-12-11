#pragma once

class FPSceneComponent;

//카메라 흔들림 : 카메라 컴포넌트만 살짝 돌림 → 조준점 (회전 중심 − 카메라 위치) · 배 위치는 그대로
//  겹치면 더하지 않고 센 것 하나만 (일제 사격에 여러 발 맞아도 한 번 흔들린 것처럼)
class CameraShake
{
public:
	void Init(FPSceneComponent* InCamera) { Camera = InCamera; }
	void OnFire();					//쏜 반동 : 약하고 짧게
	void OnHit();					//맞음 : 세게
	void Update(float DeltaTime);	//매 Tick

private:
	void Add(float InDeg, float InDuration);	//이미 더 세게 흔들리는 중이면 무시
	FPSceneComponent* Camera = nullptr;
	float Deg = 0, Time = 0, Duration = 0;		//세기 (°) · 남은 시간 · 처음 길이
};
