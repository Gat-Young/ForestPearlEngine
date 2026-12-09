#pragma once
#include <string>
#include "Renderers/FPRenderingCommon.h"
#include "Libraries/FMOD/inc/fmod_common.h"

//오디오 감쇄 방식
enum class FPAudioAttenuationModel
{
	Linear,
	LinearSquare,
	Inverse,
	InverseTapered,
	Custom
};

//Sound Info (JSON에서 로딩한 원본 정보)
struct FPSoundInfo
{
	std::string Name;
	std::string Path;

	bool bStreaming = false;		//true : Streaming, false : Sample
	bool bSpatial = true;			//true : 3D Audio, false : 2D Audio

	AssetOwner Owner;
};

//Sound Data (FMOD::Sound 객체, 공통 헤더에서는 void*로 보관)
struct FPSoundData
{
	void* SoundData = nullptr;
};

//Attenuation Model -> FMOD Rolloff Mode 변환
FMOD_MODE ToFMODRolloffMode(FPAudioAttenuationModel Model);
