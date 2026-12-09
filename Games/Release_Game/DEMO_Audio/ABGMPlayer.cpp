#include "ABGMPlayer.h"
#include "ForestPearlEngine/FPAudioComponent.h"

void ABGMPlayer::Initialize()
{
	BGMAudio = new FPAudioComponent(this);
	BGMAudio->SetupAttachment(RootComponent);

	BGMAudio->SetSpatial(false);
	BGMAudio->SetLoop(true);
	BGMAudio->SetVolume(0.7f);
	BGMAudio->SetSound("Small_Ocean");
	BGMAudio->Play();
}

void ABGMPlayer::BeginPlay()
{
}

void ABGMPlayer::Tick()
{
	__super::Tick();
}
