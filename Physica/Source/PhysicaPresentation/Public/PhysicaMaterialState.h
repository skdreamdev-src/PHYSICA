#pragma once

#include "CoreMinimal.h"

/**
 * The contract between the Physica master materials (built by the PhysicaBuildMaterials
 * commandlet in PhysicaEditor) and the code that drives them at runtime.
 *
 * One custom primitive data value per component carries its state, so no dynamic material
 * instances are needed:
 *  - M_Physica_Indicator reads it as "Lit": 0 = idle glow, 1 = lit (energy arc segments);
 *  - M_Physica_Surface reads it as "Accent": 0 = none, 1 = the focus accent (console controls).
 */
namespace Physica::Materials
{
	constexpr int32 StateDataIndex = 0;

	/** Where an exhibit's material instances live: one per Blender material slot. */
	inline FString InstanceNameForSlot(const FString& SlotName)
	{
		// Slot M_REL001_Ceramic -> instance MI_REL001_Ceramic.
		return SlotName.StartsWith(TEXT("M_")) ? TEXT("MI_") + SlotName.RightChop(2) : FString();
	}
}
