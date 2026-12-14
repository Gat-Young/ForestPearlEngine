#pragma once
#include "ForestPearlEngine/Object/Actor.h"
#include "KMGameState.h"
#include <string>

class FPAudioComponent;

//////////////////////////////////////////////////////////////////////////////
//
// KM 게임 소리 담당 월드 액터 (레벨 JSON 에 한 개)
//
//  - 배경음 : 바다(BG_sea) + 멜로디(BG_mel) 두 겹. 페이즈가 바뀌면 KMGameMode 상태를 보고 곡을 고름
//    · 지금 페이즈부터 P1 까지 거슬러 가며 처음 찾은 곡 (P6 은 승패 곡 _Win / _Lose 먼저)
//    · 같은 곡이면 끊지 않고 이어서, 다른 곡이면 BG_FADE_TIME 동안 교차 페이드
//    · 음량은 KMSound.cpp 맨 위 : 같이 나올 때 (BG_SEA_VOLUME · BG_MEL_VOLUME) / 혼자 (…_ALONE_VOLUME)
//  - 소리 이름 = Assets/Sound/KM/*.json 의 "Name" (파일은 json 의 "Path")
//
class KMSound : public FPActor
{
private:
	//배경음 한 채널 : 교차 페이드라 한 겹에 두 개씩
	struct BGChannel
	{
		FPAudioComponent* Audio = nullptr;
		std::string Name;		//재생 중인 소리 이름 (빈 것 = 멈춤)
		float Volume = 0;
		float Target = 0;
		float Rate = 0;			//초당 음량 변화량 (BG_FADE_TIME 안에 Target 도착)
	};
	struct BGLayer
	{
		BGChannel Ch[2];
		int Cur = 0;			//지금 곡이 나오는 채널
	};

	BGLayer Sea, Mel;
	FPAudioComponent* PlayerFire = nullptr;	//내 배 발사 (위치 없음)
	FPAudioComponent* PlayerHit = nullptr;		//내 배 피격 (위치 없음)
	EPhase LastPhase = EPhase::COUNT;	//처음 Tick 에서 꼭 적용되게
	EResult LastResult = EResult::None;

	void ApplyPhase(EPhase Phase, EResult Result);
	void SetLayer(BGLayer& L, const std::string& Name, float Volume);
	void TickLayer(BGLayer& L, float DeltaTime);

public:
	virtual void Initialize() override;
	virtual void BeginPlay() override {}
	virtual void Tick() override;

	void PlayPlayerFire();	//플레이어가 쏨 : 쏠 때마다 처음부터
	void PlayPlayerHit();	//내 배가 맞음 : 재생 중이면 건너뜀 (일제사격을 맞아도 한 번)

	//소리 이름 찾기 : Prefix_P{지금} → Prefix_P{지금-1} … → P1. 없으면 빈 문자열
	static std::string FindBG(const std::string& Prefix, int PhaseNumber, EResult Result);
};
