#include "SoundCommon.h"

//Attenuation Model -> FMOD Rolloff Mode 변환
FMOD_MODE ToFMODRolloffMode(FPAudioAttenuationModel Model)
{
	switch (Model)
	{
		case FPAudioAttenuationModel::Linear:			return FMOD_3D_LINEARROLLOFF;
		case FPAudioAttenuationModel::LinearSquare:	return FMOD_3D_LINEARSQUAREROLLOFF;
		case FPAudioAttenuationModel::Inverse:			return FMOD_3D_INVERSEROLLOFF;
		case FPAudioAttenuationModel::InverseTapered:	return FMOD_3D_INVERSETAPEREDROLLOFF;
		case FPAudioAttenuationModel::Custom:			return FMOD_3D_CUSTOMROLLOFF;
	}

	return FMOD_3D_LINEARROLLOFF;
}
