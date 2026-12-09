#include "FPAudioComponent.h"
#include "FPAudioSystem.h"
#include "FPGameInstance.h"

FPAudioComponent::FPAudioComponent(FPActor* Owner) : FPSceneComponent(Owner)
{
}

FPAudioComponent::~FPAudioComponent()
{
	//AudioComponent 소멸 시 재생 중인 Channel을 정지 (소멸한 Component 포인터를 이후 참조하지 않도록)
	FPAudioSystem* AudioSystem = static_cast<FPAudioSystem*>(FPGameInstance::Get().GetAudioSystem());
	if (AudioSystem != nullptr)
	{
		AudioSystem->StopSound(this);
	}
}

void FPAudioComponent::Play()
{
	FPAudioSystem* AudioSystem = static_cast<FPAudioSystem*>(FPGameInstance::Get().GetAudioSystem());
	AudioSystem->PlaySound(this);
}

void FPAudioComponent::Stop()
{
	FPAudioSystem* AudioSystem = static_cast<FPAudioSystem*>(FPGameInstance::Get().GetAudioSystem());
	AudioSystem->StopSound(this);
}

void FPAudioComponent::Pause()
{
	FPAudioSystem* AudioSystem = static_cast<FPAudioSystem*>(FPGameInstance::Get().GetAudioSystem());
	AudioSystem->PauseSound(this);
}

void FPAudioComponent::Resume()
{
	FPAudioSystem* AudioSystem = static_cast<FPAudioSystem*>(FPGameInstance::Get().GetAudioSystem());
	AudioSystem->ResumeSound(this);
}

bool FPAudioComponent::IsPlaying() const
{
	FPAudioSystem* AudioSystem = static_cast<FPAudioSystem*>(FPGameInstance::Get().GetAudioSystem());
	return AudioSystem->IsPlaying(const_cast<FPAudioComponent*>(this));
}

bool FPAudioComponent::IsPaused() const
{
	FPAudioSystem* AudioSystem = static_cast<FPAudioSystem*>(FPGameInstance::Get().GetAudioSystem());
	return AudioSystem->IsPaused(const_cast<FPAudioComponent*>(this));
}

void FPAudioComponent::SetSound(const std::string& InSoundName)
{
	SoundName = InSoundName;

	if (bAutoPlay)
	{
		Play();
	}
}

void FPAudioComponent::SetLoop(bool bInLoop)
{
	bLoop = bInLoop;

	FPAudioSystem* AudioSystem = static_cast<FPAudioSystem*>(FPGameInstance::Get().GetAudioSystem());
	AudioSystem->UpdateSoundProperties(this);
}

void FPAudioComponent::SetAutoPlay(bool bInAutoPlay)
{
	bAutoPlay = bInAutoPlay;

	if (bAutoPlay && !SoundName.empty() && !IsPlaying())
	{
		Play();
	}
}

void FPAudioComponent::SetSpatial(bool bInSpatial)
{
	bIsSpatial = bInSpatial;

	FPAudioSystem* AudioSystem = static_cast<FPAudioSystem*>(FPGameInstance::Get().GetAudioSystem());
	AudioSystem->UpdateSoundProperties(this);
}

void FPAudioComponent::SetVolume(float InVolume)
{
	Volume = InVolume;

	FPAudioSystem* AudioSystem = static_cast<FPAudioSystem*>(FPGameInstance::Get().GetAudioSystem());
	AudioSystem->UpdateSoundProperties(this);
}

void FPAudioComponent::SetPitch(float InPitch)
{
	Pitch = InPitch;

	FPAudioSystem* AudioSystem = static_cast<FPAudioSystem*>(FPGameInstance::Get().GetAudioSystem());
	AudioSystem->UpdateSoundProperties(this);
}

void FPAudioComponent::SetAudioRadius(float InRadius)
{
	AudioRadius = InRadius;

	FPAudioSystem* AudioSystem = static_cast<FPAudioSystem*>(FPGameInstance::Get().GetAudioSystem());
	AudioSystem->UpdateSoundProperties(this);
}

void FPAudioComponent::SetFalloffDistance(float InDistance)
{
	FalloffDistance = InDistance;

	FPAudioSystem* AudioSystem = static_cast<FPAudioSystem*>(FPGameInstance::Get().GetAudioSystem());
	AudioSystem->UpdateSoundProperties(this);
}

void FPAudioComponent::SetAttenuationModel(FPAudioAttenuationModel InModel)
{
	AttenuationModel = InModel;

	FPAudioSystem* AudioSystem = static_cast<FPAudioSystem*>(FPGameInstance::Get().GetAudioSystem());
	AudioSystem->UpdateSoundProperties(this);
}
