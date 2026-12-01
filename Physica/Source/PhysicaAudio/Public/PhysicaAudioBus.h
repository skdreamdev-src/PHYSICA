#pragma once

#include "CoreMinimal.h"
#include "PhysicaAudioBus.generated.h"

struct FPhysicaAudioSettings;

/** The audio buses required by docs/04 "Required buses", each with its own user control. */
UENUM(BlueprintType)
enum class EPhysicaAudioBus : uint8
{
	Master,
	Music,
	Ambience,
	Voice,
	UI,
	SFX,
	AccessibilityCues,

	Count UMETA(Hidden)
};

/** Effective linear gain per bus after applying master volume, mute and optional ducking. */
struct FPhysicaBusGains
{
	float Linear[static_cast<int32>(EPhysicaAudioBus::Count)] = {};

	float Get(EPhysicaAudioBus Bus) const { return Linear[static_cast<int32>(Bus)]; }
};

namespace Physica::AudioBuses
{
	/** Ducking attenuation applied to music and ambience while narration plays: 0.5 linear, about -6 dB. */
	inline constexpr float DefaultDuckingGain = 0.5f;

	/** Gain of a bus as stored in the user's settings (before master and ducking). */
	PHYSICAAUDIO_API float GetUserGain(const FPhysicaAudioSettings& Settings, EPhysicaAudioBus Bus);

	/**
	 * Final gain for every bus:
	 *  - each bus = its own setting x master (0 when master is muted); the Master entry is master itself;
	 *  - when ducking is enabled in settings AND narration is playing, Music and Ambience are multiplied by DuckingGain;
	 *  - Voice, UI, SFX and accessibility cues are never ducked.
	 * Inputs are clamped to [0, 1]; non-finite values count as 0.
	 */
	PHYSICAAUDIO_API FPhysicaBusGains ComputeEffectiveGains(const FPhysicaAudioSettings& Settings, bool bVoiceActive, float DuckingGain = DefaultDuckingGain);

	/** 20 log10(gain). Returns -144 dB (the conventional floor) for zero or negative gain. */
	PHYSICAAUDIO_API float LinearToDecibels(float Gain);
	PHYSICAAUDIO_API float DecibelsToLinear(float Decibels);
}
