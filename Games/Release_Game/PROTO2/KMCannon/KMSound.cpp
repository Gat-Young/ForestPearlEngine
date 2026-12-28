#include "KMSound.h"
#include "KMGameMode.h"
#include "ForestPearlEngine/FPAudioComponent.h"
#include "ForestPearlEngine/FPAssetManager.h"
#include "ForestPearlEngine/FPGameInstance.h"
#include "ForestPearlEngine/FPWorld.h"
#include "ForestPearlEngine/FPGameTimer.h"
#include "ForestPearlEngine/Utility/FPGameplayStatics.h"
#include "ForestPearlEngine/FTransform.h"
#include <algorithm>
#include <cmath>

//★ 조절 값
//전체 음량 (0 ~ 1) : 아래 개별 음량에 곱함. 배경음 · 효과음을 한꺼번에 키우고 줄일 때
float BG_MASTER_VOLUME = 1.0f;
float SFX_MASTER_VOLUME = 1.0f;

//배경음 음량 (0 ~ 1) : 두 겹이 같이 나올 때 / 한 겹만 나올 때
const float BG_SEA_VOLUME = 0.18f;			//바다 (멜로디와 같이)
const float BG_MEL_VOLUME = 0.42f;			//멜로디 (바다와 같이)
const float BG_SEA_ALONE_VOLUME = 0.3f;	//바다만 (멜로디 없는 페이즈 : P1 · P2)
const float BG_MEL_ALONE_VOLUME = 0.6f;	//멜로디만 (BG_SEA_OFF_PHASE)
const int BG_SEA_OFF_PHASE = 6;	//이 페이즈는 바다 끔 → 멜로디만. 0 = 안 씀
const float BG_FADE_TIME = 0.8f;	//곡이 바뀔 때 교차 페이드 시간 (초)
const float PLAYER_FIRE_VOLUME = 0.8f;	//내 배 발사음
const float PLAYER_FIRE_ONE_VOLUME = 0.3f;	//내 배 화면 중심 발사음 (Player_Fire_One, Tab + Space)
const float PLAYER_FIRE_RAND_VOLUME = 0.1f;	//내 배 순차 발사음 (Player_Fire_Rand)
const float PLAYER_FIRE_RAND_FADE = 0.5f;	//순차 발사가 끝난 뒤 줄어드는 시간 (초)
const float PLAYER_HIT_VOLUME = 0.3f;	//내 배 피격음
const float SYSTEM_ESC_VOLUME = 1.0f;	//설정창 열림
const float SYSTEM_PICK_VOLUME = 1.0f;	//설정창 키 입력
//위치 있는 소리 : RADIUS 안은 최대 음량, 거기서 FALLOFF 만큼 더 멀어지면 0 (m)
const float ENEMY_FIRE_VOLUME = 1.0f;	//적 발사음
const float ENEMY_FIRE_RADIUS = 30.0f;
const float ENEMY_FIRE_FALLOFF = 400.0f;
const float ENEMY_FIRE_TIME = 1.5f;	//적 발사음 재생 길이 (초) : 지나면 멈춤. 0 = 끝까지
const float ENEMY_FIRE_FADE = 0.5f;	//적 발사음 끝의 줄어드는 시간 (초) : ENEMY_FIRE_TIME 안에 포함
const float WHOOSH_VOLUME = 1.0f;	//적 포탄 날아가는 소리
const float WHOOSH_RADIUS = 5.0f;
const float WHOOSH_FALLOFF = 120.0f;
const float SPLASH_VOLUME = 1.0f;	//물 퐁당
const float SPLASH_RADIUS = 5.0f;
const float SPLASH_FALLOFF = 60.0f;
const float SPLASH_SOUND_RANGE = 40.0f;	//내 배에서 이 거리 (m) 안에 떨어진 것만 소리

static void FadeTo(float& Volume, float& Target, float& Rate, float NewTarget)
{
	Target = NewTarget;
	Rate = std::fabs(NewTarget - Volume) / BG_FADE_TIME;
}

void KMSound::Initialize()
{
	for (BGLayer* L : { &Sea, &Mel })
		for (BGChannel& c : L->Ch)
		{
			c.Audio = new FPAudioComponent(this);
			c.Audio->SetupAttachment(RootComponent);
			c.Audio->SetSpatial(false);	//배경음 = 어디서든 같은 크기
			c.Audio->SetLoop(true);
			c.Audio->SetVolume(0);
		}

	//효과음 : 한 번 재생, 위치 없음 (카메라가 멀어도 같은 크기)
	auto MakeSfx = [this](const char* Name, float Volume)
		{
			FPAudioComponent* a = new FPAudioComponent(this);
			a->SetupAttachment(RootComponent);
			a->SetSpatial(false);
			a->SetVolume(Volume * SFX_MASTER_VOLUME);
			a->SetSound(Name);
			return a;
		};
	PlayerFire = MakeSfx("Player_Fire", PLAYER_FIRE_VOLUME);
	PlayerFireOne = MakeSfx("Player_Fire_One", PLAYER_FIRE_ONE_VOLUME);
	PlayerFireRand = MakeSfx("Player_Fire_Rand", PLAYER_FIRE_RAND_VOLUME);
	PlayerHit = MakeSfx("Player_Hit", PLAYER_HIT_VOLUME);
	SystemEsc = MakeSfx("SYSTEM_ESC", SYSTEM_ESC_VOLUME);
	SystemPick = MakeSfx("SYSTEM_PICK", SYSTEM_PICK_VOLUME);

	//위치 있는 효과음 : 소리 자리 = 이 컴포넌트 자리 (액터가 월드 원점이라 상대 위치 = 월드 위치)
	auto MakeSpatial = [&](const char* Name, float Volume, float Radius, float Falloff)
		{
			FPAudioComponent* a = MakeSfx(Name, Volume);
			a->SetSpatial(true);
			a->SetAudioRadius(Radius);
			a->SetFalloffDistance(Falloff);
			return a;
		};
	EnemyFire[0] = MakeSpatial("Enemy_Fire_A", ENEMY_FIRE_VOLUME, ENEMY_FIRE_RADIUS, ENEMY_FIRE_FALLOFF);
	EnemyFire[1] = MakeSpatial("Enemy_Fire_B", ENEMY_FIRE_VOLUME, ENEMY_FIRE_RADIUS, ENEMY_FIRE_FALLOFF);
	for (FPAudioComponent*& w : Whoosh) w = MakeSpatial("Ball_Whoosh", WHOOSH_VOLUME, WHOOSH_RADIUS, WHOOSH_FALLOFF);
	for (FPAudioComponent*& s : Splash) s = MakeSpatial("Ball_Splash", SPLASH_VOLUME, SPLASH_RADIUS, SPLASH_FALLOFF);
}

void KMSound::PlayPlayerFire()
{
	PlayerFire->Play();	//재생 중에 부르면 엔진이 처음부터 다시
}

void KMSound::PlayPlayerFireOne()
{
	PlayerFireOne->Play();	//재생 중에 부르면 엔진이 처음부터 다시
}

void KMSound::PlayPlayerFireRand()
{
	PlayerFireRandFade = 0;
	PlayerFireRand->SetVolume(PLAYER_FIRE_RAND_VOLUME * SFX_MASTER_VOLUME);	//앞에서 줄어들던 음량 되돌림
	PlayerFireRand->Play();
}

void KMSound::StopPlayerFireRand()
{
	if (PlayerFireRand->IsPlaying()) PlayerFireRandFade = (std::max)(PLAYER_FIRE_RAND_FADE, 0.001f);
}

void KMSound::PlaySystemEsc()
{
	SystemEsc->Play();
}

void KMSound::PlaySystemPick()
{
	SystemPick->Play();
}

void KMSound::PlayPlayerHit()
{
	if (!PlayerHit->IsPlaying()) PlayerHit->Play();
}

void KMSound::PlayEnemyFire(const FPVector3& Pos)
{
	if (EnemyFire[0]->IsPlaying() || EnemyFire[1]->IsPlaying()) return;	//겹치지 않게
	FPAudioComponent* a = EnemyFire[EnemyFireNext];
	EnemyFireNext ^= 1;
	a->SetRelativeLocation(Pos);
	a->SetVolume(ENEMY_FIRE_VOLUME * SFX_MASTER_VOLUME);	//앞 소리가 줄어들던 음량 되돌림
	a->Play();
	EnemyFireLeft = ENEMY_FIRE_TIME;
}

int KMSound::StartWhoosh(const FPVector3& Pos)
{
	if (bWhooshThisFrame) return -1;	//일제사격의 첫 포탄만
	for (int i = 0; i < WHOOSH_MAX; i++)
	{
		if (bWhooshUsed[i]) continue;
		bWhooshUsed[i] = true;
		bWhooshThisFrame = true;
		Whoosh[i]->SetRelativeLocation(Pos);
		Whoosh[i]->Play();
		return i;
	}
	return -1;
}

void KMSound::BeginPlay()
{
	PlayerShip = FPGameplayStatics::GetActorOfClass(GetWorld(), "Ship");	//퐁당 거리 기준 (없으면 퐁당 없음)
}

void KMSound::PlaySplash(const FPVector3& Pos)
{
	if (PlayerShip == nullptr || (Pos - PlayerShip->GetActorTransform().Location).Length() > SPLASH_SOUND_RANGE) return;
	for (FPAudioComponent* s : Splash)
	{
		if (s->IsPlaying()) continue;
		s->SetRelativeLocation(Pos);
		s->Play();
		return;
	}
}

void KMSound::MoveWhoosh(int Slot, const FPVector3& Pos)
{
	Whoosh[Slot]->SetRelativeLocation(Pos);
}

void KMSound::StopWhoosh(int Slot)
{
	Whoosh[Slot]->Stop();
	bWhooshUsed[Slot] = false;
}

std::string KMSound::FindBG(const std::string& Prefix, int PhaseNumber, EResult Result)
{
	FPAssetManager* Assets = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());
	const char* Variant = Result == EResult::Win ? "_Win" : Result == EResult::Lose ? "_Lose" : nullptr;
	for (int p = PhaseNumber; p >= 1; p--)
	{
		std::string Name = Prefix + "_P" + std::to_string(p);
		if (Variant != nullptr && Assets->HasSoundData(Name + Variant)) return Name + Variant;	//승패 곡 먼저
		if (Assets->HasSoundData(Name)) return Name;
	}
	return {};
}

void KMSound::ApplyPhase(EPhase Phase, EResult Result)
{
	int P = (int)Phase + 1;	//EPhase 0 = P+1
	std::string SeaName = P == BG_SEA_OFF_PHASE ? std::string() : FindBG("BG_sea", P, Result);
	std::string MelName = FindBG("BG_mel", P, Result);

	//두 겹이면 같이 나올 때 음량, 한 겹이면 혼자 음량
	bool bBoth = !SeaName.empty() && !MelName.empty();
	SetLayer(Sea, SeaName, (bBoth ? BG_SEA_VOLUME : BG_SEA_ALONE_VOLUME) * BG_MASTER_VOLUME);
	SetLayer(Mel, MelName, (bBoth ? BG_MEL_VOLUME : BG_MEL_ALONE_VOLUME) * BG_MASTER_VOLUME);
}

void KMSound::SetLayer(BGLayer& L, const std::string& Name, float Volume)
{
	BGChannel& Cur = L.Ch[L.Cur];
	if (!Name.empty() && Cur.Name == Name)	//같은 곡 = 이어서, 음량만 페이드
	{
		FadeTo(Cur.Volume, Cur.Target, Cur.Rate, Volume);
		return;
	}

	FadeTo(Cur.Volume, Cur.Target, Cur.Rate, 0);	//지금 곡은 줄이다 멈춤 (TickLayer)
	if (Name.empty()) return;

	//새 곡은 다른 채널에서 0 부터 키움
	L.Cur ^= 1;
	BGChannel& Next = L.Ch[L.Cur];
	Next.Name = Name;
	Next.Volume = 0;
	Next.Audio->SetVolume(0);
	Next.Audio->SetSound(Name);
	Next.Audio->Play();
	FadeTo(Next.Volume, Next.Target, Next.Rate, Volume);
}

void KMSound::TickLayer(BGLayer& L, float DeltaTime)
{
	for (BGChannel& c : L.Ch)
	{
		if (c.Name.empty() || c.Volume == c.Target) continue;
		float Step = c.Rate * DeltaTime;
		c.Volume = c.Volume < c.Target ? (std::min)(c.Volume + Step, c.Target) : (std::max)(c.Volume - Step, c.Target);
		c.Audio->SetVolume(c.Volume);
		if (c.Volume <= 0 && c.Target <= 0)	//다 줄었으면 멈춤
		{
			c.Audio->Stop();
			c.Name.clear();
		}
	}
}

void KMSound::PauseBattleSounds(bool bPause)
{
	auto Apply = [bPause](FPAudioComponent* Audio)
	{
		if (!Audio) return;
		if (bPause) Audio->Pause();
		else Audio->Resume();
	};
	for (auto& C : Sea.Ch) Apply(C.Audio);
	for (auto& C : Mel.Ch) Apply(C.Audio);
	for (auto* A : { PlayerFire, PlayerFireOne, PlayerFireRand, PlayerHit }) Apply(A);
	for (auto* A : EnemyFire) Apply(A);
	for (auto* A : Whoosh) Apply(A);
	for (auto* A : Splash) Apply(A);
}

void KMSound::ResetBattleSounds()
{
	for (auto* A : { PlayerFire, PlayerFireOne, PlayerFireRand, PlayerHit }) if (A) A->Stop();
	for (auto* A : EnemyFire) if (A) A->Stop();
	for (auto* A : Splash) if (A) A->Stop();
	for (int i = 0; i < WHOOSH_MAX; ++i) StopWhoosh(i);
	PlayerFireRandFade = EnemyFireLeft = 0.0f;
	EnemyFireNext = 0;
	bWhooshThisFrame = false;
}

void KMSound::Tick()
{
	if (auto* Mode = dynamic_cast<KMGameMode*>(GetWorld()->GetAuthGameMode()); Mode && Mode->IsPaused()) return;
	bWhooshThisFrame = false;

	float dTime = GetWorld()->GetGameTimer()->DeltaTime();
	if (PlayerFireRandFade > 0)	//순차 발사음 : 줄어든 뒤 멈춤
	{
		PlayerFireRandFade -= dTime;
		if (PlayerFireRandFade <= 0) PlayerFireRand->Stop();
		else PlayerFireRand->SetVolume(PLAYER_FIRE_RAND_VOLUME * SFX_MASTER_VOLUME * PlayerFireRandFade / (std::max)(PLAYER_FIRE_RAND_FADE, 0.001f));
	}
	if (EnemyFireLeft > 0)	//적 발사음 길이 제한 : 끝 ENEMY_FIRE_FADE 초 동안 줄어든 뒤 멈춤
	{
		EnemyFireLeft -= dTime;
		float k = (std::max)(EnemyFireLeft, 0.0f) / (std::max)(ENEMY_FIRE_FADE, 0.001f);
		for (FPAudioComponent* a : EnemyFire)
		{
			if (EnemyFireLeft <= 0) a->Stop();
			else if (k < 1) a->SetVolume(ENEMY_FIRE_VOLUME * SFX_MASTER_VOLUME * k);
		}
	}

	//페이즈 · 승패가 바뀌면 배경음 다시 고름 (KMGameMode 가 없는 레벨 = 배경음 없음)
	KMGameMode* Mode = dynamic_cast<KMGameMode*>(GetWorld()->GetAuthGameMode());
	if (Mode != nullptr)
	{
		const KMGameState& S = Mode->GetState();
		if (S.Phase != LastPhase || S.Result != LastResult)
		{
			LastPhase = S.Phase;
			LastResult = S.Result;
			ApplyPhase(S.Phase, S.Result);
		}
	}

	float dt = GetWorld()->GetGameTimer()->DeltaTime();
	TickLayer(Sea, dt);
	TickLayer(Mel, dt);

	__super::Tick();
}