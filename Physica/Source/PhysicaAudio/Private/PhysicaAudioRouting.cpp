#include "PhysicaAudioRouting.h"
#include "PhysicaLog.h"
#include "Kismet/GameplayStatics.h"
#include "Save/PhysicaSaveTypes.h"
#include "Sound/SoundClass.h"
#include "Sound/SoundMix.h"

namespace Physica::AudioBuses
{
	int32 ApplyUserVolumes(const UObject* WorldContextObject, const FPhysicaAudioSettings& Settings, bool bVoiceActive)
	{
		const UPhysicaAudioProjectSettings* Routing = GetDefault<UPhysicaAudioProjectSettings>();
		USoundMix* Mix = Routing->UserVolumeMix.LoadSynchronous();
		if (!Mix || Routing->BusSoundClasses.IsEmpty())
		{
			static bool bWarned = false;
			if (!bWarned)
			{
				bWarned = true;
				UE_LOG(LogPhysica, Warning, TEXT("Audio routing is not configured (Project Settings > Physica Audio); user volumes are saved but not applied."));
			}
			return 0;
		}

		const FPhysicaBusGains Gains = ComputeEffectiveGains(Settings, bVoiceActive);
		int32 Applied = 0;
		for (const TPair<EPhysicaAudioBus, TSoftObjectPtr<USoundClass>>& Pair : Routing->BusSoundClasses)
		{
			if (Pair.Key == EPhysicaAudioBus::Master)
			{
				continue; // folded into every bus; see the wiring rule in the header
			}
			if (USoundClass* SoundClass = Pair.Value.LoadSynchronous())
			{
				UGameplayStatics::SetSoundMixClassOverride(WorldContextObject, Mix, SoundClass, Gains.Get(Pair.Key), 1.0f, Routing->VolumeFadeSeconds, /*bApplyToChildren*/ true);
				++Applied;
			}
		}
		UGameplayStatics::PushSoundMixModifier(WorldContextObject, Mix);
		return Applied;
	}
}
