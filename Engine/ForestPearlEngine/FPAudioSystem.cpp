#include "FPAudioSystem.h"
#include "FPAudioComponent.h"
#include "FPGameInstance.h"
#include "FPCameraRenderProxyList.h"
#include "FPAssetManager.h"
#include "SoundCommon.h"
#include "Renderers/FPRenderingCommon.h"
#include "Libraries/FMOD/inc/fmod.hpp"
#include "Libraries/FMOD/inc/fmod_errors.h"
#include <iostream>

bool FPAudioSystem::Initialize()
{
	FMOD_RESULT Result = FMOD::System_Create(&FMODSystem);

	if (Result != FMOD_OK)
	{
		std::cout << "FMOD System 생성 실패 : " << FMOD_ErrorString(Result) << "\n";
		FMODSystem = nullptr;
		return false;
	}

	Result = FMODSystem->init(512, FMOD_INIT_NORMAL, nullptr);

	if (Result != FMOD_OK)
	{
		std::cout << "FMOD System 초기화 실패 : " << FMOD_ErrorString(Result) << "\n";
		FMODSystem->release();
		FMODSystem = nullptr;
		return false;
	}

	return true;
}

void FPAudioSystem::Update(float DeltaTime)
{
	if (!IsInitialized()) return;

	UpdateListener(DeltaTime);
	UpdateAudioSources(DeltaTime);

	//재생이 완료된 Channel 정리
	for (auto It = ActiveChannels.begin(); It != ActiveChannels.end(); )
	{
		bool bIsPlaying = false;
		It->second->isPlaying(&bIsPlaying);

		if (!bIsPlaying)
		{
			It = ActiveChannels.erase(It);
		}
		else
		{
			++It;
		}
	}

	FMODSystem->update();
}

void FPAudioSystem::UpdateListener(float DeltaTime)
{
	if (!IsInitialized()) return;

	//Listener 탐색 : GameInstance의 CameraList에 등록된 Camera 중 Active인 것을 Listener로 판정
	FPCameraRenderProxyList* CameraList = static_cast<FPCameraRenderProxyList*>(FPGameInstance::Get().GetCameraList());

	CameraProxy* ActiveCamera = nullptr;

	for (auto& Camera : CameraList->GetRenderList())
	{
		if (Camera->Active != nullptr && *(Camera->Active))
		{
			ActiveCamera = Camera.get();
			break;
		}
	}

	if (ActiveCamera == nullptr || ActiveCamera->Location == nullptr || ActiveCamera->Rotation == nullptr)
	{
		//Listener가 존재하지 않는 경우 3D Audio 재생을 보류 (다음 프레임에 다시 탐색)
		bHasListener = false;
		bHasPreviousLocation = false;
		return;
	}

	FPVector3 CurrentLocation(ActiveCamera->Location->Matrix.r[3]);

	if (bHasListener && bHasPreviousLocation && DeltaTime > 0.0f)
	{
		Listener.Velocity = (CurrentLocation - PreviousListenerLocation) * (1.0f / DeltaTime);
	}
	else
	{
		Listener.Velocity = FPVector3(0.0f, 0.0f, 0.0f);
	}

	Listener.Position = CurrentLocation;
	Listener.Forward = FPVector3(ActiveCamera->Rotation->Matrix.r[2]);
	Listener.Up = FPVector3(ActiveCamera->Rotation->Matrix.r[1]);

	PreviousListenerLocation = CurrentLocation;
	bHasPreviousLocation = true;
	bHasListener = true;

	FMOD_VECTOR Position;
	Position.x = Listener.Position.x;
	Position.y = Listener.Position.y;
	Position.z = Listener.Position.z;

	FMOD_VECTOR Velocity;
	Velocity.x = Listener.Velocity.x;
	Velocity.y = Listener.Velocity.y;
	Velocity.z = Listener.Velocity.z;

	FMOD_VECTOR Forward;
	Forward.x = Listener.Forward.x;
	Forward.y = Listener.Forward.y;
	Forward.z = Listener.Forward.z;

	FMOD_VECTOR Up;
	Up.x = Listener.Up.x;
	Up.y = Listener.Up.y;
	Up.z = Listener.Up.z;

	FMODSystem->set3DListenerAttributes(0, &Position, &Velocity, &Forward, &Up);
}

void FPAudioSystem::UpdateAudioSources(float DeltaTime)
{
	for (auto& [Component, Channel] : ActiveChannels)
	{
		if (!Component->IsSpatial()) continue;

		FPVector3 SourceLocation = Component->GetComponentLocation();

		//Doppler Effect는 추후 확장 기능이므로, 현재는 Velocity를 0으로 전달
		FMOD_VECTOR Position;
		Position.x = SourceLocation.x;
		Position.y = SourceLocation.y;
		Position.z = SourceLocation.z;

		FMOD_VECTOR Velocity;
		Velocity.x = 0.0f;
		Velocity.y = 0.0f;
		Velocity.z = 0.0f;

		Channel->set3DAttributes(&Position, &Velocity);
	}
}

void FPAudioSystem::PlaySound(FPAudioComponent* Component)
{
	if (!IsInitialized() || Component == nullptr) return;

	//재생 중 Play 호출 시 기존 Channel을 정지하고 재생 시작
	StopSound(Component);

	FPAssetManager* AssetManager = static_cast<FPAssetManager*>(FPGameInstance::Get().GetAssetManager());

	if (!AssetManager->HasSoundData(Component->GetSoundName()))
	{
		std::cout << Component->GetSoundName() << " : 로딩되지 않은 Sound입니다." << "\n";
		return;
	}

	FMOD::Sound* Sound = static_cast<FMOD::Sound*>(AssetManager->GetSoundData(Component->GetSoundName()).SoundData);

	if (Sound == nullptr) return;

	//일시 정지 상태로 Channel 생성 (속성을 먼저 적용한 뒤 재생 시작)
	FMOD::Channel* Channel = nullptr;
	FMOD_RESULT Result = FMODSystem->playSound(Sound, nullptr, true, &Channel);

	if (Result != FMOD_OK || Channel == nullptr)
	{
		std::cout << Component->GetSoundName() << " : Sound 재생 실패 (" << FMOD_ErrorString(Result) << ")" << "\n";
		return;
	}

	ActiveChannels[Component] = Channel;

	UpdateSoundProperties(Component);

	Channel->setPaused(false);
}

void FPAudioSystem::StopSound(FPAudioComponent* Component)
{
	auto It = ActiveChannels.find(Component);
	if (It == ActiveChannels.end()) return;

	It->second->stop();
	ActiveChannels.erase(It);
}

void FPAudioSystem::SetAllPaused(bool bPaused)
{
	if (!IsInitialized()) return;

	FMOD::ChannelGroup* MasterGroup = nullptr;
	if (FMODSystem->getMasterChannelGroup(&MasterGroup) != FMOD_OK || MasterGroup == nullptr) return;

	MasterGroup->setPaused(bPaused);
	FMODSystem->update();
}

void FPAudioSystem::PauseSound(FPAudioComponent* Component)
{
	auto It = ActiveChannels.find(Component);
	if (It == ActiveChannels.end()) return;

	It->second->setPaused(true);
}

void FPAudioSystem::ResumeSound(FPAudioComponent* Component)
{
	auto It = ActiveChannels.find(Component);
	if (It == ActiveChannels.end()) return;

	It->second->setPaused(false);
}

void FPAudioSystem::UpdateSoundProperties(FPAudioComponent* Component)
{
	auto It = ActiveChannels.find(Component);
	if (It == ActiveChannels.end()) return;

	FMOD::Channel* Channel = It->second;

	//반복 : setMode 는 Channel 의 모드 전체를 덮어쓰므로 반복 플래그(FMOD_LOOP_NORMAL)를 매번 같이 넣어야 함
	//  (빼면 setLoopCount(-1) 만으로는 반복되지 않고 한 번 재생하고 끝남)
	const FMOD_MODE LoopMode = Component->IsLoop() ? FMOD_LOOP_NORMAL : FMOD_LOOP_OFF;

	Channel->setVolume(Component->GetVolume());
	Channel->setPitch(Component->GetPitch());

	if (Component->IsSpatial())
	{
		Channel->setMode(FMOD_3D | ToFMODRolloffMode(Component->GetAttenuationModel()) | LoopMode);

		float MinDistance = Component->GetAudioRadius();
		float MaxDistance = Component->GetAudioRadius() + Component->GetFalloffDistance();

		Channel->set3DMinMaxDistance(MinDistance, MaxDistance);

		FPVector3 SourceLocation = Component->GetComponentLocation();

		FMOD_VECTOR Position;
		Position.x = SourceLocation.x;
		Position.y = SourceLocation.y;
		Position.z = SourceLocation.z;

		FMOD_VECTOR Velocity;
		Velocity.x = 0.0f;
		Velocity.y = 0.0f;
		Velocity.z = 0.0f;

		Channel->set3DAttributes(&Position, &Velocity);
	}
	else
	{
		Channel->setMode(FMOD_2D | LoopMode);
	}

	Channel->setLoopCount(Component->IsLoop() ? -1 : 0);	//모드를 정한 뒤에 횟수를 정함 (-1 = 무한 반복)
}

bool FPAudioSystem::IsPlaying(FPAudioComponent* Component) const
{
	auto It = ActiveChannels.find(Component);
	if (It == ActiveChannels.end()) return false;

	bool bIsPlaying = false;
	It->second->isPlaying(&bIsPlaying);

	return bIsPlaying;
}

bool FPAudioSystem::IsPaused(FPAudioComponent* Component) const
{
	auto It = ActiveChannels.find(Component);
	if (It == ActiveChannels.end()) return false;

	bool bIsPaused = false;
	It->second->getPaused(&bIsPaused);

	return bIsPaused;
}

void FPAudioSystem::StopChannelsUsingSound(void* Sound)
{
	for (auto It = ActiveChannels.begin(); It != ActiveChannels.end(); )
	{
		FMOD::Sound* ChannelSound = nullptr;
		It->second->getCurrentSound(&ChannelSound);

		if (ChannelSound == static_cast<FMOD::Sound*>(Sound))
		{
			It->second->stop();
			It = ActiveChannels.erase(It);
		}
		else
		{
			++It;
		}
	}
}

void FPAudioSystem::Finalize()
{
	if (!IsInitialized()) return;

	//Audio Channel 정지
	for (auto& [Component, Channel] : ActiveChannels)
	{
		Channel->stop();
	}
	ActiveChannels.clear();

	//FMOD System 해제 (System에 생성된 Sound Asset도 함께 해제됨)
	FMODSystem->release();
	FMODSystem = nullptr;
}
