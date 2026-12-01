#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "PhysicaAudioBus.h"
#include "PhysicaAudioRouting.generated.h"

class USoundClass;
class USoundMix;
struct FPhysicaAudioSettings;

/**
 * Which Sound Class carries each bus, and the Sound Mix used to apply user volumes
 * (Project Settings > Game > Physica Audio). The Sound Class assets do not exist yet;
 * create them when audio production starts (DECISIONS D-006, D-010).
 *
 * Wiring rule: the bus Sound Classes must NOT share a parent class that also receives the
 * master gain. ComputeEffectiveGains already folds master into every bus, so a parented
 * master class would apply it twice.
 */
UCLASS(config = Game, defaultconfig, meta = (DisplayName = "Physica Audio"))
class PHYSICAAUDIO_API UPhysicaAudioProjectSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UPROPERTY(config, EditAnywhere, Category = "Routing")
	TSoftObjectPtr<USoundMix> UserVolumeMix;

	/** One Sound Class per bus except Master (master is folded into every bus). */
	UPROPERTY(config, EditAnywhere, Category = "Routing")
	TMap<EPhysicaAudioBus, TSoftObjectPtr<USoundClass>> BusSoundClasses;

	/** Fade applied when volumes change, in seconds. */
	UPROPERTY(config, EditAnywhere, Category = "Routing", meta = (ClampMin = "0.0", ClampMax = "2.0"))
	float VolumeFadeSeconds = 0.25f;
};

namespace Physica::AudioBuses
{
	/**
	 * Pushes the user's bus volumes into the configured Sound Mix. Returns the number of buses
	 * applied; 0 (with one warning per session) when routing is not configured yet.
	 */
	PHYSICAAUDIO_API int32 ApplyUserVolumes(const UObject* WorldContextObject, const FPhysicaAudioSettings& Settings, bool bVoiceActive);
}
