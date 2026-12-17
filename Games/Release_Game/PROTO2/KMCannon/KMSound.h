#pragma once
#include "ForestPearlEngine/Object/Actor.h"
#include "KMGameState.h"
#include "ForestPearlEngine/Define/FPMath.h"
#include <string>

class FPAudioComponent;

//////////////////////////////////////////////////////////////////////////////
//
// KM 게임 소리 담당 월드 액터 (레벨 JSON 에 한 개)
//
//  - 배경음 : 바다(BG_sea) + 멜로디(BG_mel) 두 겹. 페이즈가 바뀌면 KMGameMode 상태를 보고 곡을 고름
//    · 지금 페이즈부터 P0 까지 거슬러 가며 처음 찾은 곡 (P6 은 승패 곡 _Win / _Lose 먼저)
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
	FPAudioComponent* PlayerFireOne = nullptr;	//내 배 화면 중심 발사 (Tab + Space, 위치 없음)
	FPAudioComponent* PlayerFireRand = nullptr;	//내 배 순차 발사 (위치 없음) : 쏘는 동안 계속, 끝나면 줄어들며 멈춤
	float PlayerFireRandFade = 0;	//줄어드는 중 남은 시간 (0 = 안 줄어듦)
	FPAudioComponent* PlayerHit = nullptr;		//내 배 피격 (위치 없음)
	FPAudioComponent* SystemEsc = nullptr;		//설정창 열림 (위치 없음)
	FPAudioComponent* SystemPick = nullptr;	//설정창에서 키 입력 (위치 없음)
	FPAudioComponent* PhaseP4 = nullptr;		//P4 (적 출현) 시작할 때 한 번 (위치 없음)
	FPAudioComponent* EnemyFire[2] = {};	//적 발사 A · B 번갈아 (위치 있음 : 쏜 배 자리)
	int EnemyFireNext = 0;
	float EnemyFireLeft = 0;	//적 발사음 남은 재생 시간 (0 이 되면 끊음)
	//포탄 날아가는 소리 : 동시에 WHOOSH_MAX 개까지. 포탄이 칸을 잡고 떨어지면 돌려줌
	static constexpr int WHOOSH_MAX = 3;
	FPAudioComponent* Whoosh[WHOOSH_MAX] = {};
	bool bWhooshUsed[WHOOSH_MAX] = {};
	bool bWhooshThisFrame = false;	//한 프레임 (= 한 번의 일제사격) 에 하나만
	static constexpr int SPLASH_MAX = 3;	//물 퐁당 : 동시에 이만큼까지
	FPAudioComponent* Splash[SPLASH_MAX] = {};
	FPActor* PlayerShip = nullptr;	//내 배 (BeginPlay 에서 한 번 찾아 둠, 퐁당 거리 기준)
	EPhase LastPhase = EPhase::COUNT;	//처음 Tick 에서 꼭 적용되게
	EResult LastResult = EResult::None;

	void ApplyPhase(EPhase Phase, EResult Result);
	void SetLayer(BGLayer& L, const std::string& Name, float Volume);
	void TickLayer(BGLayer& L, float DeltaTime);

public:
	virtual void Initialize() override;
	virtual void BeginPlay() override;
	virtual void Tick() override;

	void PlayPlayerFire();	//플레이어가 쏨 : 쏠 때마다 처음부터
	void PlayPlayerFireOne();	//화면 중심 발사 (Tab + Space) : 쏠 때마다 처음부터
	void PlayPlayerFireRand();	//순차 발사 시작 : 처음부터
	void StopPlayerFireRand();	//순차 발사 끝 : PLAYER_FIRE_RAND_FADE 동안 줄어든 뒤 멈춤
	void PlayPlayerHit();	//내 배가 맞음 : 재생 중이면 건너뜀 (일제사격을 맞아도 한 번)
	void PlaySystemEsc();	//설정창이 열림
	void PlaySystemPick();	//설정창에서 키 입력 (Esc 닫기 · P 처음부터)
	void PlayEnemyFire(const FPVector3& Pos);	//적이 쏨 (일제사격 한 번에 한 번) : A · B 번갈아, 어느 쪽이든 재생 중이면 건너뜀
	//적 포탄 날아가는 소리 : 빈 칸 번호 (없거나 이번 프레임에 이미 시작했으면 -1). 포탄이 매 프레임 Move, 떨어지면 Stop
	int StartWhoosh(const FPVector3& Pos);
	void MoveWhoosh(int Slot, const FPVector3& Pos);
	void StopWhoosh(int Slot);
	void PlaySplash(const FPVector3& Pos);	//적 포탄이 물에 떨어짐 : 내 배 근처만, 빈 칸 없으면 건너뜀

	//소리 이름 찾기 : Prefix_P{지금} → Prefix_P{지금-1} … → P0. 없으면 빈 문자열
	static std::string FindBG(const std::string& Prefix, int PhaseNumber, EResult Result);
};
