#pragma once
#include <unordered_map>
#include "FPGameInstanceSubSystem.h"
#include "Define/FPMath.h"

namespace FMOD
{
	class System;
	class Channel;
}

class FPAudioComponent;

//////////////////////////////////////////////////////////////////////////////
//
// Audio Listener 정보
//
// GameInstance의 CameraList에 등록된 Camera 중 Active인 것을 기준으로 구성한다
//
struct FPAudioListenerData
{
	FPVector3 Position;
	FPVector3 Velocity;
	FPVector3 Forward;
	FPVector3 Up;
};

//////////////////////////////////////////////////////////////////////////////
//
// FPAudioSystem : FMOD Core API 기반 Audio System
//
//  - FMOD::System 생성/해제 및 Listener/Source 갱신을 담당한다.
//  - 초기 구현에서는 하나의 FPAudioComponent가 하나의 FMOD::Channel을 사용한다.
//  - Renderer와 독립적으로 동작하며, World Tick 이후(FPGameInstance::Tick) 갱신된다.
//
class FPAudioSystem : public FPGameInstanceSubSystem
{
	private:
		FMOD::System* FMODSystem = nullptr;

		std::unordered_map<FPAudioComponent*, FMOD::Channel*> ActiveChannels;

		FPAudioListenerData Listener;
		FPVector3 PreviousListenerLocation;

		bool bHasListener = false;
		bool bHasPreviousLocation = false;

	public:
		FPAudioSystem() = default;
		~FPAudioSystem() = default;

		bool Initialize();
		void Update(float DeltaTime);
		void Finalize();

		void UpdateListener(float DeltaTime);
		void UpdateAudioSources(float DeltaTime);

		void PlaySound(FPAudioComponent* Component);
		void StopSound(FPAudioComponent* Component);
		void PauseSound(FPAudioComponent* Component);
		void ResumeSound(FPAudioComponent* Component);

		//Master Channel Group 일괄 정지 / 재개 : 개별 Channel 의 일시 정지 상태는 그대로 유지됨
		void SetAllPaused(bool bPaused);

		//재생 중 속성(Loop/Volume/Pitch/AudioRadius/Attenuation/Spatial)이 바뀌면 Channel에 반영
		void UpdateSoundProperties(FPAudioComponent* Component);

		bool IsPlaying(FPAudioComponent* Component) const;
		bool IsPaused(FPAudioComponent* Component) const;

		//Sound 리소스 해제 전, 해당 Sound를 사용 중인 Channel을 모두 정지 (FPAssetManager::ReleaseSoundData에서 호출)
		void StopChannelsUsingSound(void* Sound);

		bool IsInitialized() const { return FMODSystem != nullptr; }
		FMOD::System* GetFMODSystem() const { return FMODSystem; }
};
