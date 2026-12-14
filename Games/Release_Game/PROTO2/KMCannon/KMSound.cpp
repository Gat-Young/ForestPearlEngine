#include "KMSound.h"
#include "KMGameMode.h"
#include "ForestPearlEngine/FPAudioComponent.h"
#include "ForestPearlEngine/FPAssetManager.h"
#include "ForestPearlEngine/FPGameInstance.h"
#include "ForestPearlEngine/FPWorld.h"
#include "ForestPearlEngine/FPGameTimer.h"
#include <algorithm>
#include <cmath>

//★ 조절 값
//전체 음량 (0 ~ 1) : 아래 개별 음량에 곱함. 배경음 · 효과음을 한꺼번에 키우고 줄일 때
float BG_MASTER_VOLUME = .1f;
float SFX_MASTER_VOLUME = .1f;

//배경음 음량 (0 ~ 1) : 두 겹이 같이 나올 때 / 한 겹만 나올 때
const float BG_SEA_VOLUME = 0.18f;			//바다 (멜로디와 같이)
const float BG_MEL_VOLUME = 0.42f;			//멜로디 (바다와 같이)
const float BG_SEA_ALONE_VOLUME = 0.3f;	//바다만 (멜로디 없는 페이즈 : P1 · P2)
const float BG_MEL_ALONE_VOLUME = 0.6f;	//멜로디만 (BG_SEA_OFF_PHASE)
const int BG_SEA_OFF_PHASE = 6;	//이 페이즈는 바다 끔 → 멜로디만. 0 = 안 씀
const float BG_FADE_TIME = 0.8f;	//곡이 바뀔 때 교차 페이드 시간 (초)
const float PLAYER_FIRE_VOLUME = 0.5f;	//내 배 발사음
const float PLAYER_HIT_VOLUME = 0.3f;	//내 배 피격음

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
	PlayerHit = MakeSfx("Player_Hit", PLAYER_HIT_VOLUME);
}

void KMSound::PlayPlayerFire()
{
	PlayerFire->Play();	//재생 중에 부르면 엔진이 처음부터 다시
}

void KMSound::PlayPlayerHit()
{
	if (!PlayerHit->IsPlaying()) PlayerHit->Play();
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

void KMSound::Tick()
{
	__super::Tick();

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
}