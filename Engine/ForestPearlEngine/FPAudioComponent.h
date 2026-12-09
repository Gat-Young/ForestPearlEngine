#pragma once
#include "FPSceneComponent.h"
#include "SoundCommon.h"
#include <string>

//////////////////////////////////////////////////////////////////////////////
//
// FPAudioComponent : FPSceneComponent를 상속받아 World Transform, Attachment,
// Socket Attachment 기능을 사용하는 Audio 재생 Component
//
//  - 실제 재생 상태(FMOD::Channel)는 FPAudioSystem이 관리한다.
//  - 초기 구현에서는 하나의 FPAudioComponent가 하나의 Channel을 사용한다.
//
class FPAudioComponent : public FPSceneComponent
{
	private:
		std::string SoundName;

		bool bLoop = false;
		bool bAutoPlay = false;
		bool bIsSpatial = true;

		float Volume = 1.0f;
		float Pitch = 1.0f;

		float AudioRadius = 1.0f;
		float FalloffDistance = 30.0f;

		FPAudioAttenuationModel AttenuationModel = FPAudioAttenuationModel::Linear;

	public:
		FPAudioComponent(FPActor* Owner);
		~FPAudioComponent();

		void Play();
		void Stop();
		void Pause();
		void Resume();

		bool IsPlaying() const;
		bool IsPaused() const;

		void SetSound(const std::string& InSoundName);

		void SetLoop(bool bInLoop);
		void SetAutoPlay(bool bInAutoPlay);
		void SetSpatial(bool bInSpatial);

		void SetVolume(float InVolume);
		void SetPitch(float InPitch);

		void SetAudioRadius(float InRadius);
		void SetFalloffDistance(float InDistance);

		void SetAttenuationModel(FPAudioAttenuationModel InModel);

		//FPAudioSystem에서 참조하는 Getter
		const std::string& GetSoundName() const { return SoundName; }

		bool IsLoop() const { return bLoop; }
		bool IsAutoPlay() const { return bAutoPlay; }
		bool IsSpatial() const { return bIsSpatial; }

		float GetVolume() const { return Volume; }
		float GetPitch() const { return Pitch; }

		float GetAudioRadius() const { return AudioRadius; }
		float GetFalloffDistance() const { return FalloffDistance; }

		FPAudioAttenuationModel GetAttenuationModel() const { return AttenuationModel; }
};
