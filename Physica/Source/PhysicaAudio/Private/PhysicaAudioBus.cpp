#include "PhysicaAudioBus.h"
#include "Save/PhysicaSaveTypes.h"
#include <cmath>

namespace Physica::AudioBuses
{
	namespace
	{
		float Unit(float Value)
		{
			return FMath::IsFinite(Value) ? FMath::Clamp(Value, 0.0f, 1.0f) : 0.0f;
		}
	}

	float GetUserGain(const FPhysicaAudioSettings& Settings, EPhysicaAudioBus Bus)
	{
		switch (Bus)
		{
		case EPhysicaAudioBus::Master:            return Settings.MasterVolume;
		case EPhysicaAudioBus::Music:             return Settings.MusicVolume;
		case EPhysicaAudioBus::Ambience:          return Settings.AmbienceVolume;
		case EPhysicaAudioBus::Voice:             return Settings.VoiceVolume;
		case EPhysicaAudioBus::UI:                return Settings.UIVolume;
		case EPhysicaAudioBus::SFX:               return Settings.SFXVolume;
		case EPhysicaAudioBus::AccessibilityCues: return Settings.AccessibilityCueVolume;
		default:                                  return 0.0f;
		}
	}

	FPhysicaBusGains ComputeEffectiveGains(const FPhysicaAudioSettings& Settings, bool bVoiceActive, float DuckingGain)
	{
		FPhysicaBusGains Gains;
		const float Master = Settings.bMasterMuted ? 0.0f : Unit(Settings.MasterVolume);
		const bool bDuck = Settings.bVoiceDucking && bVoiceActive;
		const float Duck = Unit(DuckingGain);

		for (int32 Index = 0; Index < static_cast<int32>(EPhysicaAudioBus::Count); ++Index)
		{
			const EPhysicaAudioBus Bus = static_cast<EPhysicaAudioBus>(Index);
			if (Bus == EPhysicaAudioBus::Master)
			{
				Gains.Linear[Index] = Master;
				continue;
			}
			float Gain = Unit(GetUserGain(Settings, Bus)) * Master;
			if (bDuck && (Bus == EPhysicaAudioBus::Music || Bus == EPhysicaAudioBus::Ambience))
			{
				Gain *= Duck;
			}
			Gains.Linear[Index] = Gain;
		}
		return Gains;
	}

	float LinearToDecibels(float Gain)
	{
		return Gain > 0.0f && FMath::IsFinite(Gain) ? 20.0f * std::log10(Gain) : -144.0f;
	}

	float DecibelsToLinear(float Decibels)
	{
		return FMath::IsFinite(Decibels) ? std::pow(10.0f, Decibels / 20.0f) : 0.0f;
	}
}
